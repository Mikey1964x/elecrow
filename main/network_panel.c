#include "network_panel.h"

#include <ctype.h>
#include <string.h>
#include "signal_bar.h"
#include "spectrum_view.h"
#include "wifi_scanner.h"

#define COLOR_PANEL lv_color_hex(0x1c2833)
#define COLOR_MUTED lv_color_hex(0x9fb0bf)

typedef enum {
    FIELD_ACCESS_POINT,
    FIELD_BAND,
    FIELD_CHANNEL,
    FIELD_WIDTH,
    FIELD_STANDARDS,
    FIELD_SECURITY,
    FIELD_ENCRYPTION,
    FIELD_WPS,
    FIELD_COUNTRY,
    FIELD_COUNT,
} field_t;

static const char *const FIELD_NAMES[FIELD_COUNT] = {
    [FIELD_ACCESS_POINT] = "Access point (BSSID)",
    [FIELD_BAND] = "Band",
    [FIELD_CHANNEL] = "Channel",
    [FIELD_WIDTH] = "Channel width",
    [FIELD_STANDARDS] = "Wi-Fi standards",
    [FIELD_SECURITY] = "Security",
    [FIELD_ENCRYPTION] = "Encryption",
    [FIELD_WPS] = "WPS",
    [FIELD_COUNTRY] = "Country",
};

static lv_obj_t *s_backdrop;
static lv_obj_t *s_name;
static lv_obj_t *s_rssi;
static lv_obj_t *s_bar;
static lv_obj_t *s_note;
static lv_obj_t *s_values[FIELD_COUNT];
/* The network being shown */
static uint8_t s_bssid[6];
static char s_ssid[33];

static const char *quality_name(int rssi)
{
    if (rssi >= -50) {
        return "Excellent";
    }
    if (rssi >= -60) {
        return "Good";
    }
    return rssi >= -75 ? "Fair" : "Weak";
}

static const char *security_name(wifi_auth_mode_t mode)
{
    switch (mode) {
    case WIFI_AUTH_OPEN:                 return "Open (no password)";
    case WIFI_AUTH_WEP:                  return "WEP (insecure)";
    case WIFI_AUTH_WPA_PSK:              return "WPA Personal";
    case WIFI_AUTH_WPA2_PSK:             return "WPA2 Personal";
    case WIFI_AUTH_WPA_WPA2_PSK:         return "WPA/WPA2 Personal";
    case WIFI_AUTH_WPA3_PSK:             return "WPA3 Personal";
    case WIFI_AUTH_WPA2_WPA3_PSK:        return "WPA2/WPA3 Personal";
    case WIFI_AUTH_WPA_ENTERPRISE:       return "WPA Enterprise";
    case WIFI_AUTH_WPA2_ENTERPRISE:      return "WPA2 Enterprise";
    case WIFI_AUTH_WPA3_ENTERPRISE:      return "WPA3 Enterprise";
    case WIFI_AUTH_WPA2_WPA3_ENTERPRISE: return "WPA2/WPA3 Enterprise";
    case WIFI_AUTH_WPA3_ENT_192:         return "WPA3 Enterprise 192-bit";
    case WIFI_AUTH_WAPI_PSK:             return "WAPI Personal";
    case WIFI_AUTH_OWE:                  return "Enhanced Open (OWE)";
    case WIFI_AUTH_DPP:                  return "Easy Connect (DPP)";
    default:                             return "Unknown";
    }
}

static const char *cipher_name(wifi_cipher_type_t cipher)
{
    switch (cipher) {
    case WIFI_CIPHER_TYPE_NONE:      return "None";
    case WIFI_CIPHER_TYPE_WEP40:     return "WEP-40";
    case WIFI_CIPHER_TYPE_WEP104:    return "WEP-104";
    case WIFI_CIPHER_TYPE_TKIP:      return "TKIP";
    case WIFI_CIPHER_TYPE_CCMP:      return "AES (CCMP)";
    case WIFI_CIPHER_TYPE_TKIP_CCMP: return "TKIP + AES (CCMP)";
    case WIFI_CIPHER_TYPE_SMS4:      return "SMS4";
    case WIFI_CIPHER_TYPE_GCMP:      return "AES (GCMP)";
    case WIFI_CIPHER_TYPE_GCMP256:   return "AES (GCMP-256)";
    default:                         return "Unknown";
    }
}

