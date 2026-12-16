#include "theme.h"
#include <Preferences.h>

// The panel has red and blue swapped (rgb_order = true in the LovyanGFX config).
// Palette values below are the colours you see on screen; vis() swaps them
// before they go to LVGL.
static const uint32_t palette[THEME_PALETTE_COUNT] = {
    0xF69520,  // Orange
    0x2095F6,  // Blue
    0x00C853,  // Green
    0xE53935,  // Red
    0xFFD600,  // Yellow
    0x9C27B0,  // Purple
    0x00BCD4,  // Cyan
    0x607D8B,  // Blue-grey
};
static const char *names[THEME_PALETTE_COUNT] = {
    "Orange", "Blue", "Green", "Red", "Yellow", "Purple", "Cyan", "Blue-grey"
};

// Defaults: button orange, loaded green, unloaded red
static const int  defaults[3] = {0, 2, 3};
static const char *keys[3]    = {"btn", "load", "unld"};

static int  cache[3];
static bool cached = false;
static Preferences prefs;

static void load_cache(void)
{
    if (cached) return;
    prefs.begin("theme", true);
    for (int i = 0; i < 3; i++) {
        cache[i] = prefs.getInt(keys[i], defaults[i]);
        if (cache[i] < 0 || cache[i] >= THEME_PALETTE_COUNT) cache[i] = defaults[i];
    }
    prefs.end();
    cached = true;
}

static lv_color_t vis(uint32_t rgb)
{
    return lv_color_hex(((rgb & 0xFF) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 0xFF));
}

const char *theme_palette_name(int idx)
{
    return names[((idx % THEME_PALETTE_COUNT) + THEME_PALETTE_COUNT) % THEME_PALETTE_COUNT];
}

int theme_get_slot(int slot)
{
    load_cache();
    return cache[slot];
}

void theme_set_slot(int slot, int idx)
{
    load_cache();
    cache[slot] = ((idx % THEME_PALETTE_COUNT) + THEME_PALETTE_COUNT) % THEME_PALETTE_COUNT;
    prefs.begin("theme", false);
    prefs.putInt(keys[slot], cache[slot]);
    prefs.end();
}

lv_color_t theme_slot_color(int slot)
{
    load_cache();
    return vis(palette[cache[slot]]);
}

lv_color_t theme_grey(void)
{
    return vis(0x555555);
}
