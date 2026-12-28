/**
 * @file settings_dialog.h
 * @brief Dialog for choosing the time between scans, with an on-screen keypad.
 *
 * @note Take the LVGL lock before calling any of these.
 */
#pragma once

#include <stdint.h>
#include "lvgl.h"

/** @brief Shortest time between scans that can be entered, in seconds. */
#define SETTINGS_INTERVAL_MIN_S 1
/** @brief Longest time between scans that can be entered, in seconds. */
#define SETTINGS_INTERVAL_MAX_S 3600

/**
 * @brief Called when OK is pressed. Runs in the LVGL task, so it must not block.
 *
 * @param[in] seconds  The chosen time between scans
 */
typedef void (*settings_interval_cb_t)(uint32_t seconds);

/**
 * @brief Create the (hidden) dialog on top of everything already on the screen.
 *
 * Call once, before settings_dialog_open().
 *
 * @param[in] screen      Screen to create the dialog on
 * @param[in] interval_s  Current time between scans, in seconds
 * @param[in] on_ok       Called with the new value when OK is pressed
 */
void settings_dialog_create(lv_obj_t *screen, uint32_t interval_s, settings_interval_cb_t on_ok);

/** @brief Show the dialog, starting from the value currently in use. */
void settings_dialog_open(void);
