#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp_https_server.h>
#include "led_engine.h"
#include "storage.h"
#include "wifi_manager.h"
#include "sports_tracker.h"
#include "ota_updater.h"

class IlluminatiHttpsServer {
public:
    IlluminatiHttpsServer(LedEngine& leds, Storage& storage, WifiManager& wifi,
                          SportsTracker& sports, OtaUpdater& ota, SemaphoreHandle_t ledMutex);

    bool begin();
    void stop();
    bool isRunning() const { return handle_ != nullptr; }

private:
    LedEngine& leds_;
    Storage& storage_;
    WifiManager& wifi_;
    SportsTracker& sports_;
    OtaUpdater& ota_;
    SemaphoreHandle_t ledMutex_;
    httpd_handle_t handle_ = nullptr;

    static esp_err_t readBody(httpd_req_t* req, String& out, size_t maxBytes = 16384);
    static esp_err_t sendJson(httpd_req_t* req, const char* status, const String& json);
    static esp_err_t sendGzipAsset(httpd_req_t* req, const char* contentType,
                                   const uint8_t* data, size_t len);

    static esp_err_t onRoot(httpd_req_t* req);
    static esp_err_t onMap(httpd_req_t* req);
    static esp_err_t onDocs(httpd_req_t* req);
    static esp_err_t onOpenApi(httpd_req_t* req);
    static esp_err_t onFavicon(httpd_req_t* req);
    static esp_err_t onStatus(httpd_req_t* req);
    static esp_err_t onRoutine(httpd_req_t* req);
    static esp_err_t onMapGet(httpd_req_t* req);
    static esp_err_t onMapSave(httpd_req_t* req);
    static esp_err_t onMapClear(httpd_req_t* req);
    static esp_err_t onMapPixel(httpd_req_t* req);
    static esp_err_t onSchoolsList(httpd_req_t* req);
    static esp_err_t onSportsUpdate(httpd_req_t* req);
    static esp_err_t onSportsRefresh(httpd_req_t* req);
    static esp_err_t onSportsTest(httpd_req_t* req);
    static esp_err_t onAlertTrigger(httpd_req_t* req);
    static esp_err_t onAlertStop(httpd_req_t* req);
    static esp_err_t onSettingsSave(httpd_req_t* req);
    static esp_err_t onTestOrder(httpd_req_t* req);
    static esp_err_t onWifiScan(httpd_req_t* req);
    static esp_err_t onWifiSave(httpd_req_t* req);
    static esp_err_t onWifiReset(httpd_req_t* req);
    static esp_err_t onOtaConfig(httpd_req_t* req);
    static esp_err_t onOtaCheck(httpd_req_t* req);
    static esp_err_t onOtaInstall(httpd_req_t* req);
};
