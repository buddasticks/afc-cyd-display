// Third page: general AFC controls, and the colour settings screen.
// Swipe left from page 2 to reach it, swipe right to go back.
#include "ui.h"
#include "hold.h"
#include "ui_pages.h"
#include "theme.h"
#include "custom_buttons.h"
#include "moonraker.h"
#include "lvgl.h"

static lv_obj_t *control  = NULL;
static lv_obj_t *settings = NULL;

static lv_obj_t *ctrl_btns[8];   // 0-6 fixed AFC controls, 7 = Colours
static lv_obj_t *swatch[3];
static lv_obj_t *swatch_lbl[3];

static const char *cmds[7]  = {"AFC_BRUSH", "AFC_CUT", "AFC_KICK", "AFC_PARK", "AFC_POOP", "BT_PREP", "BT_TOOL_UNLOAD"};
static const char *names[7] = {"AFC Brush", "AFC Cut", "AFC Kick", "AFC Park", "AFC Poop", "BT Prep", "BT Tool\nUnload"};
static const char *slot_names[3] = {"Button", "Loaded", "Unloaded"};

static void refresh_everything(void);
static void update_swatch(int slot);

static lv_obj_t *make_btn(lv_obj_t *parent, int x, int y, int w, int h, const char *text,
                          lv_color_t color, lv_event_cb_t cb, int ud)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(lbl);

    if (cb) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, (void *)(intptr_t)ud);
    return btn;
}

// ---- control page ----

static void cmd_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= 7) return;
    moonraker.post_gcode_to_queue(String(cmds[i]));
}

static void open_settings_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) colour_settings_show();
}

static void control_gesture_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_GESTURE) return;
    if (lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_RIGHT) page2_return();
}

static lv_obj_t *build_control(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, lv_obj_get_style_bg_color(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(scr, lv_obj_get_style_bg_opa(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);

    const int xs[3] = {10, 115, 220};
    const int ys[3] = {8, 78, 148};

    for (int i = 0; i < 7; i++) {
        ctrl_btns[i] = make_btn(scr, xs[i % 3], ys[i / 3], 90, 60, names[i],
                                theme_slot_color(THEME_SLOT_BUTTON), cmd_cb, i);
        hold_guard(ctrl_btns[i], HOLD_ID_CONTROL + i);
    }
    ctrl_btns[7] = make_btn(scr, xs[1], ys[2], 90, 60, "Colours", theme_grey(), open_settings_cb, 0);

    lv_obj_t *hint = lv_label_create(scr);
    lv_label_set_text(hint, "Swipe right\nto go back");
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_pos(hint, xs[2] + 10, ys[2] + 20);

    lv_obj_add_event_cb(scr, control_gesture_cb, LV_EVENT_GESTURE, NULL);
    return scr;
}

void control_refresh_colours(void)
{
    if (control == NULL) return;
    for (int i = 0; i < 7; i++) {
        lv_obj_set_style_bg_color(ctrl_btns[i], theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

void control_show(void)
{
    if (control == NULL) control = build_control();
    lv_scr_load_anim(control, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
}

// ---- colour settings screen ----

static void back_from_settings_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    lv_scr_load_anim(control, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
}

static void swatch_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    int slot = (int)(intptr_t)lv_event_get_user_data(e);
    theme_set_slot(slot, theme_get_slot(slot) + 1);   // tap to step through the palette
    update_swatch(slot);
    refresh_everything();
}

static void update_swatch(int slot)
{
    lv_obj_set_style_bg_color(swatch[slot], theme_slot_color(slot), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(swatch_lbl[slot], theme_palette_name(theme_get_slot(slot)));
}

static lv_obj_t *build_settings(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, lv_obj_get_style_bg_color(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(scr, lv_obj_get_style_bg_opa(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Colours");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    for (int s = 0; s < 3; s++) {
        int y = 45 + s * 50;

        lv_obj_t *name = lv_label_create(scr);
        lv_label_set_text(name, slot_names[s]);
        lv_obj_set_style_text_font(name, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_pos(name, 20, y + 12);

        swatch[s] = make_btn(scr, 130, y, 170, 40, "", theme_slot_color(s), swatch_cb, s);
        swatch_lbl[s] = lv_obj_get_child(swatch[s], 0);
        lv_label_set_text(swatch_lbl[s], theme_palette_name(theme_get_slot(s)));
    }

    make_btn(scr, 100, 200, 120, 36, "Back", theme_grey(), back_from_settings_cb, 0);
    return scr;
}

void colour_settings_show(void)
{
    if (settings == NULL) settings = build_settings();
    for (int s = 0; s < 3; s++) update_swatch(s);
    lv_scr_load_anim(settings, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
}

// ---- refresh ----

static void refresh_everything(void)
{
    page2_refresh_colours();
    control_refresh_colours();
}
