/* The network list UI. Take the LVGL lock before calling any of these. */
#pragma once

#include <stdint.h>
#include "esp_wifi_types.h"

#define WIFI_SCREEN_MAX_NETWORKS 64

void wifi_screen_create(void);

/** Text at the top right, e.g. scan progress or an error. */
void wifi_screen_set_status(const char *text);

/** Show these networks, in the order given. */
void wifi_screen_update(const wifi_ap_record_t *records, uint16_t count);
