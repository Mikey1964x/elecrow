/**
 * @file network_panel.h
 * @brief Pop-up with the radio details of one network.
 *
 * @note Take the LVGL lock before calling any of these.
 */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"
#include "lvgl.h"

/**
 * @brief Create the (hidden) panel on top of everything already on the screen.
 *
 * Call once, before the other functions in this file.
 *
 * @param[in] screen  Screen to create the panel on
 */
void network_panel_create(lv_obj_t *screen);

/**
 * @brief Show the panel with the details of this network.
 *
 * @param[in] ap  Network to show. Only used during the call.
 */
void network_panel_open(const wifi_ap_record_t *ap);

/**
 * @brief Refresh the open network from new scan results. Does nothing when closed.
 *
 * The network is matched by BSSID. If it is not in the results, the last known
 * values stay on screen with a note saying so.
 *
 * @param[in] records  Scan results. Only used during the call.
 * @param[in] count    Number of records
 */
void network_panel_update(const wifi_ap_record_t *records, uint16_t count);
