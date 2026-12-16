// Second page of the lane screen.
// Swipe left on the lane page to open it, swipe left again for the general
// control page, and swipe right to go back.
#include "ui.h"
#include "ui_pages.h"
#include "custom_buttons.h"
#include "theme.h"
#include "lvgl.h"

static lv_obj_t *page2 = NULL;
static lv_obj_t *btns[6];   // button ids 4 to 9

static void page2_gesture_cb(lv_event_t *e);

// Each button's id is stored as its user data
static void button_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    buttons_run(id);
}

static lv_obj_t *make_button(lv_obj_t *parent, int x, int y, int id)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 90, 70);
    lv_obj_set_pos(btn, x, y);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

    // Grey when no command is set, theme button colour when one is
    lv_color_t color = buttons_has_command(id) ? theme_slot_color(THEME_SLOT_BUTTON) : theme_grey();
    lv_obj_set_style_bg_color(btn, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    String text = buttons_get_label(id);
    text.replace("|", "\n");

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text.c_str());
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, button_cb, LV_EVENT_CLICKED, (void *)(intptr_t)id);
    btns[id - 4] = btn;
    return btn;
}

static lv_obj_t *build_page2(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Same background as the lane page
    lv_obj_set_style_bg_color(scr,
        lv_obj_get_style_bg_color(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(scr,
        lv_obj_get_style_bg_opa(ui_LaneSelect, LV_PART_MAIN), LV_PART_MAIN | LV_STATE_DEFAULT);

    // Row 1
    make_button(scr,  10,  20, 4);   // AFC Unselect
    make_button(scr, 115,  20, 5);   // Spare 1
    make_button(scr, 220,  20, 6);   // Spare 2
    // Row 2
    make_button(scr,  10, 110, 7);   // Spare 3
    make_button(scr, 115, 110, 8);   // Spare 4
    make_button(scr, 220, 110, 9);   // Spare 5

    lv_obj_t *hint = lv_label_create(scr);
    lv_label_set_text(hint, "Swipe right to go back");
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -8);

    lv_obj_add_event_cb(scr, page2_gesture_cb, LV_EVENT_GESTURE, NULL);
    return scr;
}

// Re-colour buttons after a theme change
void page2_refresh_colours(void)
{
    if (page2 == NULL) return;
    for (int i = 0; i < 6; i++) {
        if (btns[i] == NULL) continue;
        int id = i + 4;
        lv_obj_set_style_bg_color(btns[i],
            buttons_has_command(id) ? theme_slot_color(THEME_SLOT_BUTTON) : theme_grey(),
            LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

// ---- navigation ----

void page2_show(void)
{
    if (page2 == NULL) page2 = build_page2();
    lv_scr_load_anim(page2, LV_SCR_LOAD_ANIM_MOVE_LEFT, 250, 0, false);
}

void page2_return(void)
{
    if (page2 == NULL) page2 = build_page2();
    lv_scr_load_anim(page2, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
}

static void page1_gesture_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_GESTURE) return;
    if (lv_indev_get_gesture_dir(lv_indev_get_act()) == LV_DIR_LEFT) page2_show();
}

static void page2_gesture_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_GESTURE) return;
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
    if (dir == LV_DIR_LEFT) {
        control_show();
    } else if (dir == LV_DIR_RIGHT) {
        lv_scr_load_anim(ui_LaneSelect, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 250, 0, false);
    }
}

// Called from ui_LaneSelect_screen_init() so the lane page can be swiped.
extern "C" void ui_page2_attach_gesture(lv_obj_t *screen)
{
    lv_obj_add_event_cb(screen, page1_gesture_cb, LV_EVENT_GESTURE, NULL);
}
