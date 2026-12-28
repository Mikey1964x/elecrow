/**
 * @file crowpanel_p4.h
 * @brief Board support for the Elecrow CrowPanel Advanced 9" ESP32-P4.
 */
#pragma once

#include "crowpanel_pins.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_lvgl_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Bring up power rails, I2C, display, touch and LVGL. Call once.
 *
 * The backlight stays off so the first frame can be drawn before it is seen;
 * call crowpanel_backlight_set() once the UI exists. A touch controller that
 * does not respond is logged but is not an error.
 *
 * @return ESP_OK, or the error from the step that failed
 */
esp_err_t crowpanel_init(void);

/**
 * @brief Set the backlight brightness. Call crowpanel_init() first.
 *
 * @param[in] percent  0 (off) to 100. Larger values are clamped.
 *
 * @return ESP_OK, or an error from the LEDC driver
 */
esp_err_t crowpanel_backlight_set(uint32_t percent);

/**
 * @brief Get the shared I2C bus, for adding sensors on the I2C connector.
 *
 * @return The bus handle, or NULL before crowpanel_init()
 */
i2c_master_bus_handle_t crowpanel_i2c_bus(void);

#ifdef __cplusplus
}
#endif
