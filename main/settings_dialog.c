#include "settings_dialog.h"

#include <string.h>

#define COLOR_PANEL       lv_color_hex(0x1c2833)
#define COLOR_KEY         lv_color_hex(0x2c3e50)
#define COLOR_KEY_PRESSED lv_color_hex(0x46617a)
#define COLOR_MUTED       lv_color_hex(0x9fb0bf)

#define KEY_CLEAR "C"

static const char *const KEYS[] = {
    "1", "2", "3", "\n",
    "4", "5", "6", "\n",
    "7", "8", "9", "\n",
    KEY_CLEAR, "0", LV_SYMBOL_BACKSPACE, "",
};

static lv_obj_t *s_backdrop;
static lv_obj_t *s_value;
static lv_obj_t *s_ok;
static settings_interval_cb_t s_on_ok;
static uint32_t s_interval; /* in use */
static uint32_t s_entry;    /* being edited; 0 while the entry is empty */
static bool s_replace;      /* the next digit starts a new number */

static void set_entry(uint32_t seconds)
{
    s_entry = seconds;
    lv_label_set_text_fmt(s_value, "%d", (int)seconds);
    lv_obj_set_state(s_ok, LV_STATE_DISABLED, seconds < SETTINGS_INTERVAL_MIN_S);
}

static void on_step(lv_event_t *e)
{
    const int step = (int)(intptr_t)lv_event_get_user_data(e);
    set_entry(LV_CLAMP(SETTINGS_INTERVAL_MIN_S, (int)s_entry + step, SETTINGS_INTERVAL_MAX_S));
    s_replace = true;
}

static void on_key(lv_event_t *e)
{
    lv_obj_t *keypad = lv_event_get_target_obj(e);
    const char *key = lv_buttonmatrix_get_button_text(keypad, lv_buttonmatrix_get_selected_button(keypad));
    if (!key) {
        return;
    }
    if (strcmp(key, KEY_CLEAR) == 0) {
        set_entry(0);
    } else if (strcmp(key, LV_SYMBOL_BACKSPACE) == 0) {
        set_entry(s_entry / 10);
    } else {
        const uint32_t entry = (s_replace ? 0 : s_entry * 10) + (key[0] - '0');
        if (entry > SETTINGS_INTERVAL_MAX_S) {
            return;
        }
        set_entry(entry);
    }
    s_replace = false;
}

static void on_cancel(lv_event_t *e)
{
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);
}

static void on_ok(lv_event_t *e)
{
    s_interval = s_entry;
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);
    s_on_ok(s_interval);
}

static lv_obj_t *create_button(lv_obj_t *parent, const char *text, int32_t width)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_size(button, width, 56);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return button;
}

static lv_obj_t *create_step_button(lv_obj_t *parent, const char *text, int step)
{
    lv_obj_t *button = create_button(parent, text, 96);
    lv_obj_set_style_text_font(button, &lv_font_montserrat_32, 0);
    /* Not CLICKED, which would add one more step when a long press is released. */
    lv_obj_add_event_cb(button, on_step, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)step);
    lv_obj_add_event_cb(button, on_step, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(intptr_t)step);
    return button;
}

static void create_keypad(lv_obj_t *panel)
{
    lv_obj_t *keypad = lv_buttonmatrix_create(panel);
    lv_buttonmatrix_set_map(keypad, KEYS);
    lv_buttonmatrix_set_button_ctrl_all(keypad, LV_BUTTONMATRIX_CTRL_NO_REPEAT);
    lv_obj_set_size(keypad, lv_pct(100), 248);
    lv_obj_align(keypad, LV_ALIGN_TOP_MID, 0, 160);
    lv_obj_set_style_bg_opa(keypad, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(keypad, 0, 0);
    lv_obj_set_style_pad_all(keypad, 0, 0);
    lv_obj_set_style_pad_gap(keypad, 8, 0);
    lv_obj_set_style_text_color(keypad, lv_color_white(), LV_PART_ITEMS);
    lv_obj_set_style_bg_color(keypad, COLOR_KEY, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(keypad, COLOR_KEY_PRESSED, LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(keypad, 0, LV_PART_ITEMS);
    lv_obj_add_event_cb(keypad, on_key, LV_EVENT_VALUE_CHANGED, NULL);
}

void settings_dialog_create(lv_obj_t *screen, uint32_t interval_s, settings_interval_cb_t on_ok_cb)
{
    s_interval = interval_s;
    s_on_ok = on_ok_cb;

    /* Blocks taps on what is behind. Only the buttons close the dialog, so a stray tap loses nothing. */
    s_backdrop = lv_obj_create(screen);
    lv_obj_remove_style_all(s_backdrop);
    lv_obj_set_size(s_backdrop, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(s_backdrop, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_backdrop, LV_OPA_60, 0);
    lv_obj_remove_flag(s_backdrop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *panel = lv_obj_create(s_backdrop);
    lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel, 480, 540);
    lv_obj_center(panel);
    lv_obj_set_style_bg_color(panel, COLOR_PANEL, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(panel, 12, 0);
    lv_obj_set_style_pad_all(panel, 24, 0);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(panel);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_32, 0);
    lv_label_set_text(title, "Settings");

    lv_obj_t *caption = lv_label_create(panel);
    lv_obj_set_style_text_color(caption, COLOR_MUTED, 0);
    lv_label_set_text_fmt(caption, "Seconds between scans (%d to %d)",
                          SETTINGS_INTERVAL_MIN_S, SETTINGS_INTERVAL_MAX_S);
    lv_obj_set_pos(caption, 0, 48);

    lv_obj_t *minus = create_step_button(panel, LV_SYMBOL_MINUS, -1);
    lv_obj_align(minus, LV_ALIGN_TOP_LEFT, 0, 88);
    lv_obj_t *plus = create_step_button(panel, LV_SYMBOL_PLUS, 1);
    lv_obj_align(plus, LV_ALIGN_TOP_RIGHT, 0, 88);

    s_value = lv_label_create(panel);
    lv_obj_set_style_text_font(s_value, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_align(s_value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(s_value, 200);
    lv_obj_align(s_value, LV_ALIGN_TOP_MID, 0, 98);

    create_keypad(panel);

    lv_obj_t *cancel = create_button(panel, "CANCEL", 208);
    lv_obj_set_style_bg_color(cancel, COLOR_KEY, 0);
    lv_obj_align(cancel, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_add_event_cb(cancel, on_cancel, LV_EVENT_CLICKED, NULL);

    s_ok = create_button(panel, "OK", 208);
    lv_obj_align(s_ok, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_event_cb(s_ok, on_ok, LV_EVENT_CLICKED, NULL);
}

void settings_dialog_open(void)
{
    set_entry(s_interval);
    s_replace = true;
    lv_obj_remove_flag(s_backdrop, LV_OBJ_FLAG_HIDDEN);
}
