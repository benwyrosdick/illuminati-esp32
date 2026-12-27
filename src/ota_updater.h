#pragma once

#include <Arduino.h>
#include <functional>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "config.h"

class SportsTracker;

struct OtaConfig {
    bool autoUpdate = DEFAULT_OTA_AUTO;
    String repo = DEFAULT_GITHUB_REPO;
    uint16_t checkIntervalHours = DEFAULT_OTA_CHECK_HOURS;
};

struct OtaStatus {
    String state = "idle";  // idle, checking, up_to_date, available, downloading, rebooting, error
    String currentVersion = FIRMWARE_VERSION;
    String latestVersion;
    String assetName;
    String assetUrl;
    bool updateAvailable = false;
    uint8_t progress = 0;
    uint32_t lastCheckMs = 0;
    String lastError;
};

class OtaUpdater {
public:
    OtaUpdater();

    void begin(const OtaConfig& cfg,
               SportsTracker* sports,
               std::function<void()> stopHttpsCb,
               std::function<void()> startHttpsCb);
    void loop();

    void updateConfig(const OtaConfig& cfg);
    void requestCheck(bool installIfNewer = false);
    void requestInstall();

    OtaConfig config() const;
    OtaStatus status() const;

    static int compareSemver(const String& a, const String& b);

private:
    mutable SemaphoreHandle_t mutex_ = nullptr;
    OtaConfig cfg_;
    OtaStatus st_;
    SportsTracker* sports_ = nullptr;
    std::function<void()> stopHttpsCb_;
    std::function<void()> startHttpsCb_;

    volatile bool checkRequested_ = false;
    volatile bool installOnCheck_ = false;
    volatile bool installRequested_ = false;
    volatile bool workerRunning_ = false;
    bool pendingWorkerInstallOnly_ = false;
    bool pendingWorkerAutoInstall_ = false;
    bool bootCheckDone_ = false;
    uint32_t wifiConnectedAtMs_ = 0;
    uint32_t lastScheduledCheckMs_ = 0;

    static void workerEntry(void* param);
    void runWorker();

    bool checkLatestRelease(const String& repo, OtaStatus& outStatus);
    bool downloadAndInstall(const String& url);
    void setStatus(const OtaStatus& next);
};