static void show(const wifi_ap_record_t *ap)
{
    lv_label_set_text(s_name, (const char *)ap->ssid);
    lv_label_set_text_fmt(s_rssi, "%d dBm  -  %s", ap->rssi, quality_name(ap->rssi));
    signal_bar_set(s_bar, ap->rssi);
    lv_label_set_text(s_note, "Live, updates with every scan");

    const uint8_t *mac = ap->bssid;
    lv_label_set_text_fmt(s_values[FIELD_ACCESS_POINT], "%02X:%02X:%02X:%02X:%02X:%02X",
                          mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    /* Channels 1-14 are 2.4 GHz. The on-board C6 cannot receive 5 GHz. */
    lv_label_set_text(s_values[FIELD_BAND], ap->primary <= 14 ? "2.4 GHz" : "5 GHz");
    lv_label_set_text_fmt(s_values[FIELD_CHANNEL], "%d (%d MHz)", ap->primary, wifi_channel_mhz(ap->primary));
    lv_label_set_text(s_values[FIELD_WIDTH], ap->second == WIFI_SECOND_CHAN_NONE ? "20 MHz" : "40 MHz");

    lv_label_set_text_fmt(s_values[FIELD_STANDARDS], "802.11%s%s%s%s%s",
                          ap->phy_11b ? " b" : "", ap->phy_11g ? " g" : "", ap->phy_11n ? " n" : "",
                          ap->phy_11ax ? " ax" : "",
                          ap->phy_11ax ? " (Wi-Fi 6)" : ap->phy_11n ? " (Wi-Fi 4)" : "");
    lv_label_set_text(s_values[FIELD_SECURITY], security_name(ap->authmode));
    lv_label_set_text(s_values[FIELD_ENCRYPTION], cipher_name(ap->pairwise_cipher));
    lv_label_set_text(s_values[FIELD_WPS], ap->wps ? "Supported" : "Not supported");

    const char *cc = ap->country.cc;
    if (isalpha((unsigned char)cc[0]) && isalpha((unsigned char)cc[1])) {
        lv_label_set_text_fmt(s_values[FIELD_COUNTRY], "%c%c", cc[0], cc[1]);
    } else {
        lv_label_set_text(s_values[FIELD_COUNTRY], "Not announced");
    }
}

void network_panel_open(const wifi_ap_record_t *ap)
{
    memcpy(s_bssid, ap->bssid, sizeof(s_bssid));
    lv_strlcpy(s_ssid, (const char *)ap->ssid, sizeof(s_ssid));
    show(ap);
    lv_obj_remove_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);
}

void network_panel_update(const wifi_ap_record_t *records, uint16_t count)
{
    if (lv_obj_has_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    for (int i = 0; i < count; i++) {
        if (memcmp(records[i].bssid, s_bssid, sizeof(s_bssid)) == 0) {
            show(&records[i]);
            return;
        }
    }
    lv_label_set_text(s_note, "Not in the latest scan, showing last known values");
}

static void on_close(lv_event_t *e)
{
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);
}

static void on_spectrum(lv_event_t *e)
{
    spectrum_view_open(s_bssid, s_ssid);
}

void network_panel_create(lv_obj_t *screen)
{
    /* Covers the list, so taps beside the panel close it instead of opening another network. */
    s_backdrop = lv_obj_create(screen);
    lv_obj_remove_style_all(s_backdrop);
    lv_obj_set_size(s_backdrop, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(s_backdrop, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_backdrop, LV_OPA_60, 0);
    lv_obj_add_event_cb(s_backdrop, on_close, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *panel = lv_obj_create(s_backdrop);
    lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel, 760, 580);
    lv_obj_center(panel);
    lv_obj_set_style_bg_color(panel, COLOR_PANEL, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(panel, 12, 0);
    lv_obj_set_style_pad_all(panel, 28, 0);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    s_name = lv_label_create(panel);
    lv_obj_set_style_text_font(s_name, &lv_font_montserrat_32, 0);
    lv_obj_set_size(s_name, 540, lv_font_get_line_height(&lv_font_montserrat_32));
    lv_label_set_long_mode(s_name, LV_LABEL_LONG_MODE_DOTS);

    lv_obj_t *close = lv_button_create(panel);
    lv_obj_set_size(close, 130, 52);
    lv_obj_align(close, LV_ALIGN_TOP_RIGHT, 0, -6);
    lv_obj_add_event_cb(close, on_close, LV_EVENT_CLICKED, NULL);
    lv_obj_t *close_label = lv_label_create(close);
    lv_label_set_text(close_label, "Close");
    lv_obj_center(close_label);

    s_rssi = lv_label_create(panel);
    lv_obj_align(s_rssi, LV_ALIGN_TOP_LEFT, 0, 60);
    s_bar = signal_bar_create(panel, lv_pct(100), 18);
    lv_obj_align(s_bar, LV_ALIGN_TOP_LEFT, 0, 94);

    for (int i = 0; i < FIELD_COUNT; i++) {
        const int32_t y = 136 + i * 38;
        lv_obj_t *name = lv_label_create(panel);
        lv_obj_set_style_text_color(name, COLOR_MUTED, 0);
        lv_label_set_text(name, FIELD_NAMES[i]);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, 0, y);

        s_values[i] = lv_label_create(panel);
        lv_obj_align(s_values[i], LV_ALIGN_TOP_LEFT, 290, y);
    }

    s_note = lv_label_create(panel);
    lv_obj_set_style_text_color(s_note, COLOR_MUTED, 0);
    lv_obj_align(s_note, LV_ALIGN_BOTTOM_LEFT, 0, -14);

    lv_obj_t *spectrum = lv_button_create(panel);
    lv_obj_set_size(spectrum, 160, 52);
    lv_obj_align(spectrum, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_event_cb(spectrum, on_spectrum, LV_EVENT_CLICKED, NULL);
    lv_obj_t *spectrum_label = lv_label_create(spectrum);
    lv_label_set_text(spectrum_label, "Spectrum");
    lv_obj_center(spectrum_label);
}
