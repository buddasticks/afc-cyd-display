// Programmable buttons. Labels and commands are stored in flash and can be
// changed from the web page at /buttons. The display reads them when it builds
// its screens and runs the stored command when a button is pressed.
#include "custom_buttons.h"
#include "theme.h"
#include "ui.h"
#include "moonraker.h"
#include "lvgl.h"
#include <Preferences.h>

#define LABEL_MAX 24
#define CMD_MAX   120

struct BtnDef {
    const char *name;   // shown on the web page
    const char *label;  // default label ('|' starts a new line)
    const char *cmd;    // default G-code; empty means no command
};

static const BtnDef defs[BTN_COUNT] = {
    {"Unload",       "Unload",       "BT_TOOL_UNLOAD"},
    {"AFC Brush",    "AFC Brush",    "AFC_BRUSH"},
    {"AFC Park",     "AFC Park",     "AFC_PARK"},
    {"G28",          "G28",          "G28"},
    {"AFC Unselect", "AFC|Unselect", "AFC_UNSELECT_TOOL"},
    {"Spare 1",      "Spare 1",      ""},
    {"Spare 2",      "Spare 2",      ""},
    {"Spare 3",      "Spare 3",      ""},
    {"Spare 4",      "Spare 4",      ""},
    {"Spare 5",      "Spare 5",      ""},
};

static const char *group_name(int id)
{
    return (id < 4) ? "Lane screen" : "Second page";
}

static Preferences prefs;
static const char *NS = "buttons";

// ---- storage ----

String buttons_get_label(int id)
{
    if (id < 0 || id >= BTN_COUNT) return "";
    prefs.begin(NS, true);
    String v = prefs.getString(("l" + String(id)).c_str(), defs[id].label);
    prefs.end();
    return v;
}

static String get_cmd(int id)
{
    if (id < 0 || id >= BTN_COUNT) return "";
    prefs.begin(NS, true);
    String v = prefs.getString(("c" + String(id)).c_str(), defs[id].cmd);
    prefs.end();
    v.trim();
    return v;
}

bool buttons_has_command(int id)
{
    return get_cmd(id).length() > 0;
}

void buttons_run(int id)
{
    String cmd = get_cmd(id);
    if (cmd.length() == 0) return;
    moonraker.post_gcode_to_queue(cmd);
}

// ---- display ----

static void set_btn_label(lv_obj_t *btn, const String &text)
{
    if (btn == NULL) return;
    lv_obj_t *lbl = lv_obj_get_child(btn, 0);
    if (lbl == NULL) return;
    String t = text;
    t.replace("|", "\n");
    lv_label_set_text(lbl, t.c_str());
}

static void set_btn_colour(lv_obj_t *btn, int id)
{
    if (btn == NULL) return;
    lv_obj_set_style_bg_color(btn,
        buttons_has_command(id) ? theme_slot_color(THEME_SLOT_BUTTON) : theme_grey(),
        LV_PART_MAIN | LV_STATE_DEFAULT);
}

extern "C" void buttons_apply_page1(void)
{
    set_btn_label(ui_BtnUnload, buttons_get_label(0));
    set_btn_label(ui_BtnBrush,  buttons_get_label(1));
    set_btn_label(ui_BtnCut,    buttons_get_label(2));
    set_btn_label(ui_BtnG32,    buttons_get_label(3));

    set_btn_colour(ui_BtnUnload, 0);
    set_btn_colour(ui_BtnBrush,  1);
    set_btn_colour(ui_BtnCut,    2);
    set_btn_colour(ui_BtnG32,    3);
}

// ---- web page ----

static String esc(const String &s)
{
    String o;
    o.reserve(s.length() + 8);
    for (size_t i = 0; i < s.length(); i++) {
        char c = s[i];
        switch (c) {
            case '&': o += "&amp;";  break;
            case '<': o += "&lt;";   break;
            case '>': o += "&gt;";   break;
            case '"': o += "&quot;"; break;
            default:  o += c;
        }
    }
    return o;
}

String buttons_nav_link(void)
{
    return "<p><a href='/buttons'>Button setup</a></p>";
}

String buttons_page_html(void)
{
    String h;
    h.reserve(4096);
    h += "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
    h += "<title>Button setup</title></head><body>";
    h += "<h3>Button setup</h3>";
    h += "<p>Use | in a label to start a new line. Saving restarts the device so the display updates.</p>";
    h += "<form method='POST' action='/buttons'><table cellpadding='4'>";
    h += "<tr><th>Button</th><th>Label</th><th>G-code command</th></tr>";

    for (int i = 0; i < BTN_COUNT; i++) {
        h += "<tr><td>";
        h += group_name(i);
        h += " - ";
        h += defs[i].name;
        h += "</td><td><input name='l" + String(i) + "' value='" + esc(buttons_get_label(i)) +
             "' maxlength='" + String(LABEL_MAX) + "' size='14'></td>";
        h += "<td><input name='c" + String(i) + "' value='" + esc(get_cmd(i)) +
             "' maxlength='" + String(CMD_MAX) + "' size='40'></td></tr>";
    }

    h += "</table><br><input type='submit' value='Save and restart'></form>";
    h += "<p><a href='/'>Back to Wi-Fi setup</a></p></body></html>";
    return h;
}

// ---- saving ----

static void restart_task(void *param)
{
    vTaskDelay(pdMS_TO_TICKS(1500));
    ESP.restart();
}

void buttons_save_request(AsyncWebServerRequest *request)
{
    prefs.begin(NS, false);
    for (int i = 0; i < BTN_COUNT; i++) {
        String lk = "l" + String(i);
        String ck = "c" + String(i);

        if (request->hasParam(lk, true)) {
            String v = request->getParam(lk, true)->value();
            v.trim();
            if (v.length() == 0) v = defs[i].label;
            if (v.length() > LABEL_MAX) v = v.substring(0, LABEL_MAX);
            prefs.putString(lk.c_str(), v);
        }
        if (request->hasParam(ck, true)) {
            String v = request->getParam(ck, true)->value();
            v.trim();
            if (v.length() > CMD_MAX) v = v.substring(0, CMD_MAX);
            prefs.putString(ck.c_str(), v);   // empty is allowed: the button does nothing
        }
    }
    prefs.end();

    request->send(200, "text/html",
        "<html><body><p>Saved. The device is restarting to update the display.</p>"
        "<p><a href='/buttons'>Back to button setup</a></p></body></html>");

    xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
}
