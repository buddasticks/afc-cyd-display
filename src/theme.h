// Colour themes: button, loaded and unloaded colours, saved to flash.
#ifndef THEME_H
#define THEME_H

#include <Arduino.h>
#include "lvgl.h"

#define THEME_PALETTE_COUNT 8
#define THEME_SLOT_BUTTON   0
#define THEME_SLOT_LOADED   1
#define THEME_SLOT_UNLOADED 2

const char *theme_palette_name(int idx);
int         theme_get_slot(int slot);            // palette index for a slot
void        theme_set_slot(int slot, int idx);   // saves to flash
lv_color_t  theme_slot_color(int slot);          // ready for lv_obj_set_style_bg_color
lv_color_t  theme_grey(void);                    // used for unset buttons

#endif // THEME_H
