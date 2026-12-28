/**
 * @file settings_store.h
 * @brief Keeps the user's settings in flash (NVS), so they survive a restart.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Start NVS. Call once, before the other functions here and before wifi_scanner_init().
 *
 * NVS is erased first if it is full or from a newer version.
 *
 * @return ESP_OK, or an error from the NVS driver
 */
esp_err_t settings_store_init(void);

/**
 * @brief Read the saved time between scans.
 *
 * @param[in] default_s  Returned if nothing valid is saved
 *
 * @return Time between scans, in seconds
 */
uint32_t settings_store_load_interval(uint32_t default_s);

/**
 * @brief Save the time between scans.
 *
 * @note Writes to flash, so do not call it from the LVGL task.
 *
 * @param[in] seconds  Time between scans
 *
 * @return ESP_OK, or an error from the NVS driver
 */
esp_err_t settings_store_save_interval(uint32_t seconds);
