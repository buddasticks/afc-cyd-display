// Programmable buttons: labels and G-code commands saved to flash,
// edited from the web page at /buttons.
#ifndef CUSTOM_BUTTONS_H
#define CUSTOM_BUTTONS_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>

#define BTN_COUNT 10  // 0-3 first page, 4-9 second page

// C++ API
String buttons_get_label(int id);
bool   buttons_has_command(int id);
void   buttons_run(int id);
String buttons_page_html(void);
String buttons_nav_link(void);
void   buttons_save_request(AsyncWebServerRequest *request);

#ifdef __cplusplus
extern "C" {
#endif
// Called from the generated lane screen so its labels use the saved values
void buttons_apply_page1(void);
#ifdef __cplusplus
}
#endif

#endif // CUSTOM_BUTTONS_H