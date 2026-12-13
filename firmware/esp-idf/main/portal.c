/*
 * System mode: open soft-AP (C13), captive portal plan A or B (C16), the upload page from flash
 * (C14) and the upload contract of firmware/CONTRACT.md (C12). Started from the ESP-IDF
 * captive_portal example (C18); the upload response is held with httpd's async-request support.
 */
#include "portal.h"
#include "config.h"
#include "dns_server.h"
#include "refresh.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "lwip/inet.h"
#include "nvs_flash.h"

static const char *TAG = "portal";

/* web/index.html, gzipped at build time by tools/embed_assets.py (C14) */
extern const uint8_t page_gz_start[] asm("_binary_index_html_gz_start");
extern const uint8_t page_gz_end[] asm("_binary_index_html_gz_end");

static uint8_t s_frame[FRAME_BYTES];   /* the upload body; one refresh at a time */
static char s_page_url[32];            /* "http://192.168.4.1/" */
#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
static char s_portal_uri[32];          /* DHCP option 114; must outlive the DHCP server */
#endif

/* ------------------------------------------------------------------ helpers */

static const char *method_name(int m)
{
    switch (m) {
    case HTTP_GET: return "GET";
    case HTTP_POST: return "POST";
    case HTTP_HEAD: return "HEAD";
    case HTTP_PUT: return "PUT";
    case HTTP_DELETE: return "DELETE";
    case HTTP_OPTIONS: return "OPTIONS";
    default: return "?";
    }
}

/* Send a reply and log "method path -> status" (C10). Plain text bodies as in the mock. */
static esp_err_t reply(httpd_req_t *req, const char *status, const char *type, const char *body, size_t len)
{
    httpd_resp_set_status(req, status);
    if (type) {
        httpd_resp_set_type(req, type);
    }
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t err = httpd_resp_send(req, body, (ssize_t)len);
    ESP_LOGI(TAG, "%s %s -> %.3s%s", method_name(req->method), req->uri, status,
             err == ESP_OK ? "" : " (send failed: client gone)");
    return err;
}

static esp_err_t reply_text(httpd_req_t *req, const char *status, const char *body)
{
    return reply(req, status, "text/plain; charset=utf-8", body, strlen(body));
}

#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
/* Plan A: send the phone to the page. iOS needs content in the redirect, not just a Location
 * (captive_portal example). */
static esp_err_t redirect_to_page(httpd_req_t *req)
{
    httpd_resp_set_hdr(req, "Location", s_page_url);
    return reply_text(req, "303 See Other", "Redirect to the keychain upload page");
}
#endif

/* ------------------------------------------------------------------ GET / (C14) */

static esp_err_t page_get(httpd_req_t *req)
{
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    return reply(req, "200 OK", "text/html; charset=utf-8", (const char *)page_gz_start,
                 (size_t)(page_gz_end - page_gz_start));
}

/* ------------------------------------------------------------------ POST /upload (C12) */

static void upload_done(void *arg)
{
    httpd_req_t *held = arg;
    reply_text(held, "200 OK", "ok");
    httpd_req_async_handler_complete(held);
}

static bool query_force(httpd_req_t *req)
{
    char qs[64];
    char val[8];
    if (httpd_req_get_url_query_str(req, qs, sizeof(qs)) != ESP_OK) {
        return false;
    }
    if (httpd_query_key_value(qs, "force", val, sizeof(val)) != ESP_OK) {
        return false;
    }
    return strcmp(val, "1") == 0;
}

