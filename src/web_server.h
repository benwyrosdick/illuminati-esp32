#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "led_engine.h"
#include "storage.h"
#include "wifi_manager.h"

class IlluminatiWebServer {
public:
    IlluminatiWebServer(LedEngine& leds, Storage& storage, WifiManager& wifi);

    void begin();
    void loop();

    bool consumeRoutineDirty();

private:
    WebServer server_;
    LedEngine& leds_;
    Storage& storage_;
    WifiManager& wifi_;

    bool routineDirty_ = false;
    uint32_t routineDirtyAtMs_ = 0;

    void sendCorsHeaders();
    void sendJson(int code, const JsonDocument& doc);
    void populateRoutineJson(JsonObject obj, const RoutineState& st);

    void handleRoot();
    void handleStatus();
    void handleLegacyOff();
    void handleLegacyRoutine();
    void handleApiRoutine();
    void handleApiSettings();
    void handleTestOrder();
    void handleWifiScan();
    void handleWifiSave();
    void handleWifiReset();
    void handleCaptiveOrNotFound();

    void markRoutineDirty();
};
