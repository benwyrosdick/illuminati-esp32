#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "config.h"
#include "colors.h"
#include "schools.h"

struct HardwareConfig {
    uint16_t numPixels = DEFAULT_NUM_PIXELS;
    uint8_t dataPin = DEFAULT_LED_PIN;
    String pixelOrder = DEFAULT_PIXEL_ORDER;
    uint16_t topLight = DEFAULT_TOP_LIGHT;
    bool clockwise = DEFAULT_CLOCKWISE;
};

struct Pixel3D {
    int8_t x;    // -100..+100 (left..right)
    uint8_t y;   // 0..255 (bottom..top)
    int8_t z;    // -100..+100 (front..back)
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
    void setRoutine(const RoutineState& newState, bool preserveSequence = true, bool preserveAlert = false);
    void loop();

    void startColorOrderTest(uint32_t durationMs = 6000);
    bool isTestActive() const { return testActive_; }

    // 3D Tree Mapping & Webcam Calibration
    void setMap3D(const Pixel3D* points, uint16_t count);
    void clearMap3D();
    bool hasMap3D() const { return hasMap3D_; }
    uint16_t map3DCount() const { return map3DCount_; }
    const Pixel3D* map3DPoints() const { return map3D_; }

    // Light a single pixel (or index < 0 for all off) for webcam capture; auto-exits after 60s idle
    void setCalibrationPixel(int index, uint8_t brightness = 85);
    void exitCalibration();
    bool isCalibrationActive() const { return calActive_; }

    // Temporary two-phase celebration/alert overlay:
    // Phase 1: rapid flash bursts for `flashMs`, Phase 2: pattern (`chase`/`trails`/`twinkle`) until `totalMs`,
    // then automatically restores the user's previous routine.
    void triggerCelebration(const String& label,
                            const String& patternName,
                            const RGB* colors,
                            uint8_t colorCount,
                            uint32_t flashMs,
                            uint16_t flashIntervalMs,
                            uint32_t totalMs,
                            uint16_t patternDelayMs = 80,
                            uint16_t patternLength = 4,
                            uint16_t patternSurround = 2,
                            uint8_t minBrightness = 75);
    void cancelCelebration();
    bool isCelebrationActive() const { return alertActive_; }
    String activeCelebrationLabel() const { return alertActive_ ? alertLabel_ : ""; }

    // 4-Stage Pre-Game Hype Ramp (progress 0.0 at T-window -> 1.0 at T-0:00)
    void setTeam(const SchoolInfo& sc) { team_ = &sc; }  // sc must be a SCHOOLS[] entry
    // Set the active routine colors to the school's, turning the lights on if off
    void applySchoolColors(const SchoolInfo& sc);
    void setPregameState(bool active, float progress01, const String& label, uint32_t remainingSec);
    void startPregamePreview(uint32_t durationMs = 20000);
    void cancelPregamePreview();
    bool isPregameActive() const { return pregameActive_ || pregamePreviewActive_; }
    bool isPregamePreview() const { return pregamePreviewActive_; }
    uint8_t pregameStage() const;
    String pregameLabel() const;
    uint32_t pregameRemainingSec() const { return pregameRemainingSec_; }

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

    // Alert / celebration overlay state (never mutates user's saved state_)
    bool alertActive_ = false;
    String alertLabel_;
    String alertPattern_;
    RGB alertColors_[MAX_COLORS];
    uint8_t alertColorCount_ = 0;
    RGB alertEnumerated_[MAX_ENUMERATED_COLORS];
    size_t alertEnumeratedCount_ = 1;
    uint32_t alertStartMs_ = 0;
    uint32_t alertFlashEndMs_ = 0;
    uint32_t alertEndMs_ = 0;
    uint16_t alertFlashIntervalMs_ = 120;
    uint16_t alertPatternDelayMs_ = 80;
    uint16_t alertPatternLength_ = 4;
    uint32_t alertLastTickMs_ = 0;
    int32_t alertSequence_ = 0;
    uint8_t alertBrightness_ = 80;
    uint8_t activeBrightness_ = 50;
    bool alertPhase2Started_ = false;

    // Pre-game 4-stage hype countdown state (never mutates user's saved state_)
    const SchoolInfo* team_ = &defaultSchool();
    bool pregameActive_ = false;
    bool pregamePreviewActive_ = false;
    float pregameProgress_ = 0.0f;
    String pregameLabel_;
    uint32_t pregameRemainingSec_ = 0;
    uint32_t pregamePreviewStartMs_ = 0;
    uint32_t pregamePreviewDurationMs_ = 20000;
    uint32_t pregameLastTickMs_ = 0;
    uint32_t pregameLastStepMs_ = 0;
    int32_t pregameStep_ = 0;

    // 3D spatial mapping (normalized cylindrical coords precomputed for fast rendering)
    Pixel3D map3D_[MAX_PIXELS];
    uint16_t map3DCount_ = 0;
    bool hasMap3D_ = false;
    float pxHeight_[MAX_PIXELS];  // 0.0 (bottom) .. 1.0 (top)
    float pxAngle_[MAX_PIXELS];   // 0.0 .. 1.0 around vertical axis
    float pxX_[MAX_PIXELS];       // 0.0 (left) .. 1.0 (right)

    bool calActive_ = false;
    uint32_t calExpireMs_ = 0;

    int rmtPin_ = -1;
    rmt_data_t* rmtBuf_ = nullptr;
    size_t rmtBufCap_ = 0;

    void initRmt(uint8_t pin);
    void showStrip();
    void recompute3DCoords();
    void tickCelebration(uint32_t now);
    void tickPregame(uint32_t now);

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
    void tickVertical();
    void tickHorizontal();
    void tickSpin();
    void tickSpiral();
    void tickTreeRainbow();
};