static esp_err_t upload_post(httpd_req_t *req)
{
    const int64_t started = esp_timer_get_time();
    const bool force = query_force(req);

    /* CONTRACT.md "Order of checks" (mock_server.py:201-214) */
    if (req->content_len != FRAME_BYTES) {
        ESP_LOGI(TAG, "upload: %u bytes, expected %d", (unsigned)req->content_len, FRAME_BYTES);
        return reply_text(req, "400 Bad Request", "bad_size");      /* httpd drains the body */
    }
    if (refresh_busy()) {
        return reply_text(req, "503 Service Unavailable", "busy");
    }
    if (!force) {
        int64_t ago_ms = refresh_ms_since_last_end();
        if (ago_ms >= 0 && ago_ms < (int64_t)MIN_INTERVAL_S * 1000) {
            char body[24];
            snprintf(body, sizeof(body), "too_soon %d", (int)(ago_ms / 1000));   /* int(): truncated */
            return reply_text(req, "409 Conflict", body);
        }
    }
    if (!refresh_claim()) {
        return reply_text(req, "503 Service Unavailable", "busy");
    }

    /* Read the whole body before handing the request to the refresh task: after
     * httpd_req_async_handler_begin() the server no longer reads this socket. */
    size_t got = 0;
    int timeouts = 0;
    while (got < FRAME_BYTES) {
        int r = httpd_req_recv(req, (char *)s_frame + got, FRAME_BYTES - got);
        if (r == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= 3) {
            continue;
        }
        if (r <= 0) {
            refresh_unclaim();
            ESP_LOGW(TAG, "%s %s -> body ended after %u of %d bytes (%d); no reply", method_name(req->method),
                     req->uri, (unsigned)got, FRAME_BYTES, r);
            return ESP_FAIL;                                        /* closes the socket */
        }
        got += (size_t)r;
    }

    httpd_req_t *held = NULL;
    if (httpd_req_async_handler_begin(req, &held) != ESP_OK) {
        refresh_unclaim();
        return reply_text(req, "500 Internal Server Error", "error");
    }
    ESP_LOGI(TAG, "%s %s -> held: %d bytes received in %lld ms%s, refreshing", method_name(req->method), req->uri,
             FRAME_BYTES, (long long)((esp_timer_get_time() - started) / 1000), force ? ", force=1" : "");

    refresh_job_t job = {
        .frame = s_frame,
        .name = "upload",
        .clear_first = KC_CLEAR_WHITE,
        .started_us = started,
        .done = upload_done,
        .done_arg = held,
    };
    refresh_start(&job);
    return ESP_OK;
}

/* ------------------------------------------------------------------ phone detection URLs (C20) */

typedef struct {
    const char *uri;
    const char *status;     /* plan B "online" answer */
    const char *type;
    const char *body;
} probe_t;

static const probe_t PROBES[] = {
    /* Apple: captive.apple.com */
    { "/hotspot-detect.html", "200 OK", "text/html",
      "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>" },
    /* Apple, older iOS / macOS (www.apple.com, www.appleiphonecell.com): added beyond C20 so those
     * also see the same answer as hotspot-detect.html */
    { "/library/test/success.html", "200 OK", "text/html",
      "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>" },
    /* Android: connectivitycheck.gstatic.com, clients3.google.com */
    { "/generate_204", "204 No Content", NULL, "" },
    { "/gen_204", "204 No Content", NULL, "" },
    /* Windows: www.msftconnecttest.com, www.msftncsi.com */
    { "/connecttest.txt", "200 OK", "text/plain", "Microsoft Connect Test" },
    { "/ncsi.txt", "200 OK", "text/plain", "Microsoft NCSI" },
    /* Firefox: detectportal.firefox.com */
    { "/success.txt", "200 OK", "text/plain", "success\n" },
    { "/canonical.html", "200 OK", "text/html",
      "<meta http-equiv=\"refresh\" content=\"0;url=https://support.mozilla.org/kb/captive-portal\"/>" },
};

static esp_err_t probe_get(httpd_req_t *req)
{
#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
    return redirect_to_page(req);
#else
    const probe_t *p = req->user_ctx;
    return reply(req, p->status, p->type, p->body, strlen(p->body));
#endif
}

/* Unknown path (404) or wrong method on a known path (405). */
static esp_err_t other_request(httpd_req_t *req, httpd_err_code_t err)
{
    (void)err;
#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
    return redirect_to_page(req);
#else
    return reply_text(req, "404 Not Found", "not_found");           /* as the mock */
#endif
}

/* ------------------------------------------------------------------ WiFi, DHCP, servers */

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t *e = data;
        ESP_LOGI(TAG, "station " MACSTR " joined, AID=%d", MAC2STR(e->mac), e->aid);
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t *e = data;
        ESP_LOGI(TAG, "station " MACSTR " left, AID=%d, reason=%d", MAC2STR(e->mac), e->aid, e->reason);
    }
}

