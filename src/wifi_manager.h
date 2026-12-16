#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include "storage.h"

class WifiManager {
public:
    void begin(const NetworkConfig& cfg);
    void loop();

    void updateConfig(const NetworkConfig& cfg, bool reconnectWifi);
    void forceSetupAp();

    bool isApMode() const { return apActive_; }
    bool isStaConnected() const { return WiFi.status() == WL_CONNECTED; }
    bool isTimeSynced() const;
    String formattedLocalTime() const;

    String ipAddress() const;
    int32_t rssi() const;
    const NetworkConfig& config() const { return cfg_; }

private:
    NetworkConfig cfg_;
    DNSServer dnsServer_;

    bool apActive_ = false;
    bool staConnecting_ = false;
    bool servicesStarted_ = false;
    uint32_t connectStartMs_ = 0;
    uint32_t lastDisconnectedMs_ = 0;

    bool pendingReconnect_ = false;
    uint32_t pendingReconnectAtMs_ = 0;

    void startStaConnect();
    void startSetupAp();
    void stopSetupAp();
    void startNetworkServices();
};
