// system_mode.h: SYSTEM mode (spec US-3 to US-8).
//   open WiFi "Keychain-XXXX" (C13), DNS answering every name with the keychain's IP,
//   GET /  -> the upload page, gzipped from flash (C14)
//   POST /upload[?force=1] -> the contract in firmware/CONTRACT.md (C12), the 200 held until the refresh ends
//   phone detection URLs -> Plan A (popup) or Plan B (no popup) answers (C16, C20)
// The HTTP server (ESPAsyncWebServer on AsyncTCP) and the DNS server (AsyncUDP) run on their own
// tasks, and the panel on the refresh task, so both keep answering during a refresh (C8).
#pragma once
#include <WiFi.h>
#include <DNSServer.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <esp_mac.h>
#include <list>
#include <mutex>
#include "gen_page.h"  // PAGE_GZ: web/index.html gzipped by build.py (C14)

static AsyncWebServer s_server(80);
static DNSServer s_dns;
static const IPAddress s_ap_ip(AP_IP_ADDRESS);

// ---- held uploads -----------------------------------------------------------------------------------
// The upload's 200 is sent from loop(), as the library's RequestContinuation example does, once the
// refresh task reports the job done. A client that went away in the meantime is skipped.
struct HeldUpload {
  uint32_t job_id;
  AsyncWebServerRequestPtr request;
  uint32_t started_ms;
  bool done;
};
static std::mutex s_held_mutex;
static std::list<HeldUpload> s_held;
static uint32_t s_job_counter = 0;

// The upload body, collected per request so a second upload can never touch the frame on the panel.
// One malloc; the library frees _tempObject with free() if the request ends before a refresh takes it.
struct UploadBuffer {
  uint32_t started_ms;
  uint32_t received;
  uint8_t frame[FRAME_BYTES];
};

// ---- replies ----------------------------------------------------------------------------------------
static bool request_forced(AsyncWebServerRequest *r) {
  // mock: parse_qs(query).get("force", ["0"])[0] == "1"
  return r->hasParam("force") && r->getParam("force")->value() == "1";
}

// C10: method, path, status. code 0 = no status yet (an upload held during its refresh).
static void log_request(AsyncWebServerRequest *r, int code, const char *note) {
  char status[8] = "...";
  if (code) snprintf(status, sizeof status, "%d", code);
  klog("http", "%s %s%s -> %s%s%s", r->methodToString(), r->url().c_str(),
       r->hasParam("force") ? (String("?force=") + r->getParam("force")->value()).c_str() : "", status,
       note[0] ? " " : "", note);
}

// Every reply carries Cache-Control: no-store, as the mock's (CONTRACT.md "Responses").
static void send_reply(AsyncWebServerRequest *r, int code, const char *type, const char *body, const char *note = "") {
  AsyncWebServerResponse *resp = r->beginResponse(code, type, body);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
  log_request(r, code, note[0] ? note : body);
}

static void send_text(AsyncWebServerRequest *r, int code, const char *body, const char *note = "") {
  send_reply(r, code, "text/plain; charset=utf-8", body, note);
}

// ---- page -------------------------------------------------------------------------------------------
static void serve_page(AsyncWebServerRequest *r) {
  AsyncWebServerResponse *resp = r->beginResponse(200, "text/html; charset=utf-8", PAGE_GZ, PAGE_GZ_LEN);
  resp->addHeader("Content-Encoding", "gzip");
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
  log_request(r, 200, "page (gzip)");
}

// ---- upload (C12, firmware/CONTRACT.md) -------------------------------------------------------------
static void upload_body(AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) {
  if (total != FRAME_BYTES) return;  // answered 400 bad_size once the body is in
  if (index == 0 && r->_tempObject == nullptr) {
    UploadBuffer *ub = (UploadBuffer *)malloc(sizeof(UploadBuffer));
    if (!ub) {
      klog("http", "no memory for an upload body (%u B free)", (unsigned)ESP.getFreeHeap());
      return;
    }
    ub->started_ms = millis();
    ub->received = 0;
    r->_tempObject = ub;
  }
  UploadBuffer *ub = (UploadBuffer *)r->_tempObject;
  if (ub && index + len <= FRAME_BYTES) {
    memcpy(ub->frame + index, data, len);
    ub->received += len;
  }
}

