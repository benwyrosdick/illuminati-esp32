#pragma once

#include <Arduino.h>

// Default hardware configuration (all changeable at runtime via the Web UI)
#define DEFAULT_LED_PIN         18      // GPIO 18 (matches original Pi D18; safe on ESP32-WROOM-32D)
#define DEFAULT_NUM_PIXELS      50      // From original illuminati.yaml
#define DEFAULT_TOP_LIGHT       4       // From original illuminati.yaml
#define DEFAULT_CLOCKWISE       true    // "cw" from original illuminati.yaml
#define DEFAULT_PIXEL_ORDER     "GRB"   // Options: GRB, RGB, BRG, RBG, GRBW, RGBW

#define MAX_PIXELS              600
#define MAX_COLORS              16
#define MAX_ENUMERATED_COLORS   512

// Fallback Wi-Fi Access Point configuration
#define AP_SSID                 "Illuminati-Setup"
#define AP_PASSWORD             ""      // Open AP for effortless phone captive portal setup
#define DEFAULT_HOSTNAME        "illuminati"
#define DEFAULT_TZ              "CST6CDT,M3.2.0,M11.1.0"
#define WIFI_CONNECT_TIMEOUT_MS 15000

// Physical BOOT button on ESP32 DevKit (hold 5s to reset Wi-Fi into setup AP mode)
#define RESET_BUTTON_PIN        0
#define RESET_HOLD_MS           5000

// Debounce delay before persisting routine changes to NVS flash
#define STATE_SAVE_DELAY_MS     2000
