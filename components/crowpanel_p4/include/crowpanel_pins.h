/*
 * Pin map for the Elecrow CrowPanel Advanced 9" ESP32-P4, hardware V1.2.
 * Source: Elecrow's V1.2 hardware driver manual and examples.
 * Only the display, touch and backlight pins are used by this starter; the
 * rest are listed for reference and have not been exercised by it.
 */
#pragma once

#include "driver/gpio.h"

/* Display (EK79007, MIPI-DSI; the DSI lanes are dedicated pins) */
#define CROWPANEL_LCD_H_RES         1024
#define CROWPANEL_LCD_V_RES         600
#define CROWPANEL_PIN_LCD_BACKLIGHT GPIO_NUM_31

/* I2C0: GT911 touch and the external I2C connector */
#define CROWPANEL_PIN_I2C_SDA       GPIO_NUM_45
#define CROWPANEL_PIN_I2C_SCL       GPIO_NUM_46
#define CROWPANEL_PIN_TOUCH_RST     GPIO_NUM_40
#define CROWPANEL_PIN_TOUCH_INT     GPIO_NUM_42

/* MicroSD (SDMMC slot 0, 1-bit) */
#define CROWPANEL_PIN_SD_CLK        GPIO_NUM_43
#define CROWPANEL_PIN_SD_CMD        GPIO_NUM_44
#define CROWPANEL_PIN_SD_D0         GPIO_NUM_39

/* Speaker amplifier (I2S TX) */
#define CROWPANEL_PIN_SPK_WS        GPIO_NUM_21
#define CROWPANEL_PIN_SPK_BCLK      GPIO_NUM_22
#define CROWPANEL_PIN_SPK_DOUT      GPIO_NUM_23
#define CROWPANEL_PIN_SPK_MUTE      GPIO_NUM_30 /* low = amplifier on */

/* PDM microphone */
#define CROWPANEL_PIN_MIC_CLK       GPIO_NUM_24
#define CROWPANEL_PIN_MIC_DATA      GPIO_NUM_26

/* Camera control bus (the CSI lanes are dedicated pins) */
#define CROWPANEL_PIN_CAM_SDA       GPIO_NUM_12
#define CROWPANEL_PIN_CAM_SCL       GPIO_NUM_13

/* ESP32-C6 Wi-Fi/BLE co-processor (4-bit SDIO, esp_hosted).
 * D0-D3 are in the reverse order on V1.0 boards. */
#define CROWPANEL_PIN_C6_CLK        GPIO_NUM_18
#define CROWPANEL_PIN_C6_CMD        GPIO_NUM_19
#define CROWPANEL_PIN_C6_D0         GPIO_NUM_17
#define CROWPANEL_PIN_C6_D1         GPIO_NUM_16
#define CROWPANEL_PIN_C6_D2         GPIO_NUM_15
#define CROWPANEL_PIN_C6_D3         GPIO_NUM_14
#define CROWPANEL_PIN_C6_EN         GPIO_NUM_32

/* UART connectors (the USB serial console is UART0 on GPIO37/38) */
#define CROWPANEL_PIN_UART1_TX      GPIO_NUM_47
#define CROWPANEL_PIN_UART1_RX      GPIO_NUM_48
#define CROWPANEL_PIN_UART3_TX      GPIO_NUM_34
#define CROWPANEL_PIN_UART3_RX      GPIO_NUM_33
