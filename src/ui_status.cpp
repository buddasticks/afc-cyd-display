// Print progress on the lane page: filename and percent, shown only while printing.
// The label sits in the middle of the status strip, between Hub and Tool.
#include "ui.h"
#include "api_fetch.h"
#include "ui_pages.h"
#include "lvgl.h"
#include <stdio.h>

static String shown = "";   // last text set, so the label isn't redrawn every loop

extern "C" void print_status_attach(void)
{
    if (ui_SwitchStatusPanel == NULL) return;

    lv_obj_t *lbl = lv_label_create(ui_SwitchStatusPanel);
    lv_obj_set_width(lbl, 130);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOTS);
    lv_label_set_text(lbl, "");
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(lbl, LV_OBJ_FLAG_HIDDEN);
    shown = "";
}

void print_status_update(void)
{
    if (ui_SwitchStatusPanel == NULL) return;
    uint32_t n = lv_obj_get_child_cnt(ui_SwitchStatusPanel);
    if (n == 0) return;
    lv_obj_t *lbl = lv_obj_get_child(ui_SwitchStatusPanel, n - 1);   // the label added by print_status_attach

    bool printing = (printState == "printing" || printState == "paused");
    if (!printing) {
        lv_obj_add_flag(lbl, LV_OBJ_FLAG_HIDDEN);
        shown = "";
        return;
    }

    lv_obj_clear_flag(lbl, LV_OBJ_FLAG_HIDDEN);
    char buf[96];
    snprintf(buf, sizeof(buf), "%d%% %s", (int)(printProgress * 100.0f + 0.5f), printFilename.c_str());
    if (shown != buf) {
        lv_label_set_text(lbl, buf);
        shown = buf;
    }
}
