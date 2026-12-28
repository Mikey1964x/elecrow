/**
 * @file wifi_screen.h
 * @brief The network list UI, which also owns the details panel, spectrum view
 *        and settings dialog.
 *
 * @note Take the LVGL lock before calling any of these.
 */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"
#include "settings_dialog.h"

/** @brief The most networks the UI can show. */
#define WIFI_SCREEN_MAX_NETWORKS 64

/**
 * @brief Build the UI on the active screen.
 *
 * Call once, after crowpanel_init() and before the other functions in this file.
 *
 * @param[in] interval_s   Current time between scans, in seconds
 * @param[in] on_interval  Called when the user chooses a new time between scans
 */
void wifi_screen_create(uint32_t interval_s, settings_interval_cb_t on_interval);

/**
 * @brief Set the text at the top right, e.g. scan progress or an error.
 *
 * @param[in] text  Text to show. Copied.
 */
void wifi_screen_set_status(const char *text);

/**
 * @brief Show these networks, in the order given.
 *
 * Also passes them on to the details panel and the spectrum view.
 *
 * @param[in] records  Scan results, strongest first. Copied.
 * @param[in] count    Number of records, up to WIFI_SCREEN_MAX_NETWORKS
 */
void wifi_screen_update(const wifi_ap_record_t *records, uint16_t count);
