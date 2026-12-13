/*
 * Captive DNS, adapted from the ESP-IDF captive_portal example's dns_server.c (Unlicense OR CC0-1.0).
 *
 * Two changes from the example, both about reply format:
 *  - The reply is header + question section + answers. The example appended answers after the whole
 *    request, so a query carrying an EDNS OPT record (ARCOUNT = 1) came back with the OPT record where
 *    the answer should be.
 *  - Only A questions get an answer and ANCOUNT counts what was written. The example set
 *    ANCOUNT = QDCOUNT and left a zeroed answer slot for AAAA questions.
 * Each query is logged at DEBUG only: phones send many.
 */
#include "dns_server.h"
#include "config.h"

#include <errno.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static const char *TAG = "dns";

#define DNS_PORT        53
#define DNS_MAX_LEN     512
#define DNS_TASK_PRIO   5
#define QTYPE_A         1
#define QCLASS_IN       1
#define FLAG_QR         0x8000
#define FLAG_AA         0x0400
#define OPCODE_MASK     0x7800

static uint32_t s_ip;   /* network byte order */

static uint16_t rd16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }

/* Returns the reply length, or 0 for "no reply". */
static int build_reply(const uint8_t *req, int len, uint8_t *out, int out_max)
{
    if (len < 12) {
        return 0;
    }
    uint16_t flags = rd16(req + 2);
    if (flags & FLAG_QR) {
        return 0;                       /* a response, not a query */
    }
    if (flags & OPCODE_MASK) {
        return 0;                       /* not a standard query */
    }
    int qd = rd16(req + 4);

    /* Walk the question section to find where it ends and where each question starts. */
    int pos = 12;
    int qstart[4];
    int qn = 0;
    for (int i = 0; i < qd; i++) {
        if (qn < 4) {
            qstart[qn++] = pos;
        }
        while (pos < len && req[pos] != 0) {
            if ((req[pos] & 0xC0) != 0) {
                return 0;               /* compression in a question: not expected, ignore */
            }
            pos += req[pos] + 1;
        }
        pos += 1 + 4;                   /* terminating 0, QTYPE, QCLASS */
        if (pos > len) {
            return 0;
        }
    }
    int qend = pos;
    if (qend > out_max) {
        return 0;
    }

    memcpy(out, req, qend);
    wr16(out + 2, (uint16_t)(FLAG_QR | FLAG_AA | (flags & 0x0100)));   /* keep RD, RCODE 0 */
    wr16(out + 8, 0);                   /* NSCOUNT */
    wr16(out + 10, 0);                  /* ARCOUNT */

    int w = qend;
    int an = 0;
    for (int i = 0; i < qn; i++) {
        int p = qstart[i];
        while (req[p] != 0) {
            p += req[p] + 1;
        }
        uint16_t qtype = rd16(req + p + 1);
        uint16_t qclass = rd16(req + p + 3);
        if (qtype != QTYPE_A || qclass != QCLASS_IN || w + 16 > out_max) {
            continue;
        }
        wr16(out + w, (uint16_t)(0xC000 | qstart[i]));   /* name: pointer to the question */
        wr16(out + w + 2, QTYPE_A);
        wr16(out + w + 4, QCLASS_IN);
        out[w + 6] = (uint8_t)(DNS_ANSWER_TTL_S >> 24);
        out[w + 7] = (uint8_t)(DNS_ANSWER_TTL_S >> 16);
        out[w + 8] = (uint8_t)(DNS_ANSWER_TTL_S >> 8);
        out[w + 9] = (uint8_t)DNS_ANSWER_TTL_S;
        wr16(out + w + 10, 4);
        memcpy(out + w + 12, &s_ip, 4);                  /* already network order */
        w += 16;
        an++;
    }
    wr16(out + 6, (uint16_t)an);        /* ANCOUNT */
    return w;
}

static void dns_task(void *arg)
{
    (void)arg;
    static uint8_t rx[DNS_MAX_LEN];
    static uint8_t tx[DNS_MAX_LEN];
    for (;;) {
        int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (sock < 0) {
            ESP_LOGE(TAG, "socket failed: errno %d", errno);
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        struct sockaddr_in addr = {
            .sin_family = AF_INET,
            .sin_port = htons(DNS_PORT),
            .sin_addr.s_addr = htonl(INADDR_ANY),
        };
        if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
            ESP_LOGE(TAG, "bind :%d failed: errno %d", DNS_PORT, errno);
            close(sock);
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        char ip[16];
        inet_ntoa_r(s_ip, ip, sizeof(ip));
        ESP_LOGI(TAG, "listening on UDP %d: every A query -> %s (TTL %d s)", DNS_PORT, ip, DNS_ANSWER_TTL_S);
        for (;;) {
            struct sockaddr_in from;
            socklen_t fl = sizeof(from);
            int n = recvfrom(sock, rx, sizeof(rx), 0, (struct sockaddr *)&from, &fl);
            if (n < 0) {
                ESP_LOGE(TAG, "recvfrom failed: errno %d", errno);
                break;
            }
            int r = build_reply(rx, n, tx, sizeof(tx));
            ESP_LOGD(TAG, "query %d B -> reply %d B", n, r);
            if (r > 0) {
                sendto(sock, tx, r, 0, (struct sockaddr *)&from, fl);
            }
        }
        close(sock);
    }
}

void dns_server_start(uint32_t ip)
{
    s_ip = ip;
    BaseType_t ok = xTaskCreate(dns_task, "dns", 4096, NULL, DNS_TASK_PRIO, NULL);
    configASSERT(ok == pdPASS);
}
