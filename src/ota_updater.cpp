#include "ota_updater.h"
#include "sports_tracker.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Update.h>

// Buffered TLS reader for ArduinoJson (handles 16 KB TLS record boundaries cleanly)
struct OtaTlsReader {
    WiFiClient* client;
    uint8_t buf[512];
    size_t pos = 0;
    size_t len = 0;

    explicit OtaTlsReader(WiFiClient* c) : client(c) {}

    bool refill() {
        pos = 0;
        len = 0;
        uint32_t start = millis();
        while (millis() - start < 8000) {
            int avail = client->available();
            if (avail > 0) {
                int n = client->read(buf, min<size_t>(sizeof(buf), static_cast<size_t>(avail)));
                if (n > 0) {
                    len = static_cast<size_t>(n);
                    return true;
                }
            }
            if (!client->connected()) return false;
            vTaskDelay(pdMS_TO_TICKS(2));
        }
        return false;
    }

    int read() {
        if (pos >= len && !refill()) return -1;
        return buf[pos++];
    }

    size_t readBytes(char* out, size_t maxLen) {
        size_t total = 0;
        while (total < maxLen) {
            if (pos >= len && !refill()) break;
            size_t take = min(maxLen - total, len - pos);
            memcpy(out + total, buf + pos, take);
            pos += take;
            total += take;
        }
        return total;
    }
};

OtaUpdater::OtaUpdater() {
    mutex_ = xSemaphoreCreateMutex();
}

void OtaUpdater::begin(const OtaConfig& cfg,
                       SportsTracker* sports,
                       std::function<void()> stopHttpsCb,
                       std::function<void()> startHttpsCb) {
    sports_ = sports;
    stopHttpsCb_ = stopHttpsCb;
    startHttpsCb_ = startHttpsCb;
    updateConfig(cfg);
}

void OtaUpdater::updateConfig(const OtaConfig& cfg) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) == pdTRUE) {
        cfg_ = cfg;
        cfg_.repo.trim();
        if (cfg_.repo.length() == 0) cfg_.repo = DEFAULT_GITHUB_REPO;
        cfg_.checkIntervalHours = constrain(cfg_.checkIntervalHours, 1, 168);
        xSemaphoreGive(mutex_);
    }
}

void OtaUpdater::requestCheck(bool installIfNewer) {
    if (installIfNewer) installOnCheck_ = true;
    checkRequested_ = true;
}

void OtaUpdater::requestInstall() {
    installRequested_ = true;
}

OtaConfig OtaUpdater::config() const {
    OtaConfig c;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        c = cfg_;
        xSemaphoreGive(mutex_);
    }
    return c;
}

OtaStatus OtaUpdater::status() const {
    OtaStatus s;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        s = st_;
        xSemaphoreGive(mutex_);
    }
    return s;
}

void OtaUpdater::setStatus(const OtaStatus& next) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) == pdTRUE) {
        st_ = next;
        xSemaphoreGive(mutex_);
    }
}

static void parseSemverTriplet(const String& raw, int& maj, int& minV, int& pat) {
    maj = 0; minV = 0; pat = 0;
    String s = raw;
    s.trim();
    if (s.startsWith("v") || s.startsWith("V")) {
        s = s.substring(1);
    }
    int dash = s.indexOf('-');
    if (dash >= 0) s = s.substring(0, dash);
    int plus = s.indexOf('+');
    if (plus >= 0) s = s.substring(0, plus);

    int d1 = s.indexOf('.');
    if (d1 < 0) {
        maj = s.toInt();
        return;
    }
    maj = s.substring(0, d1).toInt();
    int d2 = s.indexOf('.', d1 + 1);
    if (d2 < 0) {
        minV = s.substring(d1 + 1).toInt();
        return;
    }
    minV = s.substring(d1 + 1, d2).toInt();
    pat = s.substring(d2 + 1).toInt();
}

int OtaUpdater::compareSemver(const String& a, const String& b) {
    int a1, a2, a3, b1, b2, b3;
    parseSemverTriplet(a, a1, a2, a3);
    parseSemverTriplet(b, b1, b2, b3);
    if (a1 != b1) return (a1 > b1) ? 1 : -1;
    if (a2 != b2) return (a2 > b2) ? 1 : -1;
    if (a3 != b3) return (a3 > b3) ? 1 : -1;
    return 0;
}

