#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "led_engine.h"
#include "storage.h"
#include "wifi_manager.h"
#include "sports_tracker.h"
#include "ota_updater.h"

class IlluminatiWebServer {
public:
    IlluminatiWebServer(LedEngine& leds, Storage& storage, WifiManager& wifi,
                        SportsTracker& sports, OtaUpdater& ota);

    void begin();
    void loop();

    bool consumeRoutineDirty();

private:
    WebServer server_;
    LedEngine& leds_;
    Storage& storage_;
    WifiManager& wifi_;
    SportsTracker& sports_;
    OtaUpdater& ota_;

    bool routineDirty_ = false;
    uint32_t routineDirtyAtMs_ = 0;

    bool otaOk_ = false;
    size_t otaBytesWritten_ = 0;
    String otaError_;
    bool pendingReboot_ = false;
    uint32_t rebootAtMs_ = 0;

    void sendCorsHeaders();
    void sendJson(int code, const JsonDocument& doc);
    void populateRoutineJson(JsonObject obj, const RoutineState& st);

    void handleRoot();
    void handleMap();
    void handleDocs();
    void handleOpenApi();
    void handleStatus();
    void handleLegacyOff();
    void handleLegacyRoutine();
    void handleApiRoutine();
    void handleApiSettings();
    void handleTestOrder();
    void handleWifiScan();
    void handleWifiSave();
    void handleWifiReset();
    void handleSchoolsList();
    void handleSportsUpdate();
    void handleSportsRefresh();
    void handleSportsTest();
    void handleAlertTrigger();
    void handleAlertStop();
    void handleOtaUpload();
    void handleOtaComplete();
    void handleOtaConfig();
    void handleOtaCheck();
    void handleOtaInstall();
    void handleMapGet();
    void handleMapSave();
    void handleMapClear();
    void handleMapPixel();
    void handleCaptiveOrNotFound();

    void markRoutineDirty();
};
