#include "wifi_screen.h"

#include "crowpanel_p4.h"
#include "esp_attr.h"
#include "network_panel.h"
#include "signal_bar.h"
#include "spectrum_view.h"

#define COLOR_BACKGROUND lv_color_hex(0x101820)
#define COLOR_ROW        lv_color_hex(0x1c2833)
#define COLOR_ROW_PRESSED lv_color_hex(0x2c3e50)
#define COLOR_MUTED      lv_color_hex(0x9fb0bf)

typedef struct {
    lv_obj_t *box;
    lv_obj_t *name;
    lv_obj_t *channel;
    lv_obj_t *bar;
    lv_obj_t *rssi;
    wifi_ap_record_t ap;
} row_t;

static lv_obj_t *s_status;
static lv_obj_t *s_list;
/* Rows are created on demand and reused, so scrolling survives a refresh. */
static EXT_RAM_BSS_ATTR row_t s_rows[WIFI_SCREEN_MAX_NETWORKS];

/* A rescan can reorder the rows mid-tap, so remember what was under the finger. */
static wifi_ap_record_t s_pressed;

static void on_row_pressed(lv_event_t *e)
{
    const row_t *row = lv_event_get_user_data(e);
    s_pressed = row->ap;
}

static void on_row_clicked(lv_event_t *e)
{
    network_panel_open(&s_pressed);
}

static void on_settings(lv_event_t *e)
{
    settings_dialog_open();
}

static void row_create(row_t *row)
{
    row->box = lv_obj_create(s_list);
    lv_obj_remove_style_all(row->box);
    lv_obj_set_size(row->box, lv_pct(100), 56);
    lv_obj_set_style_bg_color(row->box, COLOR_ROW, 0);
    lv_obj_set_style_bg_opa(row->box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row->box, 8, 0);
    lv_obj_set_style_pad_hor(row->box, 20, 0);
    lv_obj_set_style_pad_column(row->box, 20, 0);
    lv_obj_set_flex_flow(row->box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row->box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row->box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(row->box, COLOR_ROW_PRESSED, LV_STATE_PRESSED);
    lv_obj_add_event_cb(row->box, on_row_pressed, LV_EVENT_PRESSED, row);
    lv_obj_add_event_cb(row->box, on_row_clicked, LV_EVENT_CLICKED, NULL);

    row->name = lv_label_create(row->box);
    lv_obj_set_flex_grow(row->name, 1);
    lv_obj_set_height(row->name, lv_font_get_line_height(LV_FONT_DEFAULT));
    lv_label_set_long_mode(row->name, LV_LABEL_LONG_MODE_DOTS);

    row->channel = lv_label_create(row->box);
    lv_obj_set_width(row->channel, 80);
    lv_obj_set_style_text_color(row->channel, COLOR_MUTED, 0);

    row->bar = signal_bar_create(row->box, 260, 16);

    row->rssi = lv_label_create(row->box);
    lv_obj_set_width(row->rssi, 100);
    lv_obj_set_style_text_align(row->rssi, LV_TEXT_ALIGN_RIGHT, 0);
}

static void row_update(row_t *row, const wifi_ap_record_t *ap)
{
    if (!row->box) {
        row_create(row);
    }
    row->ap = *ap;
    lv_label_set_text(row->name, (const char *)ap->ssid);
    lv_label_set_text_fmt(row->channel, "Ch %d", ap->primary);
    signal_bar_set(row->bar, ap->rssi);
    lv_label_set_text_fmt(row->rssi, "%d dBm", ap->rssi);
    lv_obj_remove_flag(row->box, LV_OBJ_FLAG_HIDDEN);
}

void wifi_screen_create(uint32_t interval_s, settings_interval_cb_t on_interval)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, COLOR_BACKGROUND, 0);
    lv_obj_set_style_text_color(screen, lv_color_white(), 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_label_set_text(title, "Wi-Fi networks");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 24, 20);

    lv_obj_t *settings = lv_button_create(screen);
    lv_obj_set_size(settings, 56, 52);
    lv_obj_align(settings, LV_ALIGN_TOP_RIGHT, -24, 14);
    lv_obj_set_style_bg_color(settings, COLOR_ROW, 0);
    lv_obj_set_style_shadow_width(settings, 0, 0);
    lv_obj_add_event_cb(settings, on_settings, LV_EVENT_CLICKED, NULL);
    lv_obj_t *gear = lv_label_create(settings);
    lv_obj_set_style_text_font(gear, &lv_font_montserrat_32, 0);
    lv_label_set_text(gear, LV_SYMBOL_SETTINGS);
    lv_obj_center(gear);

    s_status = lv_label_create(screen);
    lv_obj_set_style_text_color(s_status, COLOR_MUTED, 0);
    lv_label_set_text(s_status, "");
    lv_obj_align(s_status, LV_ALIGN_TOP_RIGHT, -100, 30);

    s_list = lv_obj_create(screen);
    lv_obj_remove_style_all(s_list);
    lv_obj_set_size(s_list, CROWPANEL_LCD_H_RES - 48, CROWPANEL_LCD_V_RES - 80);
    lv_obj_align(s_list, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_set_flex_flow(s_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(s_list, 8, 0);
    lv_obj_set_style_pad_bottom(s_list, 16, 0);
    lv_obj_set_scroll_dir(s_list, LV_DIR_VER);

    /* Shown whenever the rows do not all fit, in a gutter to the right of them. */
    lv_obj_set_scrollbar_mode(s_list, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_pad_right(s_list, 20, 0);
    lv_obj_set_style_width(s_list, 8, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(s_list, 4, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_bottom(s_list, 16, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(s_list, COLOR_MUTED, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(s_list, LV_OPA_COVER, LV_PART_SCROLLBAR);

    network_panel_create(screen);
    spectrum_view_create(screen);
    settings_dialog_create(screen, interval_s, on_interval);
}

void wifi_screen_set_status(const char *text)
{
    lv_label_set_text(s_status, text);
}

void wifi_screen_update(const wifi_ap_record_t *records, uint16_t count)
{
    for (int i = 0; i < WIFI_SCREEN_MAX_NETWORKS; i++) {
        if (i < count) {
            row_update(&s_rows[i], &records[i]);
        } else if (s_rows[i].box) {
            lv_obj_add_flag(s_rows[i].box, LV_OBJ_FLAG_HIDDEN);
        }
    }
    /* With fewer rows, the list can be left scrolled past its end. Never move it under a finger. */
    if (!lv_obj_is_scrolling(s_list)) {
        lv_obj_update_layout(s_list);
        lv_obj_readjust_scroll(s_list, LV_ANIM_OFF);
    }
    network_panel_update(records, count);
    spectrum_view_update(records, count);
}
