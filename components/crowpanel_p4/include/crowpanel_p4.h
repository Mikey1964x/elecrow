/* Board support for the Elecrow CrowPanel Advanced 9" ESP32-P4. */
#pragma once

#include "crowpanel_pins.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_lvgl_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Bring up power rails, I2C, display, touch and LVGL.
 *
 * The backlight stays off so the first frame can be drawn before it is seen;
 * call crowpanel_backlight_set() once the UI exists. A touch controller that
 * does not respond is logged but is not an error. Call once.
 */
esp_err_t crowpanel_init(void);

/** Set the backlight, 0 (off) to 100. Larger values are clamped. */
esp_err_t crowpanel_backlight_set(uint32_t percent);

/** Shared I2C bus, for adding sensors on the I2C connector. */
i2c_master_bus_handle_t crowpanel_i2c_bus(void);

#ifdef __cplusplus
}
#endif
