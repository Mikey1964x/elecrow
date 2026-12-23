/* A bar showing Wi-Fi signal strength, coloured by how usable the signal is. */
#pragma once

#include "lvgl.h"

lv_obj_t *signal_bar_create(lv_obj_t *parent, int32_t width, int32_t height);
void signal_bar_set(lv_obj_t *bar, int rssi);