static void start_http(void)
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.max_open_sockets = HTTPD_MAX_SOCKETS;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 16;
    httpd_handle_t srv = NULL;
    ESP_ERROR_CHECK(httpd_start(&srv, &cfg));

    static const httpd_uri_t root = { .uri = "/", .method = HTTP_GET, .handler = page_get };
    static const httpd_uri_t index = { .uri = "/index.html", .method = HTTP_GET, .handler = page_get };
    static const httpd_uri_t upload = { .uri = "/upload", .method = HTTP_POST, .handler = upload_post };
    ESP_ERROR_CHECK(httpd_register_uri_handler(srv, &root));
    ESP_ERROR_CHECK(httpd_register_uri_handler(srv, &index));
    ESP_ERROR_CHECK(httpd_register_uri_handler(srv, &upload));
    for (size_t i = 0; i < sizeof(PROBES) / sizeof(PROBES[0]); i++) {
        httpd_uri_t u = { .uri = PROBES[i].uri, .method = HTTP_GET, .handler = probe_get,
                          .user_ctx = (void *)&PROBES[i] };
        ESP_ERROR_CHECK(httpd_register_uri_handler(srv, &u));
    }
    httpd_register_err_handler(srv, HTTPD_404_NOT_FOUND, other_request);
    httpd_register_err_handler(srv, HTTPD_405_METHOD_NOT_ALLOWED, other_request);
    ESP_LOGI(TAG, "HTTP server on port %d: page %u B gzipped, %u detection URLs (%s)", cfg.server_port,
             (unsigned)(page_gz_end - page_gz_start), (unsigned)(sizeof(PROBES) / sizeof(PROBES[0])),
             KC_PLAN_A ? "plan A: redirect to the page" : "plan B: online answers");
}

void portal_start(void)
{
    /* Quiet httpd's own warnings: phones send many requests the server does not know. */
    esp_log_level_set("httpd_uri", ESP_LOG_ERROR);
    esp_log_level_set("httpd_txrx", ESP_LOG_ERROR);
    esp_log_level_set("httpd_parse", ESP_LOG_ERROR);

    esp_err_t err = nvs_flash_init();       /* needed by WiFi */
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *netif = esp_netif_create_default_wifi_ap();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL));

    /* C13 / A2: prefix + last 4 hex digits of the chip's base MAC */
    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_BASE));
    wifi_config_t wc = { 0 };
    int n = snprintf((char *)wc.ap.ssid, sizeof(wc.ap.ssid), "%s%02X%02X", AP_SSID_PREFIX, mac[4], mac[5]);
    wc.ap.ssid_len = (uint8_t)n;
    wc.ap.authmode = WIFI_AUTH_OPEN;        /* Q3: no password */
    wc.ap.max_connection = AP_MAX_CONNECTIONS;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());

    esp_netif_ip_info_t ip;
    ESP_ERROR_CHECK(esp_netif_get_ip_info(netif, &ip));
    char ip_str[16];
    inet_ntoa_r(ip.ip.addr, ip_str, sizeof(ip_str));
    snprintf(s_page_url, sizeof(s_page_url), "http://%s/", ip_str);
    ESP_LOGI(TAG, "open network '%s' (base MAC " MACSTR "), up to %d phones, address %s", (char *)wc.ap.ssid,
             MAC2STR(mac), AP_MAX_CONNECTIONS, ip_str);

#if CONFIG_KEYCHAIN_CAPTIVE_PLAN_A
    /* DHCP option 114 (captive-portal URI), as in the captive_portal example */
    snprintf(s_portal_uri, sizeof(s_portal_uri), "http://%s", ip_str);
    esp_netif_dhcps_stop(netif);
    ESP_ERROR_CHECK(esp_netif_dhcps_option(netif, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, s_portal_uri,
                                           strlen(s_portal_uri)));
    ESP_ERROR_CHECK(esp_netif_dhcps_start(netif));
    ESP_LOGI(TAG, "plan A: DHCP option 114 = %s", s_portal_uri);
#else
    ESP_LOGI(TAG, "plan B: no DHCP captive-portal URI; open %s in the browser", s_page_url);
#endif

    start_http();
    /* Both plans answer every name with the keychain: in plan B the detection URLs must still
     * reach it to get their "online" answers. */
    dns_server_start(ip.ip.addr);
}