static void upload_request(AsyncWebServerRequest *r) {
  bool force = request_forced(r);
  // 1. size, checked first even while a refresh runs
  if (r->contentLength() != FRAME_BYTES) {
    send_text(r, 400, "bad_size");
    return;
  }
  UploadBuffer *ub = (UploadBuffer *)r->_tempObject;
  if (!ub || ub->received != FRAME_BYTES) {
    send_text(r, 503, "busy", "busy (body not stored: no memory or not application/octet-stream)");
    return;
  }
  // 2. busy, 3. too soon, 4. claim
  uint32_t ago_s = 0;
  switch (refresh_try_claim(force, &ago_s)) {
    case CLAIM_BUSY:
      send_text(r, 503, "busy");
      return;
    case CLAIM_TOO_SOON: {
      char body[24];
      snprintf(body, sizeof body, "too_soon %lu", (unsigned long)ago_s);
      send_text(r, 409, body);
      return;
    }
    case CLAIM_OK:
      break;
  }
  r->_tempObject = nullptr;  // the refresh task owns the frame now and frees it
  uint32_t id;
  {
    std::lock_guard<std::mutex> lock(s_held_mutex);
    id = ++s_job_counter;
    s_held.push_back({id, r->pause(), ub->started_ms, false});
  }
  r->onDisconnect([id]() { klog("http", "upload #%lu: client disconnected; the refresh carries on", (unsigned long)id); });
  log_request(r, 0, force ? "held until the refresh ends (forced)" : "held until the refresh ends");
  RefreshJob job = {id, ub->frame, ub, KC_CLEAR == KC_CLEAR_WHITE, ub->started_ms, "upload"};
  refresh_start(job);
}

// Runs on the refresh task, after the busy flag is cleared and the end time recorded.
static void system_refresh_done(uint32_t job_id) {
  std::lock_guard<std::mutex> lock(s_held_mutex);
  for (HeldUpload &h : s_held) {
    if (h.job_id == job_id) h.done = true;
  }
}

static void send_held_replies() {
  std::lock_guard<std::mutex> lock(s_held_mutex);
  for (auto it = s_held.begin(); it != s_held.end();) {
    if (!it->done) {
      ++it;
      continue;
    }
    char note[48];
    snprintf(note, sizeof note, "ok (held %lu s)", (unsigned long)((millis() - it->started_ms) / 1000));
    if (auto r = it->request.lock()) {
      send_text(r.get(), 200, "ok", note);
    } else {
      klog("http", "POST /upload #%lu: refresh done, but the client is gone; no reply sent", (unsigned long)it->job_id);
    }
    it = s_held.erase(it);
  }
}