void OtaUpdater::loop() {
    if (workerRunning_) return;

    if (WiFi.status() != WL_CONNECTED) {
        wifiConnectedAtMs_ = 0;
        return;
    }

    uint32_t now = millis();
    if (wifiConnectedAtMs_ == 0) {
        wifiConnectedAtMs_ = now;
    }

    OtaConfig cfg = config();
    uint32_t intervalMs = static_cast<uint32_t>(cfg.checkIntervalHours) * 3600000UL;

    bool dueBoot = (!bootCheckDone_ && (now - wifiConnectedAtMs_) >= OTA_BOOT_CHECK_DELAY_MS);
    bool duePeriodic = (bootCheckDone_ && (now - lastScheduledCheckMs_) >= intervalMs);
    bool manualCheck = checkRequested_;
    bool manualInstall = installRequested_;

    if (!dueBoot && !duePeriodic && !manualCheck && !manualInstall) {
        return;
    }

    if (dueBoot || duePeriodic || manualCheck) {
        pendingWorkerInstallOnly_ = false;
        pendingWorkerAutoInstall_ = cfg.autoUpdate || installOnCheck_;
        checkRequested_ = false;
        installOnCheck_ = false;
        bootCheckDone_ = true;
        lastScheduledCheckMs_ = now;
    } else {
        installRequested_ = false;
        OtaStatus cur = status();
        if (cur.assetUrl.length() == 0) {
            pendingWorkerInstallOnly_ = false;
            pendingWorkerAutoInstall_ = true;
            bootCheckDone_ = true;
            lastScheduledCheckMs_ = now;
        } else {
            pendingWorkerInstallOnly_ = true;
            pendingWorkerAutoInstall_ = true;
        }
    }

    workerRunning_ = true;
    BaseType_t created = xTaskCreatePinnedToCore(
        workerEntry,
        "OtaWorker",
        10240,
        this,
        1,
        nullptr,
        0
    );
    if (created != pdPASS) {
        workerRunning_ = false;
        OtaStatus cur = status();
        cur.state = "error";
        cur.lastError = "Low memory starting OTA worker";
        setStatus(cur);
    }
}

void OtaUpdater::workerEntry(void* param) {
    auto* self = static_cast<OtaUpdater*>(param);
    self->runWorker();
    self->workerRunning_ = false;
    vTaskDelete(nullptr);
}

void OtaUpdater::runWorker() {
    OtaConfig cfg = config();
    bool installOnly = pendingWorkerInstallOnly_;
    bool wantAutoInstall = pendingWorkerAutoInstall_;

    if (installOnly) {
        OtaStatus cur = status();
        if (cur.assetUrl.length() > 0) {
            if (sports_) sports_->setPaused(true);
            vTaskDelay(pdMS_TO_TICKS(250));
            downloadAndInstall(cur.assetUrl);
            if (sports_) sports_->setPaused(false);
        }
        return;
    }

    OtaStatus cur = status();
    cur.state = "checking";
    cur.lastError = "";
    setStatus(cur);

    // Pause ESPN TLS polls briefly so we never overlap two TLS client contexts
    if (sports_) sports_->setPaused(true);
    vTaskDelay(pdMS_TO_TICKS(250));

    bool ok = checkLatestRelease(cfg.repo, cur);
    cur.lastCheckMs = millis();
    setStatus(cur);

    if (ok && cur.updateAvailable && cur.assetUrl.length() > 0 && wantAutoInstall) {
        Serial.printf("[GitHub OTA] Newer release %s > %s found; installing %s...\n",
                      cur.latestVersion.c_str(), cur.currentVersion.c_str(), cur.assetName.c_str());
        downloadAndInstall(cur.assetUrl);
    }

    if (sports_) sports_->setPaused(false);
}

