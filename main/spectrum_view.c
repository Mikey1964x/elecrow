#include "spectrum_view.h"

#include <stdlib.h>
#include <string.h>
#include "esp_attr.h"
#include "wifi_scanner.h"
#include "wifi_screen.h"

#define COLOR_BACKGROUND lv_color_hex(0x101820)
#define COLOR_GRID       lv_color_hex(0x2c3a47)
#define COLOR_MUTED      lv_color_hex(0x9fb0bf)
#define COLOR_OTHER      lv_color_hex(0x8fa3b5)
#define COLOR_SELECTED   lv_color_hex(0x2ea8ff)

/* Plot area. Channel 14 (Japan only) is off the right-hand edge. */
#define PLOT_X      76
#define PLOT_Y      112
#define PLOT_WIDTH  924
#define PLOT_HEIGHT 410
#define MHZ_MIN     2400
#define MHZ_MAX     2484
#define DBM_MIN     (-100)
#define DBM_MAX     (-20)

#define FILL_STEP    2 /* pixels per filled column */
#define OUTLINE_STEP 4 /* pixels per outline segment */

typedef struct {
    char name[33];
    uint8_t bssid[6];
    int8_t rssi;
    uint8_t half_width; /* MHz */
    int16_t center;     /* MHz */
} network_t;

static lv_obj_t *s_view;
static lv_obj_t *s_plot;
static lv_obj_t *s_summary;

static EXT_RAM_BSS_ATTR network_t s_networks[WIFI_SCREEN_MAX_NETWORKS]; /* strongest first */
static int s_count;
static uint8_t s_selected_bssid[6];
static char s_selected_name[33];

static bool is_selected(const network_t *net)
{
    return memcmp(net->bssid, s_selected_bssid, sizeof(s_selected_bssid)) == 0;
}

static int32_t mhz_to_x(int32_t mhz)
{
    return (mhz - MHZ_MIN) * PLOT_WIDTH / (MHZ_MAX - MHZ_MIN);
}

static int32_t dbm_to_y(int32_t dbm)
{
    return (DBM_MAX - LV_CLAMP(DBM_MIN, dbm, DBM_MAX)) * PLOT_HEIGHT / (DBM_MAX - DBM_MIN);
}

/* Height of a network's hump, dx pixels from its centre: flat-topped with steep sides. */
static int32_t hump_height(int32_t dx, int32_t half_width, int32_t peak)
{
    const float d = (float)dx / half_width;
    return (int32_t)(peak * (1.0f - d * d * d * d));
}

static void draw_hump(lv_layer_t *layer, const lv_area_t *plot, const network_t *net, bool selected)
{
    const lv_color_t color = selected ? COLOR_SELECTED : COLOR_OTHER;
    const int32_t center = plot->x1 + mhz_to_x(net->center);
    const int32_t half_width = net->half_width * PLOT_WIDTH / (MHZ_MAX - MHZ_MIN);
    const int32_t peak = PLOT_HEIGHT - dbm_to_y(net->rssi);
    const int32_t bottom = plot->y1 + PLOT_HEIGHT;

    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    fill.color = color;
    fill.opa = selected ? LV_OPA_50 : LV_OPA_10;
    for (int32_t dx = -half_width; dx < half_width; dx += FILL_STEP) {
        const lv_area_t column = {
            .x1 = center + dx,
            .x2 = center + dx + FILL_STEP - 1,
            .y1 = bottom - hump_height(dx + FILL_STEP / 2, half_width, peak),
            .y2 = bottom - 1,
        };
        if (column.y1 <= column.y2) {
            lv_draw_fill(layer, &fill, &column);
        }
    }

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    /* Opaque, because see-through segments would show dots where they join. */
    line.color = selected ? color : lv_color_mix(color, COLOR_BACKGROUND, LV_OPA_60);
    line.width = selected ? 3 : 2;
    line.round_start = 1;
    line.round_end = 1;
    for (int32_t dx = -half_width; dx < half_width; dx += OUTLINE_STEP) {
        const int32_t next = LV_MIN(dx + OUTLINE_STEP, half_width);
        line.p1.x = center + dx;
        line.p1.y = bottom - hump_height(dx, half_width, peak);
        line.p2.x = center + next;
        line.p2.y = bottom - hump_height(next, half_width, peak);
        lv_draw_line(layer, &line);
    }
}

