#include "api_fetch.h"

#undef DEBUG_OUTPUT_FETCH

// Home screen data, in ui_status.cpp
void home_parse(JsonObject status);

String apiURL;
float eventTime;

bool legLoad[NUM_LEGS];
int  legColor[NUM_LEGS];
int  legLane[NUM_LEGS];
int  legMapTool[NUM_LEGS];

const char *currentLoad;
bool toolLoaded;
String extruderLaneLoaded = "-none-";
bool loadedToHub;
bool currentLoadChanged;
char currentLoadBuffer[32] = "";
int numUnits;
int numLanes;
uint32_t lastApiUpdate;
String printState;
String printFilename;
float  printProgress = 0.0f;
HTTPClient http;

void fetchDataTask(void *pvParameters)
{
    while (true)
    {
        if (WiFi.status() == WL_CONNECTED && !apiURL.isEmpty())
        {
#ifdef DEBUG_OUTPUT_FETCH
            DEBUG_PRINT("Trying to grab API data \n");
#endif
            http.begin(apiURL);
            int httpResponseCode = http.GET();

            if (httpResponseCode == 200)
            {
                String payload = http.getString();
#ifdef DEBUG_OUTPUT_FETCH
                DEBUG_PRINTLN("Received data:");
                DEBUG_PRINTLN(payload);
#endif
                ParseAPIResponse(payload);
            }
            else
            {
                DEBUG_PRINT("HTTP error: ");
                DEBUG_PRINTLN(httpResponseCode);
            }
            http.end();
            moonraker.get_printer_ready();
            if (!moonraker.unready)
            {
                moonraker.get_printer_info();
            }
        }
        else
        {
            DEBUG_PRINTLN("Wi-Fi not connected or API URL not set");
        }
        lastApiUpdate = xTaskGetTickCount();
        vTaskDelay(pdMS_TO_TICKS(900));
    }
}

// Parses the response from AFC_QUERY_PATH. AFC 1.3.0 reports each lane,
// the extruder and the hub as separate Klipper objects, so each one is read
// by name. The globals filled here are the ones the UI already reads.
void ParseAPIResponse(const String &jsonResponse)
{
#ifdef DEBUG_OUTPUT_FETCH
    DEBUG_PRINTLN("Running API Parse");
#endif
    DynamicJsonDocument doc(16384);
    DeserializationError error = deserializeJson(doc, jsonResponse);

    if (error)
    {
        DEBUG_PRINT("Failed to parse JSON: ");
        DEBUG_PRINTLN(error.f_str());
        return;
    }

    JsonObject status = doc["result"]["status"];
    if (status.isNull())
    {
        DEBUG_PRINTLN("Status key not found in JSON.");
        return;
    }

    eventTime = doc["result"]["eventtime"].as<float>();
    home_parse(status);

    // ---- Print state ----
    JsonObject ps = status["print_stats"];
    if (!ps.isNull()) {
        printState    = ps["state"].as<String>();
        printFilename = ps["filename"].as<String>();
    }
    JsonObject ds = status["display_status"];
    if (!ds.isNull()) {
        printProgress = ds["progress"] | 0.0f;
    }

    // ---- AFC top-level: current lane being loaded ----
    JsonObject afc = status["AFC"];
    currentLoadChanged = false;
    if (!afc.isNull())
    {
        const char *load = afc["current_load"].as<const char *>();
        if (load == nullptr)
        {
            if (currentLoadBuffer[0] != '\0')
            {
                currentLoadBuffer[0] = '\0';
                currentLoadChanged = true;
            }
        }
        else if (strcmp(currentLoadBuffer, load) != 0)
        {
            strncpy(currentLoadBuffer, load, sizeof(currentLoadBuffer) - 1);
            currentLoadBuffer[sizeof(currentLoadBuffer) - 1] = '\0';
            currentLoadChanged = true;
        }
        currentLoad = currentLoadBuffer;
    }

    // ---- Lanes: "AFC_lane lane1" .. "AFC_lane lane4" ----
    for (int n = 0; n < 4; ++n)
    {
        String key = "AFC_lane lane" + String(n + 1);
        JsonObject lane = status[key];

        if (lane.isNull())
        {
            legLoad[n] = false;
            legLane[n] = n + 1;
            legMapTool[n] = -1;
            legColor[n] = 0;
            DEBUG_PRINT("Lane object not found: ");
            DEBUG_PRINTLN(key);
            continue;
        }

        legLoad[n] = lane["load"] | false;
        legLane[n] = lane["lane"] | (n + 1);

        // LED colour comes as "#rrggbb"; the UI wants an integer
        String sLedColor = lane["filament_status_led"].as<String>();
        sLedColor.replace("#", "0x");
        legColor[n] = (int)strtol(sLedColor.c_str(), NULL, 16);

        // "map" is an array such as ["T0"]; use the first entry
        legMapTool[n] = -1;
        JsonArray maps = lane["map"].as<JsonArray>();
        if (!maps.isNull() && maps.size() > 0)
        {
            String smap = maps[0].as<String>();
            if (smap.length() == 2 && smap[0] == 'T')
                legMapTool[n] = (int)(smap[1] - '0');
        }

#ifdef DEBUG_OUTPUT_FETCH
        DEBUG_PRINT("lane ");
        DEBUG_PRINT(legLane[n]);
        DEBUG_PRINT(" - Load: ");
        DEBUG_PRINT(legLoad[n] ? "true" : "false");
        DEBUG_PRINT(", Material: ");
        DEBUG_PRINTLN(lane["material"].as<String>());
#endif
    }

    // ---- Extruder: which lane is in the tool and whether the tool sensor sees it ----
    JsonObject extruder = status["AFC_extruder extruder"];
    if (!extruder.isNull())
    {
        toolLoaded = extruder["tool_start_status"] | false;

        const char *laneLoaded = extruder["lane_loaded"].as<const char *>();
        extruderLaneLoaded = (laneLoaded == nullptr) ? "-none-" : String(laneLoaded);
    }
    else
    {
        DEBUG_PRINTLN("Extruder object not found.");
    }

    // ---- Hub: state of the hub sensor ----
    JsonObject hub = status["AFC_hub HTLF_1"];
    if (!hub.isNull())
    {
        loadedToHub = hub["state"] | false;
    }
    else
    {
        DEBUG_PRINTLN("Hub object not found.");
    }

#ifdef DEBUG_OUTPUT_FETCH
    DEBUG_PRINT("Tool Status: ");
    DEBUG_PRINTLN(toolLoaded ? "true" : "false");
    DEBUG_PRINT("Current Load: ");
    DEBUG_PRINTLN(currentLoadBuffer);
#endif
}