bool OtaUpdater::checkLatestRelease(const String& repo, OtaStatus& outStatus) {
    Serial.printf("[GitHub OTA] Checking latest release for %s (current v%s)...\n",
                  repo.c_str(), FIRMWARE_VERSION);

    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(10);

    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(10000);

    String url = "https://api.github.com/repos/" + repo + "/releases/latest";
    if (!http.begin(client, url)) {
        outStatus.state = "error";
        outStatus.lastError = "HTTP begin failed";
        return false;
    }
    http.addHeader("User-Agent", "Illuminati-ESP32");
    http.addHeader("Accept", "application/vnd.github+json");

    int code = http.GET();
    if (code == HTTP_CODE_NOT_FOUND) {
        http.end();
        outStatus.state = "up_to_date";
        outStatus.latestVersion = "";
        outStatus.assetName = "";
        outStatus.assetUrl = "";
        outStatus.updateAvailable = false;
        outStatus.lastError = "No releases published yet";
        Serial.println("[GitHub OTA] No releases published yet (HTTP 404)");
        return true;
    }
    if (code != HTTP_CODE_OK) {
        http.end();
        outStatus.state = "error";
        outStatus.lastError = "GitHub HTTP " + String(code);
        Serial.printf("[GitHub OTA] Check failed: HTTP %d\n", code);
        return false;
    }

    JsonDocument filter;
    filter["tag_name"] = true;
    JsonObject aF = filter["assets"][0].to<JsonObject>();
    aF["name"] = true;
    aF["browser_download_url"] = true;

    JsonDocument doc;
    OtaTlsReader reader(http.getStreamPtr());
    DeserializationError derr = deserializeJson(
        doc, reader,
        DeserializationOption::Filter(filter),
        DeserializationOption::NestingLimit(16));
    http.end();

    if (derr) {
        outStatus.state = "error";
        outStatus.lastError = String("JSON: ") + derr.c_str();
        Serial.printf("[GitHub OTA] JSON parse failed: %s\n", derr.c_str());
        return false;
    }

    String tag = doc["tag_name"] | "";
    if (tag.length() == 0) {
        outStatus.state = "error";
        outStatus.lastError = "Missing tag_name";
        return false;
    }

    String chosenName;
    String chosenUrl;
    JsonArray assets = doc["assets"].as<JsonArray>();
    for (JsonObject a : assets) {
        String name = a["name"] | "";
        String dl = a["browser_download_url"] | "";
        if (name.endsWith("-ota.bin") && dl.length() > 0) {
            chosenName = name;
            chosenUrl = dl;
            break;
        }
        // Fallback: any .bin that isn't a merged factory image
        if (chosenUrl.length() == 0 && name.endsWith(".bin") && !name.endsWith("-factory.bin") && dl.length() > 0) {
            chosenName = name;
            chosenUrl = dl;
        }
    }

    outStatus.latestVersion = tag;
    outStatus.assetName = chosenName;
    outStatus.assetUrl = chosenUrl;
    outStatus.lastError = "";

    int cmp = compareSemver(tag, FIRMWARE_VERSION);
    if (cmp > 0 && chosenUrl.length() > 0) {
        outStatus.updateAvailable = true;
        outStatus.state = "available";
        Serial.printf("[GitHub OTA] Update available: %s -> %s (%s)\n",
                      FIRMWARE_VERSION, tag.c_str(), chosenName.c_str());
    } else if (cmp > 0) {
        outStatus.updateAvailable = false;
        outStatus.state = "error";
        outStatus.lastError = "Release " + tag + " has no *-ota.bin asset";
        Serial.printf("[GitHub OTA] Release %s missing *-ota.bin asset\n", tag.c_str());
    } else {
        outStatus.updateAvailable = false;
        outStatus.state = "up_to_date";
        Serial.printf("[GitHub OTA] Up to date (current v%s, latest %s)\n",
                      FIRMWARE_VERSION, tag.c_str());
    }
    return true;
}

