/**
 * @file signal_bar.h
 * @brief A bar showing Wi-Fi signal strength, coloured by how usable the signal is.
 *
 * @note Take the LVGL lock before calling any of these.
 */
#pragma once

#include "lvgl.h"

/**
 * @brief Create a signal bar. Taps pass through to whatever is behind it.
 *
 * @param[in] parent  Object to create the bar in
 * @param[in] width   Width in pixels, or an LVGL size such as lv_pct(100)
 * @param[in] height  Height, in the same units as width
 *
 * @return The new bar, to be passed to signal_bar_set()
 */
lv_obj_t *signal_bar_create(lv_obj_t *parent, int32_t width, int32_t height);

/**
 * @brief Set the length and colour of a bar from a signal strength.
 *
 * The bar is empty at -90 dBm and full at -30 dBm. Values outside that range
 * are clamped.
 *
 * @param[in] bar   Bar created by signal_bar_create()
 * @param[in] rssi  Signal strength in dBm
 */
void signal_bar_set(lv_obj_t *bar, int rssi);
