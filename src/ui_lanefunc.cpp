// Extra buttons on the per-lane screen for the lane that was tapped:
// Change Tool, Recover Lane and Set Loaded.
#include "ui.h"
#include "hold.h"
#include "ui_functions.h"
#include "api_fetch.h"
#include "moonraker.h"
#include "lvgl.h"
#include "theme.h"
#include <stdio.h>

static void change_tool_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    if (selected < 0 || selected >= 4) return;

    char command[40];
    snprintf(command, sizeof(command), "BT_CHANGE_TOOL LANE=%d", legLane[selected]);

    _ui_screen_change(&ui_Wait, LV_SCR_LOAD_ANIM_NONE, 0, 0, &ui_Wait_screen_init);
    moonraker.post_gcode_to_queue(command);
    _ui_screen_change(&ui_LaneSelect, LV_SCR_LOAD_ANIM_NONE, 0, 1000, &ui_LaneSelect_screen_init);
}

static void recover_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    if (selected < 0 || selected >= 4) return;

    char command[40];
    snprintf(command, sizeof(command), "AFC_RECOVER_LANE LANE=lane%d", legLane[selected]);
    moonraker.post_gcode_to_queue(command);
}

static void set_loaded_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    if (selected < 0 || selected >= 4) return;

    char command[40];
    snprintf(command, sizeof(command), "SET_LANE_LOADED LANE=lane%d", legLane[selected]);
    moonraker.post_gcode_to_queue(command);
}

// Called from ui_LaneFunctions_screen_init() to add the button to the lane screen.
extern "C" void ui_lanefunc_add_change_tool(lv_obj_t *screen)
{
    lv_obj_t *btn = lv_btn_create(screen);
    lv_obj_set_size(btn, 96, 50);
    lv_obj_align(btn, LV_ALIGN_TOP_LEFT, 112, 78);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, "Change\nTool");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, change_tool_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *recover = lv_btn_create(screen);
    lv_obj_set_size(recover, 96, 50);
    lv_obj_align(recover, LV_ALIGN_TOP_LEFT, 8, 78);
    lv_obj_clear_flag(recover, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(recover, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(recover, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *recover_label = lv_label_create(recover);
    lv_label_set_text(recover_label, "Recover\nLane");
    lv_obj_set_style_text_align(recover_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(recover_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(recover_label);

    lv_obj_add_event_cb(recover, recover_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *loaded = lv_btn_create(screen);
    lv_obj_set_size(loaded, 96, 50);
    lv_obj_align(loaded, LV_ALIGN_TOP_LEFT, 216, 78);
    lv_obj_clear_flag(loaded, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(loaded, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(loaded, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *loaded_label = lv_label_create(loaded);
    lv_label_set_text(loaded_label, "Set\nLoaded");
    lv_obj_set_style_text_align(loaded_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(loaded_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(loaded_label);

    lv_obj_add_event_cb(loaded, set_loaded_cb, LV_EVENT_CLICKED, NULL);

    // Recolour the existing buttons on this screen
    lv_obj_set_style_bg_color(ui_LoadTool, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_EjectLane, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Back, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Hold-to-activate on the three command buttons
    hold_guard(btn, HOLD_ID_CHANGE_TOOL);
    hold_guard(recover, HOLD_ID_RECOVER);
    hold_guard(loaded, HOLD_ID_SET_LOADED);
    hold_guard(ui_LoadTool, HOLD_ID_ACTIVATE);
    hold_guard(ui_EjectLane, HOLD_ID_EJECT);
}
