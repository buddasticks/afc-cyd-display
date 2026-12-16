// Hold-to-activate. A see-through layer sits on top of the button and takes
// the touch. It fills up while held, then sends CLICKED to the real button.
#include "hold.h"
#include "api_fetch.h"
#include <Preferences.h>
#include <stdlib.h>

static const char *NS = "hold";

// Only one button can be pressed at a time
static uint32_t   press_start = 0;
static uint32_t   press_ms    = 0;
static bool       press_lock  = true;
static lv_point_t press_point;
static bool       cancelled   = false;
static bool       fired       = false;

uint32_t hold_get_ms(int id)
{
    if (id < 0 || id >= HOLD_COUNT) return HOLD_DEFAULT_MS;
    Preferences p;
    p.begin(NS, true);
    uint32_t v = p.getUInt(("d" + String(id)).c_str(), HOLD_DEFAULT_MS);
    p.end();
    return v;
}

void hold_set_ms(int id, uint32_t ms)
{
    if (id < 0 || id >= HOLD_COUNT) return;
    if (ms > HOLD_MAX_MS) ms = HOLD_MAX_MS;
    Preferences p;
    p.begin(NS, false);
    p.putUInt(("d" + String(id)).c_str(), ms);
    p.end();
}

bool hold_get_lock(int id)
{
    if (id < 0 || id >= HOLD_COUNT) return true;
    Preferences p;
    p.begin(NS, true);
    bool v = p.getBool(("k" + String(id)).c_str(), true);
    p.end();
    return v;
}

void hold_set_lock(int id, bool lock)
{
    if (id < 0 || id >= HOLD_COUNT) return;
    Preferences p;
    p.begin(NS, false);
    p.putBool(("k" + String(id)).c_str(), lock);
    p.end();
}

static bool print_active(void)
{
    return printState == "printing" || printState == "paused";
}

// Dim the button and say why it won't run
static void show_locked(lv_obj_t *layer)
{
    lv_obj_t *fill = lv_obj_get_child(layer, 0);
    lv_obj_set_style_bg_color(fill, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(fill, LV_OPA_80, LV_PART_MAIN);
    lv_obj_set_width(fill, lv_obj_get_width(layer));
    lv_obj_clear_flag(lv_obj_get_child(layer, 1), LV_OBJ_FLAG_HIDDEN);
}

static void reset_layer(lv_obj_t *layer)
{
    lv_obj_t *fill = lv_obj_get_child(layer, 0);
    lv_obj_set_width(fill, 0);
    lv_obj_set_style_bg_color(fill, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(fill, LV_OPA_40, LV_PART_MAIN);
    lv_obj_add_flag(lv_obj_get_child(layer, 1), LV_OBJ_FLAG_HIDDEN);
}

static void set_fill(lv_obj_t *layer, lv_coord_t width)
{
    lv_obj_set_width(lv_obj_get_child(layer, 0), width);
}

static void layer_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *layer = lv_event_get_target(e);
    int id = (int)(intptr_t)lv_event_get_user_data(e);

    if (code == LV_EVENT_PRESSED) {
        press_start = lv_tick_get();
        press_ms = hold_get_ms(id);
        lv_indev_get_point(lv_indev_get_act(), &press_point);
        cancelled = false;
        fired = false;
        press_lock = hold_get_lock(id);
        if (print_active() && press_lock) {
            cancelled = true;
            show_locked(layer);
        }
    } else if (code == LV_EVENT_PRESSING) {
        if (cancelled || fired) return;

        // A swipe or a finger sliding away cancels the press
        lv_point_t now;
        lv_indev_get_point(lv_indev_get_act(), &now);
        if (abs(now.x - press_point.x) > 30 || abs(now.y - press_point.y) > 30) {
            cancelled = true;
            set_fill(layer, 0);
            return;
        }
        if (press_ms == 0) return;

        // A print may have started during the hold
        if (print_active() && press_lock) {
            cancelled = true;
            show_locked(layer);
            return;
        }

        uint32_t held = lv_tick_elaps(press_start);
        if (held >= press_ms) {
            fired = true;
            set_fill(layer, 0);
            lv_event_send(lv_obj_get_parent(layer), LV_EVENT_CLICKED, NULL);
        } else {
            set_fill(layer, (lv_coord_t)(lv_obj_get_width(layer) * held / press_ms));
        }
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        reset_layer(layer);
    } else if (code == LV_EVENT_CLICKED) {
        // Buttons set to 0 act on a normal tap
        if (press_ms == 0 && !cancelled && !(print_active() && press_lock))
            lv_event_send(lv_obj_get_parent(layer), LV_EVENT_CLICKED, NULL);
    }
}

void hold_guard(lv_obj_t *btn, int id)
{
    if (btn == NULL || lv_obj_has_flag(btn, LV_OBJ_FLAG_USER_1)) return;
    lv_obj_add_flag(btn, LV_OBJ_FLAG_USER_1);
    lv_obj_update_layout(btn);

    lv_obj_t *layer = lv_obj_create(btn);
    lv_obj_remove_style_all(layer);
    lv_obj_set_size(layer, lv_obj_get_width(btn), lv_obj_get_height(btn));
    lv_obj_center(layer);
    lv_obj_clear_flag(layer, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(layer, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *fill = lv_obj_create(layer);
    lv_obj_remove_style_all(fill);
    lv_obj_set_size(fill, 0, lv_pct(100));
    lv_obj_set_style_bg_color(fill, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(fill, LV_OPA_40, LV_PART_MAIN);
    lv_obj_clear_flag(fill, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *msg = lv_label_create(layer);
    lv_label_set_text(msg, "Locked");
    lv_obj_set_style_text_color(msg, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(msg, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_obj_center(msg);
    lv_obj_add_flag(msg, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(layer, layer_cb, LV_EVENT_ALL, (void *)(intptr_t)id);
}