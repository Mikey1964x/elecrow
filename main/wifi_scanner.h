/* Scans for Wi-Fi networks using the on-board ESP32-C6 (2.4 GHz). */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "esp_wifi_types.h"

/** Centre frequency of a 2.4 GHz channel. They are 5 MHz apart, except 14. */
static inline int wifi_channel_mhz(int channel)
{
    return channel == 14 ? 2484 : 2407 + 5 * channel;
}

/** Start the radio in station mode. Takes a few seconds; call once. */
esp_err_t wifi_scanner_init(void);

/**
 * Scan all channels, blocking for a few seconds. Hidden networks are left out.
 *
 * @param[out]    records  Networks found, strongest first
 * @param[in,out] count    In: capacity of records. Out: number filled in
 */
esp_err_t wifi_scanner_scan(wifi_ap_record_t *records, uint16_t *count);
