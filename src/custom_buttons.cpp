// Programmable buttons. Labels and commands are stored in flash and can be
// changed from the web page at /buttons. The display reads them when it builds
// its screens and runs the stored command when a button is held.
// The same page sets the hold time and print lock for every command button.
#include "custom_buttons.h"
#include "hold.h"
#include "theme.h"
#include "ui.h"
#include "moonraker.h"
#include "lvgl.h"
#include <Preferences.h>

#define LABEL_MAX 24
#define FIRST_PAGE2_ID 4   // ids 0-3 were the lane-page buttons and are no longer used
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

// Buttons with a fixed command, listed by hold id from HOLD_ID_CONTROL up
struct FixedDef {
    const char *name;   // shown on the web page
    const char *cmd;    // what the button sends (n = the lane tapped)
};

// Hold ids HOLD_ID_CONTROL .. HOLD_COUNT-1, in order
static const FixedDef fixed_defs[HOLD_COUNT - HOLD_ID_CONTROL] = {
    {"AFC Brush",                  "AFC_BRUSH"},
    {"AFC Cut",                    "AFC_CUT"},
    {"AFC Kick",                   "AFC_KICK"},
    {"AFC Park",                   "AFC_PARK"},
    {"AFC Poop",                   "AFC_POOP"},
    {"BT Prep",                    "BT_PREP"},
    {"BT Tool Unload",             "BT_TOOL_UNLOAD"},
    {"Activate Lane",              "T<n> (the lane's tool)"},
    {"Eject Lane",                 "BT_LANE_EJECT LANE=n"},
    {"Change Tool",                "BT_CHANGE_TOOL LANE=n"},
    {"Recover Lane",               "AFC_RECOVER_LANE LANE=laneN"},
    {"Set Loaded",                 "SET_LANE_LOADED LANE=laneN"},
};

static const char *group_name(int id)
{
    (void)id;
    return "Second page";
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
            case '\'': o += "&#39;"; break;
            default:  o += c;
        }
    }
    return o;
}

String buttons_nav_link(void)
{
    return "<p><a href='/buttons'>Button setup</a></p>";
}

static String hold_input(int id)
{
    return "<input type='number' name='d" + String(id) + "' value='" +
           String(hold_get_ms(id) / 1000.0f, 1) +
           "' min='0' max='" + String(HOLD_MAX_MS / 1000) + "' step='0.1' style='width:5em'>";
}

static String lock_input(int id)
{
    return "<input type='checkbox' name='k" + String(id) + "'" +
           (hold_get_lock(id) ? " checked" : "") + ">";
}

String buttons_page_html(void)
{
    String h;
    h.reserve(10240);
    h += "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
    h += "<title>Button setup</title></head><body>";
    h += "<h3>Button setup</h3>";
    h += "<p>Use | in a label to start a new line. Hold is how many seconds a button must be held; "
         "0 means a single tap. Ticked buttons are locked while a print is running or paused. "
         "Saving restarts the device.</p>";
    h += "<form method='POST' action='/buttons'><table cellpadding='4'>";
    h += "<tr><th>Button</th><th>Label</th><th>G-code command</th><th>Hold (s)</th><th>Lock in print</th></tr>";

    h += "<tr><th colspan='5' style='text-align:left'>Second page: programmable</th></tr>";
    for (int i = FIRST_PAGE2_ID; i < BTN_COUNT; i++) {
        h += "<tr><td>";
        h += defs[i].name;
        h += "</td><td><input name='l" + String(i) + "' value='" + esc(buttons_get_label(i)) +
             "' maxlength='" + String(LABEL_MAX) + "' size='14'></td>";
        h += "<td><input name='c" + String(i) + "' value='" + esc(get_cmd(i)) +
             "' maxlength='" + String(CMD_MAX) + "' size='40'></td>";
        h += "<td>" + hold_input(i) + "</td><td>" + lock_input(i) + "</td></tr>";
    }

    h += "<tr><th colspan='5' style='text-align:left'>Fixed buttons: hold and lock only</th></tr>";
    for (int id = HOLD_ID_CONTROL; id < HOLD_COUNT; id++) {
        const FixedDef &f = fixed_defs[id - HOLD_ID_CONTROL];
        h += "<tr><td>" + String(f.name) + "</td><td></td><td><code>" + esc(String(f.cmd)) + "</code></td>";
        h += "<td>" + hold_input(id) + "</td><td>" + lock_input(id) + "</td></tr>";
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
    for (int i = FIRST_PAGE2_ID; i < BTN_COUNT; i++) {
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

    for (int id = 0; id < HOLD_COUNT; id++) {
        String dk = "d" + String(id);
        if (!request->hasParam(dk, true)) continue;
        // An unticked box is not sent at all
        hold_set_lock(id, request->hasParam("k" + String(id), true));
        String v = request->getParam(dk, true)->value();
        v.trim();
        if (v.length() == 0) continue;   // blank keeps the old value, not instant
        float secs = v.toFloat();
        if (secs < 0) continue;
        if (secs > HOLD_MAX_MS / 1000) secs = HOLD_MAX_MS / 1000;
        hold_set_ms(id, (uint32_t)(secs * 1000.0f + 0.5f));
    }

    request->send(200, "text/html",
        "<html><body><p>Saved. The device is restarting to update the display.</p>"
        "<p><a href='/buttons'>Back to button setup</a></p></body></html>");

    xTaskCreate(restart_task, "restart", 2048, NULL, 5, NULL);
}
