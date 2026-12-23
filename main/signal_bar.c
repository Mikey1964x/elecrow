#include "signal_bar.h"

/* -90 dBm is barely usable, -30 dBm is right next to the router. */
#define RSSI_EMPTY (-90)
#define RSSI_FULL  (-30)

static lv_color_t strength_color(int rssi)
{
    if (rssi >= -60) {
        return lv_color_hex(0x2ecc71);
    }
    return rssi >= -75 ? lv_color_hex(0xf1c40f) : lv_color_hex(0xe74c3c);
}

lv_obj_t *signal_bar_create(lv_obj_t *parent, int32_t width, int32_t height)
{
    lv_obj_t *bar = lv_bar_create(parent);
    lv_obj_set_size(bar, width, height);
    lv_bar_set_range(bar, RSSI_EMPTY, RSSI_FULL);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_CLICKABLE); /* let taps reach what is behind it */
    return bar;
}

void signal_bar_set(lv_obj_t *bar, int rssi)
{
    lv_bar_set_value(bar, rssi, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, strength_color(rssi), LV_PART_INDICATOR);
}
