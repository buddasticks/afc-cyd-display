// Hold-to-activate and print lock for command buttons. Saved to flash per button.
#ifndef HOLD_H
#define HOLD_H

#include <Arduino.h>
#include "lvgl.h"

// Ids 0-9 are the custom buttons (same as custom_buttons)
#define HOLD_ID_CONTROL     10   // 10-16: the seven AFC controls
#define HOLD_ID_ACTIVATE    17
#define HOLD_ID_EJECT       18
#define HOLD_ID_CHANGE_TOOL 19
#define HOLD_ID_RECOVER     20
#define HOLD_ID_SET_LOADED  21
#define HOLD_COUNT          22

#define HOLD_DEFAULT_MS 1500
#define HOLD_MAX_MS     10000

uint32_t hold_get_ms(int id);
void     hold_set_ms(int id, uint32_t ms);

// A locked button does nothing while a print is running or paused
bool     hold_get_lock(int id);
void     hold_set_lock(int id, bool lock);

// Call once the button exists. Its normal CLICKED handler then only runs
// after the button has been held for the saved time.
void hold_guard(lv_obj_t *btn, int id);

#endif // HOLD_H