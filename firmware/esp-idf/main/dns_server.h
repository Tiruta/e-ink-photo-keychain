/*
 * Captive DNS: answers every A query with the soft-AP address (C16).
 * Adapted from ESP-IDF examples/protocols/http_server/captive_portal/components/dns_server
 * (Unlicense OR CC0-1.0).
 */
#pragma once

#include <stdint.h>

/* ip: IPv4 address in network byte order (esp_ip4_addr_t.addr). */
void dns_server_start(uint32_t ip);
