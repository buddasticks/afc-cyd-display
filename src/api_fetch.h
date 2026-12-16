#ifndef API_FETCH_H
#define API_FETCH_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "moonraker.h"
#include "debug.hpp"

extern float eventTime;

// Print state from Moonraker (print_stats and display_status)
extern String printState;      // "printing", "paused", "standby", ...
extern String printFilename;
extern float  printProgress;   // 0.0 to 1.0

// Moonraker query for the AFC objects the parser reads (one request).
// Object names with spaces are URL-encoded as %20.
#define AFC_QUERY_PATH "/printer/objects/query?AFC&AFC_lane%20lane1&AFC_lane%20lane2&AFC_lane%20lane3&AFC_lane%20lane4&AFC_extruder%20extruder&AFC_hub%20HTLF_1&print_stats&display_status"


#define NUM_LEGS    12   // TODO: support dynamic number of legs/lanes
extern bool legLoad[NUM_LEGS];
extern int  legLane[NUM_LEGS];
extern int  legColor[NUM_LEGS];
extern int  legMapTool[NUM_LEGS];

extern const char* currentLoad;
extern char currentLoadBuffer[32];
extern bool toolLoaded;
extern String extruderLaneLoaded;
extern bool loadedToHub;
extern bool currentLoadChanged;
extern int numUnits;
extern int numLanes;

void fetchDataTask(void *pvParameters);
void ParseAPIResponse(const String& jsonResponse);
extern  HTTPClient http;

extern String apiURL;
extern TaskHandle_t apiFetchTaskHandle;
extern uint32_t lastApiUpdate;

#endif // API_FETCH_H
