#include "wifi_manager.h"
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>

static const byte DNS_PORT = 53;

void WifiManager::begin(const NetworkConfig& cfg) {
    cfg_ = cfg;
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);
    WiFi.setSleep(false);  // Keep HTTP and mDNS fast and reliable even on weak Wi-Fi signals

    if (cfg_.ssid.length() > 0) {
        startStaConnect();
    } else {
        startSetupAp();
    }
}

void WifiManager::startStaConnect() {
    Serial.printf("[WiFi] Connecting to '%s'...\n", cfg_.ssid.c_str());
    servicesStarted_ = false;
    staConnecting_ = true;
    connectStartMs_ = millis();

    // Keep AP_STA if AP was already running so the HTTP response finishes cleanly;
    // once STA succeeds, we switch to WIFI_STA and turn off the setup AP.
    if (apActive_) {
        WiFi.mode(WIFI_AP_STA);
    } else {
        WiFi.mode(WIFI_STA);
    }
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
    WiFi.setHostname(cfg_.hostname.c_str());
    WiFi.begin(cfg_.ssid.c_str(), cfg_.password.c_str());
}

void WifiManager::startSetupAp() {
    if (apActive_) return;
    Serial.printf("[WiFi] Starting fallback setup AP '%s'...\n", AP_SSID);
    staConnecting_ = false;
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP_STA);  // AP_STA allows scanning nearby Wi-Fi networks
    if (strlen(AP_PASSWORD) >= 8) {
        WiFi.softAP(AP_SSID, AP_PASSWORD);
    } else {
        WiFi.softAP(AP_SSID);
    }
    delay(100);
    dnsServer_.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer_.start(DNS_PORT, "*", WiFi.softAPIP());
    apActive_ = true;
    Serial.printf("[WiFi] AP ready at http://%s\n", WiFi.softAPIP().toString().c_str());
}

void WifiManager::stopSetupAp() {
    if (!apActive_) return;
    dnsServer_.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apActive_ = false;
    Serial.println("[WiFi] Stopped fallback setup AP");
}

void WifiManager::startNetworkServices() {
    if (servicesStarted_) return;
    servicesStarted_ = true;

    MDNS.end();
    if (MDNS.begin(cfg_.hostname.c_str())) {
        MDNS.addService("http", "tcp", 80);
        MDNS.addService("https", "tcp", 443);
        MDNS.enableArduino(3232, false);
        Serial.printf("[mDNS] Reachable at http://%s.local and https://%s.local\n",
                      cfg_.hostname.c_str(), cfg_.hostname.c_str());
    } else {
        Serial.println("[mDNS] Failed to start mDNS responder");
    }

    ArduinoOTA.setHostname(cfg_.hostname.c_str());
    ArduinoOTA.setMdnsEnabled(false);  // mDNS already configured above
    ArduinoOTA.onStart([]() {
        Serial.println("[OTA] Wireless update starting...");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        static uint8_t lastPct = 255;
        uint8_t pct = (total > 0) ? static_cast<uint8_t>((progress * 100U) / total) : 0;
        if (pct / 20 != lastPct / 20 || pct == 100) {
            lastPct = pct;
            Serial.printf("[OTA] Progress: %u%%\n", pct);
        }
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("[OTA] Update complete! Rebooting...");
    });
    ArduinoOTA.onError([](ota_error_t err) {
        Serial.printf("[OTA] Error[%u]\n", static_cast<unsigned int>(err));
    });
    ArduinoOTA.begin();
    Serial.printf("[OTA] ArduinoOTA ready (%s.local:3232)\n", cfg_.hostname.c_str());

    configTzTime(cfg_.tz.c_str(), "pool.ntp.org", "time.nist.gov");
    Serial.printf("[NTP] Configured TZ='%s'\n", cfg_.tz.c_str());
}

void WifiManager::updateConfig(const NetworkConfig& cfg, bool reconnectWifi) {
    bool hostChanged = (cfg.hostname != cfg_.hostname);
    bool tzChanged = (cfg.tz != cfg_.tz);
    cfg_ = cfg;

    if (reconnectWifi) {
        if (cfg_.ssid.length() == 0) {
            forceSetupAp();
        } else {
            // Defer reconnect slightly so the HTTP response reaches the browser first
            pendingReconnect_ = true;
            pendingReconnectAtMs_ = millis() + 400;
        }
        return;
    }

    if (isStaConnected()) {
        if (hostChanged) {
            servicesStarted_ = false;
            startNetworkServices();
        } else if (tzChanged) {
            configTzTime(cfg_.tz.c_str(), "pool.ntp.org", "time.nist.gov");
        }
    }
}

void WifiManager::forceSetupAp() {
    pendingReconnect_ = false;
    staConnecting_ = false;
    servicesStarted_ = false;
    WiFi.disconnect(true);
    startSetupAp();
}

void WifiManager::loop() {
    if (pendingReconnect_ && static_cast<int32_t>(millis() - pendingReconnectAtMs_) >= 0) {
        pendingReconnect_ = false;
        startStaConnect();
    }

    if (apActive_) {
        dnsServer_.processNextRequest();
    }

    if (staConnecting_) {
        if (WiFi.status() == WL_CONNECTED) {
            staConnecting_ = false;
            Serial.printf("[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
            if (apActive_) {
                stopSetupAp();
            }
            startNetworkServices();
        } else if (millis() - connectStartMs_ > WIFI_CONNECT_TIMEOUT_MS) {
            Serial.println("[WiFi] STA connection timed out; starting setup AP");
            staConnecting_ = false;
            startSetupAp();
        }
    } else if (!apActive_ && WiFi.status() == WL_CONNECTED) {
        lastDisconnectedMs_ = 0;
        if (!servicesStarted_) {
            startNetworkServices();
        }
    } else if (!apActive_ && cfg_.ssid.length() > 0 && WiFi.status() != WL_CONNECTED) {
        if (lastDisconnectedMs_ == 0) {
            lastDisconnectedMs_ = millis();
            Serial.println("[WiFi] Connection lost; waiting to auto-reconnect...");
        } else if (millis() - lastDisconnectedMs_ > 15000) {
            Serial.printf("[WiFi] Still disconnected; reconnecting to '%s'...\n", cfg_.ssid.c_str());
            lastDisconnectedMs_ = millis();
            WiFi.disconnect();
            WiFi.begin(cfg_.ssid.c_str(), cfg_.password.c_str());
        }
    }

    if (servicesStarted_ && WiFi.status() == WL_CONNECTED) {
        ArduinoOTA.handle();
    }
}

bool WifiManager::isTimeSynced() const {
    time_t now = time(nullptr);
    struct tm tmNow;
    localtime_r(&now, &tmNow);
    return tmNow.tm_year >= 100;
}

String WifiManager::formattedLocalTime() const {
    if (!isTimeSynced()) return "";
    time_t now = time(nullptr);
    struct tm tmNow;
    localtime_r(&now, &tmNow);
    char buf[16];
    strftime(buf, sizeof(buf), "%I:%M:%S %p", &tmNow);
    return String(buf);
}

String WifiManager::ipAddress() const {
    if (isStaConnected()) {
        return WiFi.localIP().toString();
    }
    if (apActive_) {
        return WiFi.softAPIP().toString();
    }
    return "0.0.0.0";
}

int32_t WifiManager::rssi() const {
    if (isStaConnected()) {
        return WiFi.RSSI();
    }
    return 0;
}
