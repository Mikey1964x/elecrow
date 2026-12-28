/**
 * @file spectrum_view.h
 * @brief Full-screen view of the 2.4 GHz band with every network drawn at its
 *        frequency, width and strength, and one of them highlighted.
 *
 * This is drawn from scan results. The Wi-Fi chip does not report raw radio
 * energy, so non-Wi-Fi interference (Bluetooth, microwave ovens) is not shown.
 *
 * @note Take the LVGL lock before calling any of these.
 */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"
#include "lvgl.h"

/**
 * @brief Create the (hidden) view on top of everything already on the screen.
 *
 * Call once, before the other functions in this file.
 *
 * @param[in] screen  Screen to create the view on
 */
void spectrum_view_create(lv_obj_t *screen);

/**
 * @brief Show the view with this access point highlighted.
 *
 * @param[in] bssid  Address of the access point to highlight. Copied.
 * @param[in] name   Network name for the summary line. Copied.
 */
void spectrum_view_open(const uint8_t bssid[6], const char *name);

/**
 * @brief Pass in every new set of scan results, whether or not the view is open.
 *
 * @param[in] records  Scan results, strongest first. Copied.
 * @param[in] count    Number of records. Any beyond WIFI_SCREEN_MAX_NETWORKS are ignored.
 */
void spectrum_view_update(const wifi_ap_record_t *records, uint16_t count);
