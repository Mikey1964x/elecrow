#include "settings_store.h"

#include "esp_check.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "settings_dialog.h"

static const char *TAG = "settings_store";

#define NVS_NAMESPACE "settings"
#define KEY_INTERVAL  "scan_interval"

esp_err_t settings_store_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS erase");
        err = nvs_flash_init();
    }
    return err;
}

uint32_t settings_store_load_interval(uint32_t default_s)
{
    nvs_handle_t nvs;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return default_s; /* nothing has been saved yet */
    }
    uint32_t seconds = 0;
    const esp_err_t err = nvs_get_u32(nvs, KEY_INTERVAL, &seconds);
    nvs_close(nvs);
    if (err != ESP_OK || seconds < SETTINGS_INTERVAL_MIN_S || seconds > SETTINGS_INTERVAL_MAX_S) {
        return default_s;
    }
    return seconds;
}

esp_err_t settings_store_save_interval(uint32_t seconds)
{
    nvs_handle_t nvs;
    ESP_RETURN_ON_ERROR(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs), TAG, "NVS open");
    esp_err_t err = nvs_set_u32(nvs, KEY_INTERVAL, seconds);
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}
