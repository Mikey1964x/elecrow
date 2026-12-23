/*
 * Pop-up with the radio details of one network. Take the LVGL lock before
 * calling any of these.
 */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"
#include "lvgl.h"

/** Create the (hidden) panel on top of everything already on the screen. */
void network_panel_create(lv_obj_t *screen);

void network_panel_open(const wifi_ap_record_t *ap);

/** Refresh the open network from new scan results. Does nothing when closed. */
void network_panel_update(const wifi_ap_record_t *records, uint16_t count);