// ---- captive portal (C16, C20) ----------------------------------------------------------------------
struct DetectUrl {
  const char *path;
  int online_code;  // Plan B: the answer that means "online", so no popup
  const char *online_type;
  const char *online_body;
};
// C20's list, plus /library/test/success.html: Apple's older detection URL, still requested by
// some iOS and macOS versions next to /hotspot-detect.html.
static const DetectUrl DETECT_URLS[] = {
    {"/hotspot-detect.html", 200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>"},
    {"/library/test/success.html", 200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>"},
    {"/generate_204", 204, "text/plain", ""},
    {"/gen_204", 204, "text/plain", ""},
    {"/connecttest.txt", 200, "text/plain", "Microsoft Connect Test"},
    {"/ncsi.txt", 200, "text/plain", "Microsoft NCSI"},
    {"/success.txt", 200, "text/plain", "success\n"},
    {"/canonical.html", 200, "text/html",
     "<meta http-equiv=\"refresh\" content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>"},
};

#if KC_PLAN == KC_PLAN_PLAN_A
// Plan A: a redirect to the page, with body content (iOS needs content, not only a redirect).
static void captive_redirect(AsyncWebServerRequest *r) {
  String url = "http://" + s_ap_ip.toString() + "/";
  String body = "<!DOCTYPE html><html><head><meta http-equiv=\"refresh\" content=\"0;url=" + url +
                "\"></head><body><a href=\"" + url + "\">Open the keychain upload page</a></body></html>";
  AsyncWebServerResponse *resp = r->beginResponse(302, "text/html; charset=utf-8", body.c_str());
  resp->addHeader("Location", url);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
  log_request(r, 302, "captive redirect (Plan A)");
}
#endif

static void register_detect_urls() {
  for (const DetectUrl &d : DETECT_URLS) {
#if KC_PLAN == KC_PLAN_PLAN_A
    s_server.on(d.path, HTTP_GET | HTTP_HEAD, captive_redirect);
#else
    s_server.on(d.path, HTTP_GET | HTTP_HEAD, [&d](AsyncWebServerRequest *r) {
      send_reply(r, d.online_code, d.online_type, d.online_body, "online answer (Plan B)");
    });
#endif
  }
#if KC_PLAN == KC_PLAN_PLAN_A
  // Any other unknown URL also leads to the page: phones use more detection URLs than C20 lists.
  s_server.onNotFound(captive_redirect);
#else
  s_server.onNotFound([](AsyncWebServerRequest *r) { send_text(r, 404, "not_found"); });
#endif
}

// ---- start ------------------------------------------------------------------------------------------
static void system_begin() {
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  char ssid[32];
  snprintf(ssid, sizeof ssid, "%s%02X%02X", WIFI_SSID_PREFIX, mac[4], mac[5]);
  klog("wifi", "chip MAC %02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(ssid, nullptr, AP_CHANNEL, 0, AP_MAX_CLIENTS);  // nullptr: open network (C13)
  ok = ok && WiFi.softAPConfig(s_ap_ip, s_ap_ip, IPAddress(255, 255, 255, 0), IPAddress((uint32_t)0), s_ap_ip);
  klog("wifi", "open network \"%s\" at %s, channel %d, up to %d phones: %s", ssid, s_ap_ip.toString().c_str(),
       AP_CHANNEL, AP_MAX_CLIENTS, ok ? "started" : "FAILED");
#if KC_PLAN == KC_PLAN_PLAN_A
  bool dhcp_ok = WiFi.AP.enableDhcpCaptivePortal();
  klog("wifi", "captive plan A (popup): DHCP advertises captive-portal URL http://%s: %s",
       s_ap_ip.toString().c_str(), dhcp_ok ? "on" : "FAILED");
#else
  klog("wifi", "captive plan B (no popup): detection URLs answer \"online\"; open http://%s/",
       s_ap_ip.toString().c_str());
#endif

  s_dns.setErrorReplyCode(DNSReplyCode::NoError);
  bool dns_ok = s_dns.start(53, "*", s_ap_ip);
  klog("dns", "answering every name with %s: %s", s_ap_ip.toString().c_str(), dns_ok ? "started" : "FAILED");

  s_on_refresh_done = system_refresh_done;
  s_server.on("/", HTTP_GET, serve_page);
  s_server.on("/index.html", HTTP_GET, serve_page);
  s_server.on("/upload", HTTP_POST, upload_request, nullptr, upload_body);
  register_detect_urls();
  s_server.begin();
  klog("http", "server on port 80; page %u B gzipped (web/index.html %u B)", (unsigned)PAGE_GZ_LEN,
       (unsigned)PAGE_RAW_LEN);
}

static void system_loop() {
  send_held_replies();
}