/* Name a network above its peak, unless that would cover a name already drawn. */
static void draw_name(lv_layer_t *layer, const lv_area_t *plot, const network_t *net, bool selected,
                      lv_area_t *used, int *used_count)
{
    lv_draw_label_dsc_t label;
    lv_draw_label_dsc_init(&label);
    label.font = LV_FONT_DEFAULT;
    label.text = net->name;
    label.color = selected ? lv_color_white() : COLOR_MUTED;

    lv_point_t size;
    lv_text_get_size(&size, net->name, label.font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    const int32_t x = LV_CLAMP(0, mhz_to_x(net->center) - size.x / 2, LV_MAX(0, PLOT_WIDTH - size.x));
    const int32_t y = LV_MAX(0, dbm_to_y(net->rssi) - size.y - 4);
    const lv_area_t area = {
        .x1 = plot->x1 + x,
        .y1 = plot->y1 + y,
        .x2 = plot->x1 + x + size.x,
        .y2 = plot->y1 + y + size.y,
    };
    for (int i = 0; i < *used_count; i++) {
        if (area.x1 <= used[i].x2 && area.x2 >= used[i].x1 && area.y1 <= used[i].y2 && area.y2 >= used[i].y1) {
            return;
        }
    }
    used[(*used_count)++] = area;
    lv_draw_label(layer, &label, &area);
}

static void on_draw_plot(lv_event_t *e)
{
    lv_layer_t *layer = lv_event_get_layer(e);
    lv_area_t plot;
    lv_obj_get_coords(s_plot, &plot);

    lv_draw_line_dsc_t grid;
    lv_draw_line_dsc_init(&grid);
    grid.color = COLOR_GRID;
    grid.width = 1;
    for (int dbm = DBM_MIN; dbm <= DBM_MAX; dbm += 20) {
        grid.p1.x = plot.x1;
        grid.p2.x = plot.x2;
        grid.p1.y = grid.p2.y = LV_MIN(plot.y1 + dbm_to_y(dbm), plot.y2);
        lv_draw_line(layer, &grid);
    }

    /* Weakest first, so stronger networks end up on top, and the selected one above all. */
    const network_t *selected = NULL;
    for (int i = s_count - 1; i >= 0; i--) {
        if (is_selected(&s_networks[i])) {
            selected = &s_networks[i];
        } else {
            draw_hump(layer, &plot, &s_networks[i], false);
        }
    }
    static EXT_RAM_BSS_ATTR lv_area_t used[WIFI_SCREEN_MAX_NETWORKS];
    int used_count = 0;
    if (selected) {
        draw_hump(layer, &plot, selected, true);
        draw_name(layer, &plot, selected, true, used, &used_count);
    }
    for (int i = 0; i < s_count; i++) {
        if (&s_networks[i] != selected) {
            draw_name(layer, &plot, &s_networks[i], false, used, &used_count);
        }
    }
}

static void update_summary(void)
{
    const network_t *selected = NULL;
    for (int i = 0; i < s_count; i++) {
        if (is_selected(&s_networks[i])) {
            selected = &s_networks[i];
        }
    }
    if (!selected) {
        lv_label_set_text_fmt(s_summary, "%s: not seen in the latest scan", s_selected_name);
        return;
    }

    int overlapping = 0;
    int strongest = 0;
    for (int i = 0; i < s_count; i++) {
        const network_t *net = &s_networks[i];
        if (net != selected && abs(net->center - selected->center) < net->half_width + selected->half_width) {
            if (overlapping++ == 0) {
                strongest = net->rssi;
            }
        }
    }
    if (overlapping == 0) {
        lv_label_set_text_fmt(s_summary, "%s (%d dBm): no other networks overlap it",
                              s_selected_name, selected->rssi);
    } else {
        lv_label_set_text_fmt(s_summary, "%s (%d dBm): overlapped by %d other%s, strongest %d dBm",
                              s_selected_name, selected->rssi, overlapping, overlapping == 1 ? "" : "s", strongest);
    }
}

void spectrum_view_update(const wifi_ap_record_t *records, uint16_t count)
{
    s_count = LV_MIN(count, WIFI_SCREEN_MAX_NETWORKS);
    for (int i = 0; i < s_count; i++) {
        const wifi_ap_record_t *ap = &records[i];
        network_t *net = &s_networks[i];
        lv_strlcpy(net->name, (const char *)ap->ssid, sizeof(net->name));
        memcpy(net->bssid, ap->bssid, sizeof(net->bssid));
        net->rssi = ap->rssi;
        net->center = wifi_channel_mhz(ap->primary);
        net->half_width = 11;
        if (ap->second != WIFI_SECOND_CHAN_NONE) { /* 40 MHz: extends to one side of the main channel */
            net->center += ap->second == WIFI_SECOND_CHAN_ABOVE ? 10 : -10;
            net->half_width = 21;
        }
    }
    if (!lv_obj_has_flag(s_view, LV_OBJ_FLAG_HIDDEN)) {
        update_summary();
        lv_obj_invalidate(s_plot);
    }
}

void spectrum_view_open(const uint8_t bssid[6], const char *name)
{
    memcpy(s_selected_bssid, bssid, sizeof(s_selected_bssid));
    lv_strlcpy(s_selected_name, name, sizeof(s_selected_name));
    update_summary();
    lv_obj_remove_flag(s_view, LV_OBJ_FLAG_HIDDEN);
}

static void on_back(lv_event_t *e)
{
    lv_obj_add_flag(s_view, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *create_muted_label(const char *text)
{
    lv_obj_t *label = lv_label_create(s_view);
    lv_obj_set_style_text_color(label, COLOR_MUTED, 0);
    lv_label_set_text(label, text);
    return label;
}

void spectrum_view_create(lv_obj_t *screen)
{
    s_view = lv_obj_create(screen);
    lv_obj_remove_style_all(s_view);
    lv_obj_set_size(s_view, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(s_view, COLOR_BACKGROUND, 0);
    lv_obj_set_style_bg_opa(s_view, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_view, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_view, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *title = lv_label_create(s_view);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_label_set_text(title, "2.4 GHz spectrum");
    lv_obj_set_pos(title, 24, 18);

    lv_obj_t *back = lv_button_create(s_view);
    lv_obj_set_size(back, 130, 52);
    lv_obj_align(back, LV_ALIGN_TOP_RIGHT, -24, 16);
    lv_obj_add_event_cb(back, on_back, LV_EVENT_CLICKED, NULL);
    lv_obj_t *back_label = lv_label_create(back);
    lv_label_set_text(back_label, "Back");
    lv_obj_center(back_label);

    s_summary = create_muted_label("");
    lv_obj_set_pos(s_summary, 24, 66);
    lv_obj_set_size(s_summary, 820, lv_font_get_line_height(LV_FONT_DEFAULT));
    lv_label_set_long_mode(s_summary, LV_LABEL_LONG_MODE_DOTS);

    s_plot = lv_obj_create(s_view);
    lv_obj_remove_style_all(s_plot);
    lv_obj_set_pos(s_plot, PLOT_X, PLOT_Y);
    lv_obj_set_size(s_plot, PLOT_WIDTH, PLOT_HEIGHT);
    lv_obj_remove_flag(s_plot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_plot, on_draw_plot, LV_EVENT_DRAW_MAIN, NULL);

    char text[8];
    for (int dbm = DBM_MIN; dbm <= DBM_MAX; dbm += 20) {
        lv_snprintf(text, sizeof(text), "%d", dbm);
        lv_obj_t *label = create_muted_label(text);
        lv_obj_set_width(label, PLOT_X - 12);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(label, 0, PLOT_Y + dbm_to_y(dbm) - lv_font_get_line_height(LV_FONT_DEFAULT) / 2);
    }
    for (int channel = 1; channel <= 13; channel++) {
        lv_snprintf(text, sizeof(text), "%d", channel);
        lv_obj_t *label = create_muted_label(text);
        lv_obj_set_width(label, 40);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(label, PLOT_X + mhz_to_x(wifi_channel_mhz(channel)) - 20, PLOT_Y + PLOT_HEIGHT + 8);
    }

    lv_obj_t *caption = create_muted_label("Channel (across), signal in dBm (up).  Estimated from Wi-Fi scans.");
    lv_obj_align(caption, LV_ALIGN_BOTTOM_MID, 0, -10);
}
