/*
 * Full-screen view of the 2.4 GHz band with every network drawn at its
 * frequency, width and strength, and one of them highlighted.
 *
 * This is drawn from scan results. The Wi-Fi chip does not report raw radio
 * energy, so non-Wi-Fi interference (Bluetooth, microwave ovens) is not shown.
 *
 * Take the LVGL lock before calling any of these.
 */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"
#include "lvgl.h"

/** Create the (hidden) view on top of everything already on the screen. */
void spectrum_view_create(lv_obj_t *screen);

/** Show the view with this access point highlighted. */
void spectrum_view_open(const uint8_t bssid[6], const char *name);

/** Pass in every new set of scan results, whether or not the view is open. */
void spectrum_view_update(const wifi_ap_record_t *records, uint16_t count);
