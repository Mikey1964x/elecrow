/**
 * @file crowpanel_pins.h
 * @brief Pin map for the Elecrow CrowPanel Advanced 9" ESP32-P4, hardware V1.2.
 *
 * Source: Elecrow's V1.2 hardware driver manual and examples.
 * Only the display, touch and backlight pins are used by this starter; the
 * rest are listed for reference and have not been exercised by it.
 */
#pragma once

#include "driver/gpio.h"

/**
 * @name Display
 * EK79007, MIPI-DSI. The DSI lanes are dedicated pins.
 * @{
 */
#define CROWPANEL_LCD_H_RES         1024         /**< Width in pixels */
#define CROWPANEL_LCD_V_RES         600          /**< Height in pixels */
#define CROWPANEL_PIN_LCD_BACKLIGHT GPIO_NUM_31  /**< Backlight PWM */
/** @} */

/**
 * @name I2C0
 * GT911 touch and the external I2C connector.
 * @{
 */
#define CROWPANEL_PIN_I2C_SDA       GPIO_NUM_45  /**< Data */
#define CROWPANEL_PIN_I2C_SCL       GPIO_NUM_46  /**< Clock */
#define CROWPANEL_PIN_TOUCH_RST     GPIO_NUM_40  /**< Touch controller reset */
#define CROWPANEL_PIN_TOUCH_INT     GPIO_NUM_42  /**< Touch controller interrupt */
/** @} */

/**
 * @name MicroSD card
 * SDMMC slot 0, 1-bit.
 * @{
 */
#define CROWPANEL_PIN_SD_CLK        GPIO_NUM_43  /**< Clock */
#define CROWPANEL_PIN_SD_CMD        GPIO_NUM_44  /**< Command */
#define CROWPANEL_PIN_SD_D0         GPIO_NUM_39  /**< Data 0 */
/** @} */

/**
 * @name Speaker amplifier
 * I2S TX.
 * @{
 */
#define CROWPANEL_PIN_SPK_WS        GPIO_NUM_21  /**< Word select */
#define CROWPANEL_PIN_SPK_BCLK      GPIO_NUM_22  /**< Bit clock */
#define CROWPANEL_PIN_SPK_DOUT      GPIO_NUM_23  /**< Data to the amplifier */
#define CROWPANEL_PIN_SPK_MUTE      GPIO_NUM_30  /**< Mute; low = amplifier on */
/** @} */

/**
 * @name PDM microphone
 * @{
 */
#define CROWPANEL_PIN_MIC_CLK       GPIO_NUM_24  /**< Clock */
#define CROWPANEL_PIN_MIC_DATA      GPIO_NUM_26  /**< Data */
/** @} */

/**
 * @name Camera control bus
 * The CSI lanes are dedicated pins.
 * @{
 */
#define CROWPANEL_PIN_CAM_SDA       GPIO_NUM_12  /**< Data */
#define CROWPANEL_PIN_CAM_SCL       GPIO_NUM_13  /**< Clock */
/** @} */

/**
 * @name ESP32-C6 Wi-Fi/BLE co-processor
 * 4-bit SDIO, used by esp_hosted. D0-D3 are in the reverse order on V1.0 boards.
 *
 * For reference only: the pins in use are set in sdkconfig.defaults.
 * @{
 */
#define CROWPANEL_PIN_C6_CLK        GPIO_NUM_18  /**< SDIO clock */
#define CROWPANEL_PIN_C6_CMD        GPIO_NUM_19  /**< SDIO command */
#define CROWPANEL_PIN_C6_D0         GPIO_NUM_17  /**< SDIO data 0 */
#define CROWPANEL_PIN_C6_D1         GPIO_NUM_16  /**< SDIO data 1 */
#define CROWPANEL_PIN_C6_D2         GPIO_NUM_15  /**< SDIO data 2 */
#define CROWPANEL_PIN_C6_D3         GPIO_NUM_14  /**< SDIO data 3 */
#define CROWPANEL_PIN_C6_EN         GPIO_NUM_32  /**< Enable (reset) */
/** @} */

/**
 * @name UART connectors
 * The USB serial console is UART0 on GPIO37/38.
 * @{
 */
#define CROWPANEL_PIN_UART1_TX      GPIO_NUM_47  /**< UART1 transmit */
#define CROWPANEL_PIN_UART1_RX      GPIO_NUM_48  /**< UART1 receive */
#define CROWPANEL_PIN_UART3_TX      GPIO_NUM_34  /**< UART3 transmit */
#define CROWPANEL_PIN_UART3_RX      GPIO_NUM_33  /**< UART3 receive */
/** @} */
