#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"
#include "colors.h"

struct HardwareConfig {
    uint16_t numPixels = DEFAULT_NUM_PIXELS;
    uint8_t dataPin = DEFAULT_LED_PIN;
    String pixelOrder = DEFAULT_PIXEL_ORDER;
    uint16_t topLight = DEFAULT_TOP_LIGHT;
    bool clockwise = DEFAULT_CLOCKWISE;
};

struct RoutineState {
    String name = "off";
    RGB colors[MAX_COLORS];
    uint8_t colorCount = 0;
    uint8_t brightness = 50;       // 1..100
    uint16_t delayMs = 100;        // 5..2000
    uint16_t length = 1;           // 1..100
    uint16_t spacing = 0;          // 0..50
    uint16_t surroundSpacing = 0;  // 0..50
    uint16_t spread = 0;           // 0..180 degrees
    bool reverse = false;
};

class LedEngine {
public:
    LedEngine();

    void begin(const HardwareConfig& hw, const RoutineState& initialState);
    void applyHardware(const HardwareConfig& hw);
    void setRoutine(const RoutineState& newState, bool preserveSequence = true);
    void loop();

    void startColorOrderTest(uint32_t durationMs = 6000);
    bool isTestActive() const { return testActive_; }

    const HardwareConfig& hardware() const { return hw_; }
    const RoutineState& state() const { return state_; }
    bool isRgbw() const { return isRgbw_; }

    static bool isValidRoutine(const String& name);
    static void applyRoutineDefaults(const String& name, RoutineState& target);
    static neoPixelType parsePixelOrder(const String& order, bool& isRgbwOut);
    static String normalizePixelOrder(const String& order);

private:
    Adafruit_NeoPixel strip_;
    HardwareConfig hw_;
    RoutineState state_;
    bool isRgbw_ = false;

    RGB enumerated_[MAX_ENUMERATED_COLORS];
    size_t enumeratedCount_ = 1;

    int32_t sequence_ = 0;
    int32_t sequenceMax_ = 50;
    uint32_t lastTickMs_ = 0;
    bool forceImmediateTick_ = true;

    bool testActive_ = false;
    uint32_t testEndMs_ = 0;

    void rebuildEnumeratedColors();
    void updateSequenceMax();
    void incrementSequence();
    uint32_t packColor(RGB c) const;
    uint32_t packRawRgbw(uint8_t r, uint8_t g, uint8_t b, uint8_t w) const;
    void setPixel(uint16_t idx, RGB c);
    void fillAll(RGB c);
    uint16_t mapClockIndex(int32_t offsetFromTop) const;

    void tickOff();
    void tickSolid();
    void tickChase();
    void tickCycle();
    void tickFade();
    void tickFlicker();
    void tickRainbow();
    void tickTrails();
    void tickTwinkle();
    void tickClock();
};
