// Home screen dashboard: spool details per lane, AFC state, print progress and
// an error banner. Replaces the four macro buttons.
// Hooks: print_status_attach() at screen init, print_status_update() in the UI loop,
// home_parse() from the API parser.
#include "ui.h"
#include "api_fetch.h"
#include "ui_pages.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

static void remove_old_buttons(void);

// ---- data (written by the fetch task; fixed buffers, no heap) ----
struct Spool { char material[12]; uint32_t rgb; int grams; bool hasSpool; bool present; };
static Spool spool[4];
static char afcState[24], nextLane[12], curLoad[12], message[120];
static bool afcError;
static int  change, changes, layer, layers;

void home_parse(JsonObject status)
{
    JsonObject afc = status["AFC"];
    if (!afc.isNull()) {
        strlcpy(afcState, afc["current_state"] | "", sizeof(afcState));
        strlcpy(nextLane, afc["next_lane"] | "", sizeof(nextLane));
        strlcpy(curLoad,  afc["current_load"] | "", sizeof(curLoad));
        strlcpy(message,  afc["message"]["message"] | "", sizeof(message));
        afcError = afc["error_state"] | false;
        change   = afc["current_toolchange"] | 0;
        changes  = afc["number_of_toolchanges"] | 0;
    }
    for (int i = 0; i < 4; i++) {
        JsonObject lane = status["AFC_lane lane" + String(i + 1)];
        if (lane.isNull()) continue;
        strlcpy(spool[i].material, lane["material"] | "", sizeof(spool[i].material));
        const char *c = lane["color"] | "";
        spool[i].rgb      = (c[0] == '#') ? strtoul(c + 1, NULL, 16) : 0x808080;
        spool[i].grams    = (int)(lane["weight"] | 0.0f);
        spool[i].hasSpool = !lane["spool_id"].isNull();
        spool[i].present  = lane["prep"] | false;
    }
    // Outline the lane that is in the toolhead (direct mode: one lane per tool)
    JsonObject ex = status["AFC_extruder extruder"];
    if (!ex.isNull()) {
        strlcpy(curLoad, ex["lane_loaded"] | "", sizeof(curLoad));
    }

    JsonObject info = status["print_stats"]["info"];
    layer  = info["current_layer"] | 0;
    layers = info["total_layer"] | 0;
}

// ---- display ----

// This panel swaps red and blue, so swap them before drawing
static lv_color_t rgb(uint32_t c)
{
    return lv_color_make(c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF);
}

static lv_obj_t *card[4], *swatch[4], *matLbl[4], *gramLbl[4];
static lv_obj_t *stateLbl, *pctLbl, *track, *fill, *fileLbl, *countLbl, *banner, *bannerLbl;
static uint32_t lastDraw = 0;

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t colour)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_radius(o, 4, 0);
    lv_obj_set_style_bg_color(o, rgb(colour), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_clear_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
    return o;
}

static lv_obj_t *text(lv_obj_t *parent, int x, int y, int w, lv_label_long_mode_t mode)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_long_mode(l, mode);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_width(l, w);
    lv_label_set_text(l, "");
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);
    return l;
}

// Only redraw when the text changes, so scrolling isn't restarted
static void put(lv_obj_t *l, const char *s)
{
    if (strcmp(lv_label_get_text(l), s) != 0) lv_label_set_text(l, s);
}

// Setting a style always redraws, so only do it when the value changes
static void bg(lv_obj_t *o, lv_color_t c)
{
    if (lv_obj_get_style_bg_color(o, LV_PART_MAIN).full != c.full) lv_obj_set_style_bg_color(o, c, 0);
}

