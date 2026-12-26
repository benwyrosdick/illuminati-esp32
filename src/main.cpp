#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "config.h"
#include "schools.h"
#include "led_engine.h"
#include "storage.h"
#include "wifi_manager.h"
#include "sports_tracker.h"
#include "ota_updater.h"
#include "web_server.h"
#include "https_server.h"

static Storage storage;
static LedEngine ledEngine;
static WifiManager wifiManager;
static SportsTracker sportsTracker;
static OtaUpdater otaUpdater;
static IlluminatiWebServer webServer(ledEngine, storage, wifiManager, sportsTracker, otaUpdater);
static SemaphoreHandle_t ledMutex = nullptr;
static IlluminatiHttpsServer* httpsServer = nullptr;

static bool resetBtnHeld = false;
static uint32_t resetBtnPressedAt = 0;

static void pollResetButton() {
    bool pressed = (digitalRead(RESET_BUTTON_PIN) == LOW);
    if (pressed) {
        if (!resetBtnHeld) {
            resetBtnHeld = true;
            resetBtnPressedAt = millis();
        } else if (millis() - resetBtnPressedAt >= RESET_HOLD_MS) {
            Serial.println("[System] BOOT button held 5s -> clearing Wi-Fi & starting setup AP");
            storage.clearWifiCredentials();
            NetworkConfig net = wifiManager.config();
            net.ssid = "";
            net.password = "";
            wifiManager.updateConfig(net, true);
            resetBtnHeld = false;
            delay(500);
        }
    } else {
        resetBtnHeld = false;
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println();
    Serial.println("========================================");
    Serial.println("         Illuminati ESP32 Boot          ");
    Serial.println("========================================");

    pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
    ledMutex = xSemaphoreCreateMutex();

    HardwareConfig hw;
    RoutineState routine;
    NetworkConfig net;
    SportsConfig sportsCfg;
    OtaConfig otaCfg;

    storage.loadHardware(hw);
    storage.loadRoutine(routine);
    storage.loadNetwork(net);
    storage.loadSports(sportsCfg);
    storage.loadOta(otaCfg);

    Serial.printf("[System] Firmware v%s (%s %s)\n", FIRMWARE_VERSION, __DATE__, __TIME__);
    Serial.printf("[LED] Pin=GPIO%u, Pixels=%u, Order=%s, Top=%u, Dir=%s\n",
                  hw.dataPin, hw.numPixels, hw.pixelOrder.c_str(),
                  hw.topLight, hw.clockwise ? "cw" : "ccw");
    Serial.printf("[LED] Initial routine='%s', brightness=%u%%, colors=%u\n",
                  routine.name.c_str(), routine.brightness, routine.colorCount);
    const SchoolInfo& school = findSchool(sportsCfg.schoolId);
    Serial.printf("[Sports] %s (%s) MBB=%s, CFB=%s, PreGame=%s(%um), Ambiance=%s, Poll=%us\n",
                  school.name, school.abbr,
                  sportsCfg.basketballEnabled ? "on" : "off",
                  sportsCfg.footballEnabled ? "on" : "off",
                  sportsCfg.pregameEnabled ? "on" : "off",
                  sportsCfg.pregameMinutes,
                  sportsCfg.gameAmbiance ? "on" : "off",
                  sportsCfg.livePollSec);

    ledEngine.setTeamTheme(school.primary, school.secondary, school.rallyCry);
    ledEngine.begin(hw, routine);

    static Pixel3D savedMap[MAX_PIXELS];
    uint16_t mapCount = storage.loadMap3D(savedMap, MAX_PIXELS);
    if (mapCount > 0) {
        ledEngine.setMap3D(savedMap, mapCount);
        Serial.printf("[LED] Loaded 3D map (%u pixels)\n", mapCount);
    }

    wifiManager.begin(net);
    sportsTracker.begin(sportsCfg);
    webServer.begin();

    httpsServer = new IlluminatiHttpsServer(ledEngine, storage, wifiManager, sportsTracker, otaUpdater, ledMutex);
    httpsServer->begin();

    otaUpdater.begin(
        otaCfg,
        &sportsTracker,
        []() { if (httpsServer) httpsServer->stop(); },
        []() { if (httpsServer) httpsServer->begin(); }
    );
}

void loop() {
    wifiManager.loop();

    if (xSemaphoreTake(ledMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        webServer.loop();
        sportsTracker.loop(ledEngine);
        ledEngine.loop();

        if (!ledEngine.isCalibrationActive()) {
            sportsTracker.setPaused(false);
        }

        if (webServer.consumeRoutineDirty()) {
            storage.saveRoutine(ledEngine.state());
        }
        xSemaphoreGive(ledMutex);
    }

    pollResetButton();
}
