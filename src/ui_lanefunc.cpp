// Extra button on the per-lane screen: BT_CHANGE_TOOL for the lane that was tapped.
#include "ui.h"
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

// Called from ui_LaneFunctions_screen_init() to add the button to the lane screen.
extern "C" void ui_lanefunc_add_change_tool(lv_obj_t *screen)
{
    lv_obj_t *btn = lv_btn_create(screen);
    lv_obj_set_size(btn, 160, 50);
    lv_obj_set_align(btn, LV_ALIGN_CENTER);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(btn, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, "Change Tool");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, change_tool_cb, LV_EVENT_CLICKED, NULL);

    // Recolour the existing buttons on this screen
    lv_obj_set_style_bg_color(ui_LoadTool, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_EjectLane, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_Back, theme_slot_color(THEME_SLOT_BUTTON), LV_PART_MAIN | LV_STATE_DEFAULT);
}