static void show(lv_obj_t *o, bool on)
{
    if (on) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
    else    lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

extern "C" void print_status_attach(void)
{
    if (ui_LaneSelect == NULL) return;
    remove_old_buttons();

    // Direct mode: there is no hub, so hide the Hub label
    if (ui_SwitchStatusPanel) lv_obj_add_flag(ui_SwitchStatusPanel, LV_OBJ_FLAG_HIDDEN);
    if (ui_LblHub)       lv_obj_add_flag(ui_LblHub, LV_OBJ_FLAG_HIDDEN);
    if (ui_LblHubStatus) lv_obj_add_flag(ui_LblHubStatus, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *s = ui_LaneSelect;

    for (int i = 0; i < 4; i++) {
        card[i] = box(s, 10 + i * 74, 70, 72, 80, 0x202028);
        swatch[i] = box(card[i], 6, 4, 60, 10, 0x808080);
        lv_obj_set_style_border_width(swatch[i], 1, 0);
        lv_obj_set_style_border_color(swatch[i], lv_color_white(), 0);
        matLbl[i]  = text(card[i], 0, 26, 72, LV_LABEL_LONG_DOT);
        gramLbl[i] = text(card[i], 0, 50, 72, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(matLbl[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_align(gramLbl[i], LV_TEXT_ALIGN_CENTER, 0);
    }

    stateLbl = text(s, 10, 154, 230, LV_LABEL_LONG_DOT);
    pctLbl   = text(s, 10, 172, 40, LV_LABEL_LONG_CLIP);
    track    = box(s, 54, 174, 186, 12, 0x404048);
    fill     = box(track, 0, 0, 0, 12, 0x20C060);
    fileLbl  = text(s, 10, 190, 230, LV_LABEL_LONG_SCROLL_CIRCULAR);
    countLbl = text(s, 10, 209, 230, LV_LABEL_LONG_DOT);

    banner    = box(s, 8, 152, 234, 84, 0xB00000);
    bannerLbl = text(banner, 6, 4, 222, LV_LABEL_LONG_DOT);
    lv_obj_set_height(bannerLbl, 76);
    show(banner, false);
}

// The four programmable buttons moved to the other pages, so the lane page
// only shows the dashboard. Delete the old panel and its buttons.
static void remove_old_buttons(void)
{
    if (ui_FuncPanel != NULL) lv_obj_del(ui_FuncPanel);
    ui_FuncPanel = NULL;
    ui_BtnUnload = NULL;
    ui_BtnBrush  = NULL;
    ui_BtnCut    = NULL;
    ui_BtnG32    = NULL;
}

// Moves "Tool:" up against the lane name
void print_status_update(void)
{
    if (stateLbl == NULL || lv_tick_elaps(lastDraw) < 500) return;
    lastDraw = lv_tick_get();


    char buf[140];
    for (int i = 0; i < 4; i++) {
        const Spool &sp = spool[i];
        bg(swatch[i], rgb(sp.present ? sp.rgb : 0x202028));
        put(matLbl[i], !sp.present ? "Empty" : (sp.material[0] ? sp.material : "--"));
        if (sp.present && sp.hasSpool) snprintf(buf, sizeof(buf), "%dg", sp.grams);
        else strcpy(buf, "");
        put(gramLbl[i], buf);
        // Yellow weight when under 100 g
        lv_color_t tc = sp.grams < 100 ? rgb(0xFFD000) : lv_color_white();
        if (lv_obj_get_style_text_color(gramLbl[i], LV_PART_MAIN).full != tc.full)
            lv_obj_set_style_text_color(gramLbl[i], tc, 0);

        // Outline the current lane
        char name[8];
        snprintf(name, sizeof(name), "lane%d", i + 1);
        lv_coord_t bw = strcmp(curLoad, name) == 0 ? 2 : 0;
        if (lv_obj_get_style_border_width(card[i], LV_PART_MAIN) != bw) {
            lv_obj_set_style_border_width(card[i], bw, 0);
            lv_obj_set_style_border_color(card[i], lv_color_white(), 0);
        }
    }

    // Printer state first, then AFC state (AFC shows Idle between tool changes)
    if (printState == "printing")
        snprintf(buf, sizeof(buf), "Printing - AFC %s%s%s", afcState[0] ? afcState : "--", nextLane[0] ? " > " : "", nextLane);
    else if (printState == "paused")
        snprintf(buf, sizeof(buf), "Paused - AFC %s%s%s", afcState[0] ? afcState : "--", nextLane[0] ? " > " : "", nextLane);
    else
        snprintf(buf, sizeof(buf), "AFC: %s %s", afcState[0] ? afcState : "--", nextLane);
    put(stateLbl, buf);

    bool printing = (printState == "printing" || printState == "paused");
    show(pctLbl, printing);
    show(track, printing);
    show(fileLbl, printing);
    show(countLbl, printing);
    if (printing) {
        int pct = (int)(printProgress * 100.0f + 0.5f);
        pct = constrain(pct, 0, 100);
        snprintf(buf, sizeof(buf), "%d%%", pct);
        put(pctLbl, buf);
        if (lv_obj_get_style_width(fill, LV_PART_MAIN) != 186 * pct / 100) lv_obj_set_width(fill, 186 * pct / 100);
        put(fileLbl, printFilename.c_str());

        int n = 0;
        buf[0] = '\0';
        if (printState == "paused") n = snprintf(buf, sizeof(buf), "PAUSED  ");
        if (layers > 0)  n += snprintf(buf + n, sizeof(buf) - n, "Layer %d/%d  ", layer, layers);
        if (changes > 0) snprintf(buf + n, sizeof(buf) - n, "Swap %d/%d", change, changes);
        put(countLbl, buf);
    }

    bool fault = afcError || message[0] != '\0';
    show(banner, fault);
    if (fault) put(bannerLbl, message[0] ? message : "AFC error. Check the printer.");
}
