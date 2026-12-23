/*
 * Wi-Fi scanner for the CrowPanel Advanced 9" (ESP32-P4): lists every network
 * in range with its signal strength, strongest first, and keeps rescanning.
 */
#include <stdio.h>
#include "crowpanel_p4.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wifi_scanner.h"
#include "wifi_screen.h"

static const char *TAG = "app";

#define BRIGHTNESS       80
#define SCAN_INTERVAL_MS 3000

static void show_status(const char *text)
{
    lvgl_port_lock(0);
    wifi_screen_set_status(text);
    lvgl_port_unlock();
}

void app_main(void)
{
    static wifi_ap_record_t records[WIFI_SCREEN_MAX_NETWORKS];
    char status[64];

    ESP_ERROR_CHECK(crowpanel_init());
    lvgl_port_lock(0);
    wifi_screen_create();
    wifi_screen_set_status("Starting radio...");
    lvgl_port_unlock();
    ESP_ERROR_CHECK(crowpanel_backlight_set(BRIGHTNESS));

    esp_err_t err = wifi_scanner_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi start failed: %s", esp_err_to_name(err));
        snprintf(status, sizeof(status), "Wi-Fi failed: %s", esp_err_to_name(err));
        show_status(status);
        return;
    }
    show_status("Scanning...");

    while (true) {
        uint16_t count = WIFI_SCREEN_MAX_NETWORKS;
        err = wifi_scanner_scan(records, &count);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "%u networks found", count);
            snprintf(status, sizeof(status), "%u found", count);
            lvgl_port_lock(0);
            wifi_screen_update(records, count);
            wifi_screen_set_status(status);
            lvgl_port_unlock();
        } else {
            snprintf(status, sizeof(status), "Scan failed: %s", esp_err_to_name(err));
            show_status(status);
        }
        vTaskDelay(pdMS_TO_TICKS(SCAN_INTERVAL_MS));
    }
}
