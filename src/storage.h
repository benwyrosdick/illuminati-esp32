#pragma once

#include <Arduino.h>
#include "led_engine.h"

struct NetworkConfig {
    String ssid = "";
    String password = "";
    String hostname = DEFAULT_HOSTNAME;
    String tz = DEFAULT_TZ;
};

class Storage {
public:
    void loadHardware(HardwareConfig& hw);
    void saveHardware(const HardwareConfig& hw);

    void loadRoutine(RoutineState& state);
    void saveRoutine(const RoutineState& state);

    void loadNetwork(NetworkConfig& net);
    void saveNetwork(const NetworkConfig& net);
    void clearWifiCredentials();
};
