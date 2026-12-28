/**
 * @file wifi_scanner.h
 * @brief Scans for Wi-Fi networks using the on-board ESP32-C6 (2.4 GHz).
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "esp_wifi_types.h"

/**
 * @brief Centre frequency of a 2.4 GHz channel. They are 5 MHz apart, except 14.
 *
 * @param[in] channel  Channel number, 1 to 14
 *
 * @return Frequency in MHz
 */
static inline int wifi_channel_mhz(int channel)
{
    return channel == 14 ? 2484 : 2407 + 5 * channel;
}

/**
 * @brief Start the radio in station mode. Takes a few seconds; call once.
 *
 * Call settings_store_init() first, because the Wi-Fi driver may use NVS.
 *
 * @return ESP_OK, or the error from the step that failed
 */
esp_err_t wifi_scanner_init(void);

/**
 * @brief Scan all channels, blocking for a few seconds. Hidden networks are left out.
 *
 * @note Do not hold the LVGL lock during this call, or the screen will freeze.
 *
 * @param[out]    records  Networks found, strongest first
 * @param[in,out] count    In: capacity of records. Out: number filled in
 *
 * @return ESP_OK, or an error, in which case records and count must not be used
 */
esp_err_t wifi_scanner_scan(wifi_ap_record_t *records, uint16_t *count);
