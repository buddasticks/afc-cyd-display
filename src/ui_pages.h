// Page navigation and refresh functions shared between the UI modules.
#ifndef UI_PAGES_H
#define UI_PAGES_H

#include "lvgl.h"

void page2_show(void);              // lane page -> page 2 (swipe left)
void page2_return(void);            // control page -> page 2 (swipe right)
void page2_refresh_colours(void);
void control_show(void);            // page 2 -> general control (swipe left)
void control_refresh_colours(void);
void colour_settings_show(void);
void print_status_update(void);     // called from the UI loop

#endif // UI_PAGES_H
