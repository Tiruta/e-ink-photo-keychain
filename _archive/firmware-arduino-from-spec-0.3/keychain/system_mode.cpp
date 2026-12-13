#include "system_mode.h"
#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <esp_mac.h>
#include <esp_timer.h>
#include <mutex>
#include "config.h"
#include "gen_page.h"
#include "log.h"
#include "panel.h"
#include "watchdog.h"

namespace system_mode {

static Options s_opts;
static AsyncWebServer *s_server = nullptr;
static DNSServer *s_dns = nullptr;
static IPAddress s_ip;
static String s_portalUrl;  // "http://192.168.4.1/"

static const char *TEXT = "text/plain; charset=utf-8";
static const char *HTML = "text/html; charset=utf-8";

// ---------------------------------------------------------------- upload state (CONTRACT.md "Order of checks")
// Touched by the AsyncTCP task (request callbacks) and the loop task (sending the held reply).
static std::mutex s_mu;
static uint8_t s_frame[cfg::FRAME_BYTES];
static AsyncWebServerRequest *s_owner = nullptr;  // request whose body is being received into s_frame
static size_t s_received = 0;
static bool s_holding = false;                    // a request is paused until its refresh completes
static AsyncWebServerRequestPtr s_held;
static uint32_t s_heldTarget = 0;                 // panel::completedCount() value that means "done"
static int64_t s_heldStartUs = 0;
static String s_heldWhat;

// ---------------------------------------------------------------- helpers
static String describe(AsyncWebServerRequest *r) {
  String s = r->methodToString();
  s += ' ';
  s += r->url();
  if (r->hasParam(cfg::FORCE_PARAM)) {
    s += '?';
    s += cfg::FORCE_PARAM;
    s += '=';
    s += r->getParam(cfg::FORCE_PARAM)->value();
  }
  s += " (host ";
  s += r->host();
  s += ')';
  return s;
}

static void reply(AsyncWebServerRequest *r, int code, const char *ctype, const String &body) {
  String what = describe(r);  // before send(): the request may be freed once the reply is out
  AsyncWebServerResponse *res = r->beginResponse(code, ctype, body);
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
  logf("%s -> %d %s", what.c_str(), code, body.length() <= 40 ? body.c_str() : "(body)");
}

static bool isForced(AsyncWebServerRequest *r) {
  return r->hasParam(cfg::FORCE_PARAM) && r->getParam(cfg::FORCE_PARAM)->value() == "1";
}

// Seconds since the last refresh ended, or -1 if none in this power session (C15).
static int64_t secondsSinceLastRefresh() {
  int64_t end = panel::lastEndUs();
  if (end < 0) return -1;
  return (esp_timer_get_time() - end) / 1000000;  // truncated, like the mock's int()
}

static bool tooSoon(int64_t *agoOut) {
  int64_t ago = secondsSinceLastRefresh();
  if (agoOut) *agoOut = ago;
  return ago >= 0 && ago < (int64_t)cfg::MIN_INTERVAL_S;
}

// Caller holds s_mu.
static bool busyLocked(AsyncWebServerRequest *r) {
  return panel::busy() || s_holding || (s_owner != nullptr && s_owner != r);
}

// ---------------------------------------------------------------- page (C14)
static void sendPage(AsyncWebServerRequest *r) {
  String what = describe(r);
  AsyncWebServerResponse *res = r->beginResponse(200, HTML, gen::PAGE_GZ, gen::PAGE_GZ_LEN);
  res->addHeader("Content-Encoding", "gzip");
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
  logf("%s -> 200 page (%u B gzip)", what.c_str(), (unsigned)gen::PAGE_GZ_LEN);
}

// ---------------------------------------------------------------- upload body (AsyncTCP task)
static void onUploadBody(AsyncWebServerRequest *r, uint8_t *data, size_t len, size_t index, size_t total) {
  std::lock_guard<std::mutex> lock(s_mu);
  if (index == 0) {
    // Claim the frame buffer only for a request that would get past checks 1-3 (CONTRACT.md).
    if (total == cfg::FRAME_BYTES && !busyLocked(r) && s_owner == nullptr && (isForced(r) || !tooSoon(nullptr))) {
      s_owner = r;
      s_received = 0;
      watchdog::arm(isForced(r) ? "upload (force=1)" : "upload");
      r->onDisconnect([r]() {
        std::lock_guard<std::mutex> lk(s_mu);
        if (s_owner == r) {
          s_owner = nullptr;
          logf("upload: client disconnected after %u of %u bytes; nothing refreshed", (unsigned)s_received,
               (unsigned)cfg::FRAME_BYTES);
          watchdog::disarm("upload abandoned before the body was complete");
        }
      });
    }
  }
  if (s_owner == r && index + len <= cfg::FRAME_BYTES) {
    memcpy(s_frame + index, data, len);
    s_received = index + len;
  }
}

// ---------------------------------------------------------------- upload request (AsyncTCP task, body complete)
static void onUpload(AsyncWebServerRequest *r) {
  std::unique_lock<std::mutex> lock(s_mu);
  const bool force = isForced(r);
  const bool mine = (s_owner == r);

  // 1. size
  if (r->contentLength() != cfg::FRAME_BYTES || (mine && s_received != cfg::FRAME_BYTES)) {
    if (mine) {
      s_owner = nullptr;
      watchdog::disarm("bad_size");
    }
    lock.unlock();
    return reply(r, 400, TEXT, "bad_size");
  }
  if (!mine) {
    // 2. busy
    if (busyLocked(r)) {
      lock.unlock();
      return reply(r, 503, TEXT, "busy");
    }
    // 3. too soon
    int64_t ago = 0;
    if (!force && tooSoon(&ago)) {
      lock.unlock();
      return reply(r, 409, TEXT, String("too_soon ") + String((long)ago));
    }
    // Not claimed at body start (it was busy then, or inside G3 for an instant at the boundary), and
    // the body is not kept. Answer "busy": the page tells the user to wait and send again.
    lock.unlock();
    logf("upload: body arrived while busy or too soon and was not kept; answering busy");
    return reply(r, 503, TEXT, "busy");
  }

  // 4. refresh, holding the response until it completes (C7 of the page spec, C12).
  s_owner = nullptr;
  s_heldTarget = panel::completedCount() + 1;
  s_heldWhat = describe(r);
  if (!panel::start(s_frame, force ? "upload (force=1)" : "upload", s_opts.clearWhiteFirst)) {
    watchdog::disarm("panel unexpectedly busy");
    lock.unlock();
    return reply(r, 503, TEXT, "busy");
  }
  s_holding = true;
  s_heldStartUs = esp_timer_get_time();
  s_held = r->pause();
  logf("%s: %u bytes received, refresh started, response held until it completes", s_heldWhat.c_str(),
       (unsigned)cfg::FRAME_BYTES);
}

// ---------------------------------------------------------------- captive-portal plans (C16, C20)
// Phone and OS connectivity checks. /library/test/success.html is added to C20's list because older
// iOS versions probe it as well as /hotspot-detect.html.
static const char *DETECT_PATHS[] = {
    "/hotspot-detect.html", "/library/test/success.html",  // Apple
    "/generate_204", "/gen_204",                            // Android
    "/connecttest.txt", "/ncsi.txt",                        // Windows
    "/success.txt", "/canonical.html",                      // Firefox
};

static void sendPortalRedirect(AsyncWebServerRequest *r) {
  // iOS needs content in the redirect response, not just a Location header (ESP-IDF captive_portal note).
  String body = "<!doctype html><html><head><meta http-equiv=\"refresh\" content=\"0;url=" + s_portalUrl +
                "\"></head><body><a href=\"" + s_portalUrl + "\">Open the keychain page</a></body></html>";
  String what = describe(r);
  AsyncWebServerResponse *res = r->beginResponse(302, HTML, body);
  res->addHeader("Location", s_portalUrl);
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
  logf("%s -> 302 to %s (captive plan A)", what.c_str(), s_portalUrl.c_str());
}

// Plan B: the answers each OS expects from a working internet connection, so no popup appears.
static void sendOnlineAnswer(AsyncWebServerRequest *r) {
  String p = r->url();
  if (p == "/generate_204" || p == "/gen_204") {
    return reply(r, 204, TEXT, "");
  }
  if (p == "/hotspot-detect.html" || p == "/library/test/success.html") {
    return reply(r, 200, HTML, "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
  }
  if (p == "/connecttest.txt") return reply(r, 200, TEXT, "Microsoft Connect Test");
  if (p == "/ncsi.txt") return reply(r, 200, TEXT, "Microsoft NCSI");
  if (p == "/success.txt") return reply(r, 200, TEXT, "success\n");
  if (p == "/canonical.html") {
    return reply(r, 200, HTML,
                 "<meta http-equiv=\"refresh\" content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>");
  }
  reply(r, 404, TEXT, "not_found");
}

// ---------------------------------------------------------------- setup
static String ssidFromMac() {
  uint8_t mac[6] = {0};
  esp_efuse_mac_get_default(mac);
  char buf[40];
  snprintf(buf, sizeof(buf), "%s%02X%02X", cfg::AP_SSID_PREFIX, mac[4], mac[5]);
  logf("chip MAC %02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

void setup(const Options &opts) {
  s_opts = opts;
  s_ip = IPAddress(cfg::AP_IP[0], cfg::AP_IP[1], cfg::AP_IP[2], cfg::AP_IP[3]);
  IPAddress mask(cfg::AP_NETMASK[0], cfg::AP_NETMASK[1], cfg::AP_NETMASK[2], cfg::AP_NETMASK[3]);
  s_portalUrl = String("http://") + s_ip.toString() + "/";

  // ---- access point (C13, A2): open, no password
  String ssid = ssidFromMac();
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(s_ip, s_ip, mask);
  bool ok = WiFi.softAP(ssid.c_str(), nullptr, cfg::AP_CHANNEL, 0, cfg::AP_MAX_CLIENTS);
  logf("WiFi AP %s: \"%s\" open (no password), channel %u, max %u clients, IP %s, AP MAC %s", ok ? "up" : "FAILED",
       ssid.c_str(), cfg::AP_CHANNEL, cfg::AP_MAX_CLIENTS, WiFi.softAPIP().toString().c_str(),
       WiFi.softAPmacAddress().c_str());

  // ---- DHCP captive-portal URL (plan A only)
  if (opts.plan == CaptivePlan::A_POPUP) {
    bool dhcpOk = WiFi.AP.enableDhcpCaptivePortal();
    logf("DHCP captive-portal URL (option 114) http://%s: %s", s_ip.toString().c_str(), dhcpOk ? "set" : "FAILED");
  }

  // ---- DNS: every name resolves to the keychain, in both plans, so the OS checks reach this server.
  s_dns = new DNSServer();
  bool dnsOk = s_dns->start(53, "*", s_ip);
  logf("DNS on port 53: every name -> %s: %s", s_ip.toString().c_str(), dnsOk ? "running" : "FAILED");

  // ---- HTTP
  s_server = new AsyncWebServer(80);
  s_server->on("/", HTTP_GET, sendPage);
  s_server->on("/index.html", HTTP_GET, sendPage);
  s_server->on(cfg::UPLOAD_PATH, HTTP_POST, onUpload, nullptr, onUploadBody);
  for (const char *p : DETECT_PATHS) {
    AsyncURIMatcher m = AsyncURIMatcher::exact(p);
    if (opts.plan == CaptivePlan::A_POPUP) {
      s_server->on(m, HTTP_ANY, sendPortalRedirect);
    } else {
      s_server->on(m, HTTP_ANY, sendOnlineAnswer);
    }
  }
  s_server->onNotFound([](AsyncWebServerRequest *r) {
    if (s_opts.plan == CaptivePlan::A_POPUP) {
      sendPortalRedirect(r);
    } else {
      reply(r, 404, TEXT, "not_found");
    }
  });
  s_server->begin();
  logf("HTTP on port 80: page at %s, upload at POST %s, captive plan %s", s_portalUrl.c_str(), cfg::UPLOAD_PATH,
       opts.plan == CaptivePlan::A_POPUP ? "A (popup)" : "B (no popup)");
}

// ---------------------------------------------------------------- loop: send the held reply when done
void loop() {
  AsyncWebServerRequestPtr held;
  String what;
  float seconds = 0;
  {
    std::lock_guard<std::mutex> lock(s_mu);
    if (!s_holding || panel::completedCount() < s_heldTarget) {
      held.reset();
    } else {
      held = s_held;
      what = s_heldWhat;
      seconds = (esp_timer_get_time() - s_heldStartUs) / 1e6f;
      s_held.reset();
      s_holding = false;
    }
  }
  if (what.length()) {
    if (auto r = held.lock()) {
      AsyncWebServerResponse *res = r->beginResponse(200, TEXT, "ok");
      res->addHeader("Cache-Control", "no-store");
      r->send(res);
      logf("%s -> 200 ok after %.1f s held", what.c_str(), seconds);
    } else {
      logf("%s: refresh completed after %.1f s, but the client had gone; no reply sent", what.c_str(), seconds);
    }
  }
  delay(10);
}

}  // namespace system_mode
