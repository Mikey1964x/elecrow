/*
 * Wi-Fi scanner for the CrowPanel Advanced 9" (ESP32-P4): lists every network
 * in range with its signal strength, strongest first, and keeps rescanning.
 */
#include <stdio.h>
#include "crowpanel_p4.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "settings_store.h"
#include "wifi_scanner.h"
#include "wifi_screen.h"

static const char *TAG = "app";

#define BRIGHTNESS       80
#define SCAN_INTERVAL_S  3 /* until the user chooses another */

static volatile uint32_t s_interval_s;
static TaskHandle_t s_scan_task; /* NULL until scanning starts */

static void show_status(const char *text)
{
    lvgl_port_lock(0);
    wifi_screen_set_status(text);
    lvgl_port_unlock();
}

/* Runs in the LVGL task. Wakes the scan loop, so a new interval does not wait for the old one to end. */
static void on_interval(uint32_t seconds)
{
    s_interval_s = seconds;
    if (s_scan_task) {
        xTaskNotifyGive(s_scan_task);
    }
}

void app_main(void)
{
    static EXT_RAM_BSS_ATTR wifi_ap_record_t records[WIFI_SCREEN_MAX_NETWORKS];
    char status[64];

    esp_err_t err = settings_store_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Settings storage unavailable: %s", esp_err_to_name(err));
    }
    uint32_t saved_interval_s = settings_store_load_interval(SCAN_INTERVAL_S);
    s_interval_s = saved_interval_s;

    ESP_ERROR_CHECK(crowpanel_init());
    lvgl_port_lock(0);
    wifi_screen_create(s_interval_s, on_interval);
    wifi_screen_set_status("Starting radio...");
    lvgl_port_unlock();
    ESP_ERROR_CHECK(crowpanel_backlight_set(BRIGHTNESS));

    err = wifi_scanner_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi start failed: %s", esp_err_to_name(err));
        snprintf(status, sizeof(status), "Wi-Fi failed: %s", esp_err_to_name(err));
        show_status(status);
        return;
    }
    show_status("Scanning...");

    s_scan_task = xTaskGetCurrentTaskHandle();
    while (true) {
        /* Saved here rather than in on_interval(), so a flash write never stalls the display. */
        const uint32_t interval_s = s_interval_s;
        if (interval_s != saved_interval_s) {
            err = settings_store_save_interval(interval_s);
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Interval not saved: %s", esp_err_to_name(err));
            }
            saved_interval_s = interval_s;
        }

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
        ulTaskNotifyTake(pdTRUE, s_interval_s * pdMS_TO_TICKS(1000));
    }
}