bool OtaUpdater::downloadAndInstall(const String& initialUrl) {
    OtaStatus cur = status();
    cur.state = "downloading";
    cur.progress = 0;
    cur.lastError = "";
    setStatus(cur);

    // Temporarily stop HTTPS server (:443) so we have full heap headroom for TLS firmware streaming
    if (stopHttpsCb_) stopHttpsCb_();
    vTaskDelay(pdMS_TO_TICKS(150));

    String url = initialUrl;
    bool success = false;
    String failErr;

    for (int hop = 0; hop < 5; ++hop) {
        WiFiClientSecure client;
        client.setInsecure();
        client.setHandshakeTimeout(12);

        HTTPClient http;
        http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
        http.setTimeout(15000);
        const char* hdrs[] = {"Location"};
        http.collectHeaders(hdrs, 1);

        if (!http.begin(client, url)) {
            failErr = "Download begin failed";
            break;
        }
        http.addHeader("User-Agent", "Illuminati-ESP32");

        int code = http.GET();
        if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308) {
            String nextLoc = http.header("Location");
            http.end();
            if (nextLoc.length() == 0) {
                failErr = "Redirect missing Location";
                break;
            }
            Serial.printf("[GitHub OTA] Following redirect (%d)...\n", code);
            url = nextLoc;
            continue;
        }

        if (code != HTTP_CODE_OK) {
            failErr = "Download HTTP " + String(code);
            http.end();
            break;
        }

        int contentLen = http.getSize();
        if (contentLen > 0 && contentLen < 100000) {
            failErr = "Binary too small (" + String(contentLen) + "B)";
            http.end();
            break;
        }

        if (!Update.begin(contentLen > 0 ? static_cast<size_t>(contentLen) : UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            failErr = String("Update.begin: ") + Update.errorString();
            http.end();
            break;
        }

        WiFiClient* stream = http.getStreamPtr();
        uint8_t buf[2048];
        size_t writtenTotal = 0;
        uint32_t lastDataMs = millis();
        bool writeOk = true;

        while (true) {
            if (contentLen > 0 && writtenTotal >= static_cast<size_t>(contentLen)) {
                break;
            }
            int avail = stream->available();
            if (avail > 0) {
                size_t toRead = min<size_t>(sizeof(buf), static_cast<size_t>(avail));
                int n = stream->read(buf, toRead);
                if (n > 0) {
                    lastDataMs = millis();
                    if (Update.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
                        failErr = String("Update.write: ") + Update.errorString();
                        writeOk = false;
                        break;
                    }
                    writtenTotal += static_cast<size_t>(n);
                    if (contentLen > 0) {
                        uint8_t pct = static_cast<uint8_t>(min<uint32_t>(100U, (writtenTotal * 100U) / static_cast<size_t>(contentLen)));
                        if (pct != cur.progress && (pct % 5 == 0 || pct == 100)) {
                            cur.progress = pct;
                            setStatus(cur);
                        }
                    }
                }
            } else {
                if (!stream->connected()) break;
                if (millis() - lastDataMs > 15000) {
                    failErr = "Download stalled";
                    writeOk = false;
                    break;
                }
                vTaskDelay(pdMS_TO_TICKS(2));
            }
        }
        http.end();

        if (!writeOk || writtenTotal < 100000) {
            Update.abort();
            if (failErr.length() == 0) failErr = "Incomplete download (" + String(writtenTotal) + "B)";
            break;
        }
        if (contentLen > 0 && writtenTotal != static_cast<size_t>(contentLen)) {
            Update.abort();
            failErr = "Truncated download (" + String(writtenTotal) + "/" + String(contentLen) + ")";
            break;
        }
        if (!Update.end(true)) {
            failErr = String("Update.end: ") + Update.errorString();
            break;
        }

        success = true;
        Serial.printf("[GitHub OTA] Flashed %u bytes cleanly! Rebooting...\n",
                      static_cast<unsigned int>(writtenTotal));
        break;
    }

    if (success) {
        cur.state = "rebooting";
        cur.progress = 100;
        cur.lastError = "";
        setStatus(cur);
        vTaskDelay(pdMS_TO_TICKS(500));
        WiFi.disconnect(false, false);
        WiFi.mode(WIFI_OFF);
        vTaskDelay(pdMS_TO_TICKS(200));
        ESP.restart();
        return true;
    }

    Serial.printf("[GitHub OTA] Update failed: %s\n", failErr.c_str());
    cur.state = "error";
    cur.lastError = failErr.length() > 0 ? failErr : "Unknown OTA error";
    setStatus(cur);
    if (startHttpsCb_) startHttpsCb_();
    return false;
}
