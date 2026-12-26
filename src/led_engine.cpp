#include "led_engine.h"
#include <sys/time.h>
#include <time.h>
#include <math.h>

static float randomFloat(float lo, float hi) {
    return lo + (static_cast<float>(esp_random()) / static_cast<float>(UINT32_MAX)) * (hi - lo);
}

static uint32_t randomRange(uint32_t maxExclusive) {
    if (maxExclusive == 0) return 0;
    return esp_random() % maxExclusive;
}

LedEngine::LedEngine()
    : strip_(DEFAULT_NUM_PIXELS, DEFAULT_LED_PIN, NEO_GRB + NEO_KHZ800) {
    enumerated_[0] = {0, 0, 0};
    enumeratedCount_ = 1;
}

bool LedEngine::isValidRoutine(const String& name) {
    for (size_t i = 0; i < ROUTINE_NAMES_COUNT; ++i) {
        if (name.equalsIgnoreCase(ROUTINE_NAMES[i])) {
            return true;
        }
    }
    return false;
}

String LedEngine::normalizePixelOrder(const String& order) {
    String u = order;
    u.trim();
    u.toUpperCase();
    if (u == "GRB" || u == "RGB" || u == "BRG" || u == "RBG" || u == "GRBW" || u == "RGBW") {
        return u;
    }
    return DEFAULT_PIXEL_ORDER;
}

neoPixelType LedEngine::parsePixelOrder(const String& order, bool& isRgbwOut) {
    String u = normalizePixelOrder(order);
    isRgbwOut = false;
    if (u == "RGB")  return NEO_RGB + NEO_KHZ800;
    if (u == "BRG")  return NEO_BRG + NEO_KHZ800;
    if (u == "RBG")  return NEO_RBG + NEO_KHZ800;
    if (u == "GRBW") { isRgbwOut = true; return NEO_GRBW + NEO_KHZ800; }
    if (u == "RGBW") { isRgbwOut = true; return NEO_RGBW + NEO_KHZ800; }
    return NEO_GRB + NEO_KHZ800;
}

void LedEngine::applyRoutineDefaults(const String& rawName, RoutineState& target) {
    String name = rawName;
    name.toLowerCase();
    if (!isValidRoutine(name)) name = "off";

    target.name = name;
    // Base defaults from original Routine class
    target.delayMs = 100;
    target.length = 1;
    target.spread = 0;
    target.spacing = 0;
    target.surroundSpacing = 0;
    target.reverse = false;

    if (name == "chase") {
        target.delayMs = 200;
        target.length = 1;
        target.surroundSpacing = 4;
    } else if (name == "cycle") {
        target.delayMs = 333;
    } else if (name == "fade") {
        target.delayMs = 100;
        target.length = 50;
    } else if (name == "flicker") {
        target.delayMs = 100;
        target.spread = 15;
    } else if (name == "rainbow") {
        target.delayMs = 60;
    } else if (name == "trails") {
        target.delayMs = 75;
        target.length = 20;
    } else if (name == "twinkle") {
        target.delayMs = 100;
    } else if (name == "vertical" || name == "horizontal" || name == "spin" || name == "tree_rainbow") {
        target.delayMs = 40;
        target.length = 1;
    } else if (name == "spiral") {
        target.delayMs = 40;
        target.length = 2;
    }
}

void LedEngine::begin(const HardwareConfig& hw, const RoutineState& initialState) {
    applyHardware(hw);
    setRoutine(initialState, false);
}

void LedEngine::applyHardware(const HardwareConfig& hw) {
    // Clear existing pixels before changing pin/length/type
    strip_.clear();
    if (rmtPin_ >= 0) {
        showStrip();
    }

    hw_ = hw;
    hw_.numPixels = constrain(hw_.numPixels, 1, MAX_PIXELS);
    hw_.pixelOrder = normalizePixelOrder(hw_.pixelOrder);
    if (hw_.topLight >= hw_.numPixels) {
        hw_.topLight = hw_.topLight % hw_.numPixels;
    }

    neoPixelType type = parsePixelOrder(hw_.pixelOrder, isRgbw_);
    strip_.setPin(hw_.dataPin);
    strip_.updateType(type);
    strip_.updateLength(hw_.numPixels);
    strip_.begin();
    // Keep NeoPixel hardware brightness permanently at 255 and scale in packRawRgbw()
    // so changing brightness never destructively rescales/wraps existing pixels in RAM.
    strip_.setBrightness(255);
    activeBrightness_ = constrain(state_.brightness, 1, 100);
    strip_.clear();
    initRmt(hw_.dataPin);
    showStrip();
    recompute3DCoords();
    forceImmediateTick_ = true;
}

void LedEngine::initRmt(uint8_t pin) {
    if (rmtPin_ >= 0) {
        rmtDeinit(rmtPin_);
        rmtPin_ = -1;
    }
    // 20 MHz = 50 ns/tick (exact 80 MHz APB / 4), using all 8 RMT blocks (512 symbols)
    if (rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_8, 20000000)) {
        rmtSetEOT(pin, 0);
        rmtPin_ = pin;
        Serial.printf("[LED] Native 8-block RMT TX ready on GPIO%u (20MHz, 300ns/750ns)\n", pin);
    } else {
        Serial.printf("[LED] Failed to init 8-block RMT on GPIO%u; falling back to NeoPixel\n", pin);
    }
}

void LedEngine::showStrip() {
    if (rmtPin_ < 0) {
        strip_.show();
        return;
    }

    const uint8_t* pixels = strip_.getPixels();
    const size_t numBytes = static_cast<size_t>(hw_.numPixels) * (isRgbw_ ? 4U : 3U);
    if (!pixels || numBytes == 0) return;

    const size_t neededSymbols = numBytes * 8U + 1U;  // +1 trailing 80us LOW reset latch
    if (neededSymbols > rmtBufCap_) {
        rmt_data_t* next = static_cast<rmt_data_t*>(realloc(rmtBuf_, neededSymbols * sizeof(rmt_data_t)));
        if (!next) {
            strip_.show();
            return;
        }
        rmtBuf_ = next;
        rmtBufCap_ = neededSymbols;
    }

    // Centered WS2811 / WS2812B / SK6812 timings at 50 ns/tick:
    //   Bit 0: 300 ns HIGH (6 ticks)  + 900 ns LOW (18 ticks) = 1200 ns
    //   Bit 1: 750 ns HIGH (15 ticks) + 450 ns LOW (9 ticks)  = 1200 ns
    rmt_data_t sym0;
    sym0.level0 = 1; sym0.duration0 = 6;
    sym0.level1 = 0; sym0.duration1 = 18;

    rmt_data_t sym1;
    sym1.level0 = 1; sym1.duration0 = 15;
    sym1.level1 = 0; sym1.duration1 = 9;

    size_t idx = 0;
    for (size_t b = 0; b < numBytes; ++b) {
        uint8_t byteVal = pixels[b];
        for (int bit = 7; bit >= 0; --bit) {
            rmtBuf_[idx++] = (byteVal & (1U << bit)) ? sym1 : sym0;
        }
    }
    // Hardware-enforced 80 us LOW reset latch (1600 * 50 ns)
    rmtBuf_[idx].level0 = 0;
    rmtBuf_[idx].duration0 = 1600;
    rmtBuf_[idx].level1 = 0;
    rmtBuf_[idx].duration1 = 0;

    rmtWrite(rmtPin_, rmtBuf_, neededSymbols, RMT_WAIT_FOR_EVER);
}

void LedEngine::setRoutine(const RoutineState& newState, bool preserveSequence, bool preserveAlert) {
    testActive_ = false;
    calActive_ = false;
    if (!preserveAlert) {
        alertActive_ = false;
        pregamePreviewActive_ = false;
    }

    String prevName = state_.name;
    uint8_t prevBrightness = state_.brightness;
    state_ = newState;
    state_.name.toLowerCase();
    if (!isValidRoutine(state_.name)) {
        state_.name = "off";
    }
    state_.brightness = constrain(state_.brightness, 1, 100);
    state_.delayMs = constrain(state_.delayMs, 5, 2000);
    state_.length = constrain(state_.length, 1, 100);
    state_.spacing = constrain(state_.spacing, 0, 50);
    state_.surroundSpacing = constrain(state_.surroundSpacing, 0, 50);
    state_.spread = constrain(state_.spread, 0, 180);
    if (state_.colorCount > MAX_COLORS) {
        state_.colorCount = MAX_COLORS;
    }

    if (!alertActive_) {
        activeBrightness_ = state_.brightness;
    }
    rebuildEnumeratedColors();
    updateSequenceMax();

    if (!preserveSequence) {
        sequence_ = 0;
    } else if (sequenceMax_ > 0) {
        sequence_ = ((sequence_ % sequenceMax_) + sequenceMax_) % sequenceMax_;
    } else {
        sequence_ = 0;
    }

    // Seed strip when switching into twinkle/flicker or changing their brightness
    if (!alertActive_ && (state_.name == "twinkle" || state_.name == "flicker") &&
        (prevName != state_.name || prevBrightness != state_.brightness)) {
        for (uint16_t i = 0; i < hw_.numPixels; ++i) {
            setPixel(i, enumerated_[i % enumeratedCount_]);
        }
        showStrip();
    }

    forceImmediateTick_ = true;
}

void LedEngine::startColorOrderTest(uint32_t durationMs) {
    alertActive_ = false;
    pregamePreviewActive_ = false;
    testActive_ = true;
    testEndMs_ = millis() + durationMs;

    activeBrightness_ = max<uint8_t>(state_.brightness, 25);
    strip_.clear();
    // Light first 12 pixels in groups of 4: [0]=Red, [1]=Green, [2]=Blue, [3]=White
    uint16_t count = min<uint16_t>(hw_.numPixels, 12);
    for (uint16_t i = 0; i < count; ++i) {
        switch (i % 4) {
            case 0: strip_.setPixelColor(i, packRawRgbw(255, 0, 0, 0)); break;
            case 1: strip_.setPixelColor(i, packRawRgbw(0, 255, 0, 0)); break;
            case 2: strip_.setPixelColor(i, packRawRgbw(0, 0, 255, 0)); break;
            case 3:
                if (isRgbw_) {
                    strip_.setPixelColor(i, packRawRgbw(0, 0, 0, 255));
                } else {
                    strip_.setPixelColor(i, packRawRgbw(255, 255, 255, 0));
                }
                break;
        }
    }
    showStrip();
}

void LedEngine::recompute3DCoords() {
    uint16_t n = max<uint16_t>(1, hw_.numPixels);
    for (uint16_t i = 0; i < n; ++i) {
        if (hasMap3D_ && i < map3DCount_) {
            pxHeight_[i] = static_cast<float>(map3D_[i].y) / 255.0f;
            pxX_[i] = constrain((static_cast<float>(map3D_[i].x) + 100.0f) / 200.0f, 0.0f, 1.0f);
            float ang = atan2f(static_cast<float>(map3D_[i].z), static_cast<float>(map3D_[i].x));
            // Normalize atan2 (-PI..PI) -> [0..1)
            float norm = ang / (2.0f * PI);
            if (norm < 0.0f) norm += 1.0f;
            pxAngle_[i] = norm;
        } else {
            // Synthetic cone helix fallback before webcam mapping is captured
            float frac = (n > 1) ? (static_cast<float>(i) / static_cast<float>(n - 1)) : 0.0f;
            pxHeight_[i] = frac;
            pxAngle_[i] = fmodf(frac * 4.0f, 1.0f);
            pxX_[i] = 0.5f + 0.5f * cosf(pxAngle_[i] * 2.0f * PI);
        }
    }
}

void LedEngine::setMap3D(const Pixel3D* points, uint16_t count) {
    map3DCount_ = min<uint16_t>(count, MAX_PIXELS);
    if (map3DCount_ > 0 && points != nullptr) {
        memcpy(map3D_, points, map3DCount_ * sizeof(Pixel3D));
        hasMap3D_ = true;
    } else {
        hasMap3D_ = false;
    }
    recompute3DCoords();
    forceImmediateTick_ = true;
}

void LedEngine::clearMap3D() {
    hasMap3D_ = false;
    map3DCount_ = 0;
    recompute3DCoords();
    forceImmediateTick_ = true;
}

void LedEngine::setCalibrationPixel(int index, uint8_t brightness) {
    testActive_ = false;
    alertActive_ = false;
    pregamePreviewActive_ = false;
    calActive_ = true;
    calExpireMs_ = millis() + 60000;  // 60s safety timeout

    activeBrightness_ = constrain(brightness, 10, 100);
    strip_.clear();
    if (index >= 0 && index < static_cast<int>(hw_.numPixels)) {
        setPixel(static_cast<uint16_t>(index), {255, 255, 255});
    }
    showStrip();
}

void LedEngine::exitCalibration() {
    if (!calActive_) return;
    calActive_ = false;
    activeBrightness_ = state_.brightness;
    forceImmediateTick_ = true;
}

void LedEngine::triggerCelebration(const String& label,
                                   const String& patternName,
                                   const RGB* colors,
                                   uint8_t colorCount,
                                   uint32_t flashMs,
                                   uint16_t flashIntervalMs,
                                   uint32_t totalMs,
                                   uint16_t patternDelayMs,
                                   uint16_t patternLength,
                                   uint16_t patternSurround,
                                   uint8_t minBrightness) {
    testActive_ = false;
    alertActive_ = true;
    alertLabel_ = label;
    alertPattern_ = patternName;
    alertPattern_.toLowerCase();

    alertColorCount_ = min<uint8_t>(colorCount, MAX_COLORS);
    if (alertColorCount_ == 0) {
        alertColors_[0] = {229, 96, 0};   // Auburn Orange
        alertColors_[1] = {11, 35, 128};  // Auburn Navy
        alertColorCount_ = 2;
    } else {
        for (uint8_t i = 0; i < alertColorCount_; ++i) {
            alertColors_[i] = colors[i];
        }
    }

    // Build enumerated pattern for chase/twinkle
    alertEnumeratedCount_ = 0;
    uint16_t len = max<uint16_t>(1, patternLength);
    for (uint8_t c = 0; c < alertColorCount_; ++c) {
        for (uint16_t l = 0; l < len && alertEnumeratedCount_ < MAX_ENUMERATED_COLORS; ++l) {
            alertEnumerated_[alertEnumeratedCount_++] = alertColors_[c];
        }
    }
    for (uint16_t s = 0; s < patternSurround && alertEnumeratedCount_ < MAX_ENUMERATED_COLORS; ++s) {
        alertEnumerated_[alertEnumeratedCount_++] = {0, 0, 0};
    }
    if (alertEnumeratedCount_ == 0) {
        alertEnumerated_[0] = {229, 96, 0};
        alertEnumeratedCount_ = 1;
    }

    // Brief 35ms settle so HTTP/Wi-Fi TX finishes before the first RMT LED frame
    uint32_t startAt = millis() + 35;
    alertStartMs_ = startAt;
    alertFlashEndMs_ = startAt + flashMs;
    alertEndMs_ = startAt + max<uint32_t>(totalMs, flashMs + 1000);
    alertFlashIntervalMs_ = max<uint16_t>(40, flashIntervalMs);
    alertPatternDelayMs_ = max<uint16_t>(15, patternDelayMs);
    alertPatternLength_ = max<uint16_t>(2, patternLength);
    alertLastTickMs_ = 0;
    alertSequence_ = 0;
    alertPhase2Started_ = false;
    alertBrightness_ = max<uint8_t>(state_.brightness, constrain(minBrightness, 1, 100));
    activeBrightness_ = alertBrightness_;
    strip_.clear();
    Serial.printf("[Alert] Triggered '%s' (%s, %lums)\n",
                  alertLabel_.c_str(), alertPattern_.c_str(),
                  static_cast<unsigned long>(totalMs));
}

void LedEngine::cancelCelebration() {
    bool changed = alertActive_ || pregamePreviewActive_;
    alertActive_ = false;
    pregamePreviewActive_ = false;
    if (!changed) return;
    activeBrightness_ = state_.brightness;
    forceImmediateTick_ = true;
}

void LedEngine::setTeamTheme(RGB primary, RGB secondary, const String& rallyCry) {
    teamPrimary_ = primary;
    teamSecondary_ = secondary;
    teamRallyCry_ = rallyCry.length() > 0 ? rallyCry : String("GO TEAM!");
}

void LedEngine::setPregameState(bool active, float progress01, const String& label, uint32_t remainingSec) {
    bool wasActive = pregameActive_;
    pregameActive_ = active;
    if (active) {
        pregameProgress_ = constrain(progress01, 0.0f, 1.0f);
        pregameLabel_ = label;
        pregameRemainingSec_ = remainingSec;
    } else if (wasActive && !pregamePreviewActive_ && !alertActive_) {
        activeBrightness_ = state_.brightness;
        forceImmediateTick_ = true;
    }
}

void LedEngine::startPregamePreview(uint32_t durationMs) {
    testActive_ = false;
    alertActive_ = false;
    pregamePreviewActive_ = true;
    pregamePreviewStartMs_ = millis();
    pregamePreviewDurationMs_ = max<uint32_t>(8000, durationMs);
    pregameProgress_ = 0.0f;
    pregameRemainingSec_ = 1800;
    pregameLabel_ = "Pre-Game Preview";
    pregameLastTickMs_ = 0;
    pregameLastStepMs_ = 0;
    pregameStep_ = 0;
    Serial.printf("[PreGame] Starting %lums fast-forward 4-stage preview\n",
                  static_cast<unsigned long>(pregamePreviewDurationMs_));
}

void LedEngine::cancelPregamePreview() {
    if (!pregamePreviewActive_) return;
    pregamePreviewActive_ = false;
    if (!pregameActive_ && !alertActive_) {
        activeBrightness_ = state_.brightness;
        forceImmediateTick_ = true;
    }
}

uint8_t LedEngine::pregameStage() const {
    if (!isPregameActive()) return 0;
    if (pregameProgress_ < 0.50f) return 1;
    if (pregameProgress_ < 0.8333f) return 2;
    if (pregameProgress_ < 0.9667f) return 3;
    return 4;
}

String LedEngine::pregameLabel() const {
    if (!isPregameActive()) return "";
    return pregameLabel_;
}

static RGB lerpRgb(RGB a, RGB b, float t) {
    t = constrain(t, 0.0f, 1.0f);
    return {
        static_cast<uint8_t>(roundf(a.r + (b.r - a.r) * t)),
        static_cast<uint8_t>(roundf(a.g + (b.g - a.g) * t)),
        static_cast<uint8_t>(roundf(a.b + (b.b - a.b) * t))
    };
}

void LedEngine::tickPregame(uint32_t now) {
    const RGB TEAM_PRIM  = teamPrimary_;
    const RGB TEAM_SEC   = teamSecondary_;
    const RGB PURE_WHITE = {255, 255, 255};
    const bool secIsWhite = (TEAM_SEC.r > 200 && TEAM_SEC.g > 200 && TEAM_SEC.b > 200);
    // For primary+white schools, use a deep dim primary for unfilled/trough contrast
    const RGB TEAM_DIM_BG = secIsWhite
        ? RGB{static_cast<uint8_t>(TEAM_PRIM.r / 5), static_cast<uint8_t>(TEAM_PRIM.g / 5), static_cast<uint8_t>(TEAM_PRIM.b / 5)}
        : RGB{static_cast<uint8_t>(TEAM_SEC.r / 3), static_cast<uint8_t>(TEAM_SEC.g / 3), static_cast<uint8_t>(TEAM_SEC.b / 3)};
    const RGB TEAM_BREATH_LOW = secIsWhite ? TEAM_DIM_BG : TEAM_SEC;

    if (pregamePreviewActive_) {
        float u = static_cast<float>(now - pregamePreviewStartMs_) / static_cast<float>(pregamePreviewDurationMs_);
        if (u >= 1.0f) {
            pregamePreviewActive_ = false;
            const RGB tipColors3[] = {TEAM_PRIM, PURE_WHITE, TEAM_SEC};
            const RGB tipColors2[] = {TEAM_PRIM, PURE_WHITE};
            String cry = teamRallyCry_;
            cry.toUpperCase();
            triggerCelebration("TIPOFF! " + cry, "trails",
                               secIsWhite ? tipColors2 : tipColors3,
                               secIsWhite ? 2 : 3,
                               2400, 85, 12000, 45, 14, 0, 85);
            return;
        }
        // Balanced preview pacing: 25% Stage 1, 30% Stage 2, 25% Stage 3, 20% Stage 4
        if (u < 0.25f) {
            pregameProgress_ = (u / 0.25f) * 0.50f;
        } else if (u < 0.55f) {
            pregameProgress_ = 0.50f + ((u - 0.25f) / 0.30f) * 0.3333f;
        } else if (u < 0.80f) {
            pregameProgress_ = 0.8333f + ((u - 0.55f) / 0.25f) * 0.1334f;
        } else {
            pregameProgress_ = 0.9667f + ((u - 0.80f) / 0.20f) * 0.0333f;
        }
        pregameRemainingSec_ = static_cast<uint32_t>(roundf((1.0f - pregameProgress_) * 1800.0f));
    }

    // Smooth ~30 FPS refresh for breathing/glow effects
    if (pregameLastTickMs_ != 0 && (now - pregameLastTickMs_) < 33) {
        return;
    }
    pregameLastTickMs_ = now;

    activeBrightness_ = max<uint8_t>(state_.brightness, 55);

    float p = constrain(pregameProgress_, 0.0f, 1.0f);

    if (p < 0.50f) {
        // STAGE 1 (T-30 -> T-15 min): Calm team breathing pulse
        float stageP = p / 0.50f;
        float periodMs = 4600.0f - stageP * 1400.0f;  // 4.6s -> 3.2s gentle breath
        float phase = fmodf(static_cast<float>(now), periodMs) / periodMs;
        float wave = 0.5f - 0.5f * cosf(phase * 2.0f * PI);  // 0..1 smooth cosine
        float peakMix = 0.45f + 0.55f * stageP;
        RGB c = lerpRgb(TEAM_BREATH_LOW, TEAM_PRIM, wave * peakMix);
        float intensity = 0.45f + 0.55f * wave;
        c.r = static_cast<uint8_t>(roundf(c.r * intensity));
        c.g = static_cast<uint8_t>(roundf(c.g * intensity));
        c.b = static_cast<uint8_t>(roundf(c.b * intensity));
        fillAll(c);
        showStrip();
        return;
    }

    if (p < 0.8333f) {
        // STAGE 2 (T-15 -> T-5 min): Visual fill-up progress bar across all pixels
        float stageP = (p - 0.50f) / 0.3333f;
        float exactLit = stageP * static_cast<float>(hw_.numPixels);
        uint16_t fullLit = static_cast<uint16_t>(floorf(exactLit));
        float tipPulse = 0.5f + 0.5f * sinf(static_cast<float>(now) * 0.008f);

        for (uint16_t i = 0; i < hw_.numPixels; ++i) {
            uint16_t px = mapClockIndex(static_cast<int32_t>(i));
            if (i < fullLit) {
                setPixel(px, TEAM_PRIM);
            } else if (i == fullLit) {
                setPixel(px, lerpRgb(TEAM_PRIM, PURE_WHITE, tipPulse));
            } else {
                setPixel(px, TEAM_DIM_BG);
            }
        }
        showStrip();
        return;
    }

    if (p < 0.9667f) {
        // STAGE 3 (T-5 -> T-1 min): Accelerating team colors chase (220ms -> 55ms)
        float stageP = (p - 0.8333f) / 0.1334f;
        uint32_t stepDelay = static_cast<uint32_t>(roundf(220.0f - stageP * 165.0f));
        if (pregameLastStepMs_ == 0 || (now - pregameLastStepMs_) >= stepDelay) {
            pregameLastStepMs_ = now;
            pregameStep_++;
        }
        const RGB pattern[] = {
            TEAM_PRIM, TEAM_PRIM, TEAM_PRIM,
            TEAM_SEC,  TEAM_SEC,  TEAM_SEC,
            {0, 0, 0}
        };
        const size_t patLen = sizeof(pattern) / sizeof(pattern[0]);
        for (uint16_t i = 0; i < hw_.numPixels; ++i) {
            setPixel(i, pattern[(i + pregameStep_) % patLen]);
        }
        showStrip();
        return;
    }

    // STAGE 4 (Final 60s -> Tipoff): Blazing team color trails (60ms -> 28ms)
    float stageP = (p - 0.9667f) / 0.0333f;
    uint32_t stepDelay = static_cast<uint32_t>(roundf(60.0f - stageP * 32.0f));
    if (pregameLastStepMs_ == 0 || (now - pregameLastStepMs_) >= stepDelay) {
        pregameLastStepMs_ = now;
        pregameStep_++;
    }
    const RGB trailCols3[] = {TEAM_PRIM, PURE_WHITE, TEAM_SEC};
    const RGB trailCols2[] = {TEAM_PRIM, TEAM_SEC};
    const RGB* trailCols = secIsWhite ? trailCols2 : trailCols3;
    const size_t trailCount = secIsWhite ? 2 : 3;
    const int32_t trailLen = 12;
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        int32_t stepPos = static_cast<int32_t>(i) + pregameStep_;
        size_t cIdx = (stepPos / trailLen) % trailCount;
        float frac = 1.0f - static_cast<float>(stepPos % trailLen) / static_cast<float>(trailLen - 1);
        float h, s, v;
        rgbToHsv(trailCols[cIdx], h, s, v);
        setPixel(i, hsvToRgb(h, s, v * frac));
    }
    showStrip();
}

void LedEngine::tickCelebration(uint32_t now) {
    if (static_cast<int32_t>(now - alertStartMs_) < 0) {
        return;
    }
    if (static_cast<int32_t>(now - alertEndMs_) >= 0) {
        cancelCelebration();
        return;
    }

    activeBrightness_ = alertBrightness_;

    if (static_cast<int32_t>(now - alertFlashEndMs_) < 0) {
        // Phase 1: alternating stadium strobe
        if (alertLastTickMs_ != 0 && (now - alertLastTickMs_) < alertFlashIntervalMs_) {
            return;
        }
        alertLastTickMs_ = now;
        strip_.clear();
        uint8_t idx = (alertSequence_ / 2) % alertColorCount_;
        uint8_t parity = alertSequence_ % 2;
        for (uint16_t i = parity; i < hw_.numPixels; i += 2) {
            setPixel(i, alertColors_[idx]);
        }
        alertSequence_++;
        showStrip();
        return;
    }

    // Phase 2: Auburn celebration pattern
    if (!alertPhase2Started_) {
        alertPhase2Started_ = true;
        alertSequence_ = 0;
        alertLastTickMs_ = 0;
        if (alertPattern_ == "twinkle") {
            for (uint16_t i = 0; i < hw_.numPixels; ++i) {
                setPixel(i, alertEnumerated_[i % alertEnumeratedCount_]);
            }
            showStrip();
            return;
        }
    }

    if (alertLastTickMs_ != 0 && (now - alertLastTickMs_) < alertPatternDelayMs_) {
        return;
    }
    alertLastTickMs_ = now;

    if (alertPattern_ == "trails") {
        int32_t len = max<int32_t>(alertPatternLength_, 2);
        for (uint16_t i = 0; i < hw_.numPixels; ++i) {
            int32_t stepPos = static_cast<int32_t>(i) + alertSequence_;
            size_t colorIdx = (stepPos / len) % alertColorCount_;
            float frac = 1.0f - static_cast<float>(stepPos % len) / static_cast<float>(len - 1);
            float h, s, v;
            rgbToHsv(alertColors_[colorIdx], h, s, v);
            setPixel(i, hsvToRgb(h, s, v * frac));
        }
    } else if (alertPattern_ == "twinkle") {
        uint16_t updates = max<uint16_t>(2, hw_.numPixels / 5);
        for (uint16_t k = 0; k < updates; ++k) {
            uint16_t pos = static_cast<uint16_t>(randomRange(hw_.numPixels));
            RGB base = alertEnumerated_[pos % alertEnumeratedCount_];
            float h, s, v;
            rgbToHsv(base, h, s, v);
            setPixel(pos, hsvToRgb(h, s, v * randomFloat(0.25f, 1.0f)));
        }
    } else {
        // Default: high-energy chase
        for (uint16_t i = 0; i < hw_.numPixels; ++i) {
            size_t idx = (static_cast<size_t>(i) + static_cast<size_t>(alertSequence_)) % alertEnumeratedCount_;
            setPixel(i, alertEnumerated_[idx]);
        }
    }
    alertSequence_++;
    showStrip();
}

void LedEngine::rebuildEnumeratedColors() {
    enumeratedCount_ = 0;
    const RGB black = {0, 0, 0};

    for (uint8_t c = 0; c < state_.colorCount; ++c) {
        for (uint16_t l = 0; l < state_.length && enumeratedCount_ < MAX_ENUMERATED_COLORS; ++l) {
            enumerated_[enumeratedCount_++] = state_.colors[c];
        }
        for (uint16_t s = 0; s < state_.spacing && enumeratedCount_ < MAX_ENUMERATED_COLORS; ++s) {
            enumerated_[enumeratedCount_++] = black;
        }
    }
    for (uint16_t s = 0; s < state_.surroundSpacing && enumeratedCount_ < MAX_ENUMERATED_COLORS; ++s) {
        enumerated_[enumeratedCount_++] = black;
    }

    if (enumeratedCount_ == 0) {
        enumerated_[0] = black;
        enumeratedCount_ = 1;
    }
}

void LedEngine::updateSequenceMax() {
    if (state_.name == "chase") {
        sequenceMax_ = static_cast<int32_t>(enumeratedCount_);
    } else if (state_.name == "cycle") {
        sequenceMax_ = 360;
    } else if (state_.name == "rainbow") {
        sequenceMax_ = 150;
    } else if (state_.name == "vertical" || state_.name == "horizontal" || state_.name == "spin" ||
               state_.name == "spiral" || state_.name == "tree_rainbow") {
        sequenceMax_ = 120;
    } else if (state_.name == "fade" || state_.name == "trails") {
        sequenceMax_ = static_cast<int32_t>(state_.colorCount) * static_cast<int32_t>(state_.length);
    } else {
        sequenceMax_ = 50;
    }
}

void LedEngine::incrementSequence() {
    if (sequenceMax_ <= 0) return;
    if (state_.reverse) {
        sequence_--;
    } else {
        sequence_++;
    }
    sequence_ = ((sequence_ % sequenceMax_) + sequenceMax_) % sequenceMax_;
}

uint32_t LedEngine::packColor(RGB c) const {
    if (isRgbw_) {
        uint8_t w = min(c.r, min(c.g, c.b));
        return packRawRgbw(c.r - w, c.g - w, c.b - w, w);
    }
    return packRawRgbw(c.r, c.g, c.b, 0);
}

uint32_t LedEngine::packRawRgbw(uint8_t r, uint8_t g, uint8_t b, uint8_t w) const {
    uint16_t br = constrain(activeBrightness_, 0, 100);
    uint8_t sr = static_cast<uint8_t>((static_cast<uint16_t>(r) * br) / 100U);
    uint8_t sg = static_cast<uint8_t>((static_cast<uint16_t>(g) * br) / 100U);
    uint8_t sb = static_cast<uint8_t>((static_cast<uint16_t>(b) * br) / 100U);
    if (isRgbw_) {
        uint8_t sw = static_cast<uint8_t>((static_cast<uint16_t>(w) * br) / 100U);
        return strip_.Color(sr, sg, sb, sw);
    }
    return strip_.Color(sr, sg, sb);
}

void LedEngine::setPixel(uint16_t idx, RGB c) {
    if (idx < hw_.numPixels) {
        strip_.setPixelColor(idx, packColor(c));
    }
}

void LedEngine::fillAll(RGB c) {
    uint32_t packed = packColor(c);
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        strip_.setPixelColor(i, packed);
    }
}

uint16_t LedEngine::mapClockIndex(int32_t offsetFromTop) const {
    int32_t n = static_cast<int32_t>(hw_.numPixels);
    int32_t signedOffset = hw_.clockwise ? offsetFromTop : -offsetFromTop;
    int32_t raw = static_cast<int32_t>(hw_.topLight) + signedOffset;
    raw = ((raw % n) + n) % n;
    return static_cast<uint16_t>(raw);
}

void LedEngine::loop() {
    uint32_t now = millis();

    if (calActive_) {
        if (static_cast<int32_t>(now - calExpireMs_) >= 0) {
            exitCalibration();
        } else {
            return;
        }
    }

    if (testActive_) {
        if (static_cast<int32_t>(now - testEndMs_) >= 0) {
            testActive_ = false;
            activeBrightness_ = state_.brightness;
            forceImmediateTick_ = true;
        } else {
            return;
        }
    }

    if (alertActive_) {
        tickCelebration(now);
        return;
    }

    if (pregamePreviewActive_ || pregameActive_) {
        tickPregame(now);
        return;
    }

    if (!forceImmediateTick_ && (now - lastTickMs_) < state_.delayMs) {
        return;
    }
    forceImmediateTick_ = false;
    lastTickMs_ = now;
    activeBrightness_ = state_.brightness;

    if (state_.name == "off") {
        tickOff();
    } else if (state_.name == "solid") {
        tickSolid();
    } else if (state_.name == "chase") {
        tickChase();
    } else if (state_.name == "cycle") {
        tickCycle();
    } else if (state_.name == "fade") {
        tickFade();
    } else if (state_.name == "flicker") {
        tickFlicker();
    } else if (state_.name == "rainbow") {
        tickRainbow();
    } else if (state_.name == "trails") {
        tickTrails();
    } else if (state_.name == "twinkle") {
        tickTwinkle();
    } else if (state_.name == "vertical") {
        tickVertical();
    } else if (state_.name == "horizontal") {
        tickHorizontal();
    } else if (state_.name == "spin") {
        tickSpin();
    } else if (state_.name == "spiral") {
        tickSpiral();
    } else if (state_.name == "tree_rainbow") {
        tickTreeRainbow();
    }
}

void LedEngine::tickOff() {
    strip_.clear();
    showStrip();
}

void LedEngine::tickSolid() {
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        setPixel(i, enumerated_[i % enumeratedCount_]);
    }
    showStrip();
}

void LedEngine::tickChase() {
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        size_t idx = (static_cast<size_t>(i) + static_cast<size_t>(sequence_)) % enumeratedCount_;
        setPixel(i, enumerated_[idx]);
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickCycle() {
    float shift = 1.0f / static_cast<float>(sequenceMax_);
    float hue = fmodf(static_cast<float>(sequence_) * shift, 1.0f);
    fillAll(hlsToRgb(hue, 0.5f, 1.0f));
    incrementSequence();
    showStrip();
}

void LedEngine::tickFade() {
    if (state_.colorCount == 0) {
        strip_.clear();
        showStrip();
        return;
    }
    if (state_.colorCount == 1) {
        fillAll(state_.colors[0]);
        showStrip();
        return;
    }

    incrementSequence();

    int32_t len = max<int32_t>(state_.length, 2);
    int32_t fadeLen = max<int32_t>(static_cast<int32_t>(len * 0.5f), 1);
    int32_t solidLen = len - fadeLen;

    size_t colorIdx = (sequence_ / len) % state_.colorCount;
    RGB colorA = state_.colors[colorIdx];
    RGB colorB = state_.colors[(colorIdx + 1) % state_.colorCount];

    int32_t pos = sequence_ % len;
    if (pos <= solidLen) {
        fillAll(colorA);
    } else {
        float t = static_cast<float>(pos - solidLen) / static_cast<float>(fadeLen);
        RGB blended = {
            static_cast<uint8_t>(roundf(colorA.r + (colorB.r - colorA.r) * t)),
            static_cast<uint8_t>(roundf(colorA.g + (colorB.g - colorA.g) * t)),
            static_cast<uint8_t>(roundf(colorA.b + (colorB.b - colorA.b) * t))
        };
        fillAll(blended);
    }
    showStrip();
}

void LedEngine::tickFlicker() {
    uint16_t updates = max<uint16_t>(1, hw_.numPixels / 10);
    float spreadFrac = static_cast<float>(state_.spread) / 360.0f;

    for (uint16_t k = 0; k < updates; ++k) {
        RGB base = enumerated_[randomRange(enumeratedCount_)];
        float h, s, v;
        rgbToHsv(base, h, s, v);
        float newH = fmodf(randomFloat(h - spreadFrac, h + spreadFrac), 1.0f);
        if (newH < 0.0f) newH += 1.0f;
        float newV = v * randomFloat(0.2f, 1.0f);
        uint16_t pos = static_cast<uint16_t>(randomRange(hw_.numPixels));
        setPixel(pos, hsvToRgb(newH, s, newV));
    }
    showStrip();
}

void LedEngine::tickRainbow() {
    float shift = 1.0f / static_cast<float>(sequenceMax_);
    float step = 1.0f / static_cast<float>(hw_.numPixels);

    for (uint16_t x = 0; x < hw_.numPixels; ++x) {
        float hue = fmodf(static_cast<float>(sequence_) * shift + step * static_cast<float>(x), 1.0f);
        setPixel(x, hlsToRgb(hue, 0.5f, 1.0f));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickTrails() {
    if (state_.colorCount == 0) {
        strip_.clear();
        showStrip();
        return;
    }

    int32_t len = max<int32_t>(state_.length, 2);
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        int32_t stepPos = static_cast<int32_t>(i) + sequence_;
        size_t colorIdx = (stepPos / len) % state_.colorCount;
        float frac = 1.0f - static_cast<float>(stepPos % len) / static_cast<float>(len - 1);
        float h, s, v;
        rgbToHsv(state_.colors[colorIdx], h, s, v);
        setPixel(i, hsvToRgb(h, s, v * frac));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickTwinkle() {
    uint16_t updates = max<uint16_t>(1, hw_.numPixels / 10);
    for (uint16_t k = 0; k < updates; ++k) {
        uint16_t pos = static_cast<uint16_t>(randomRange(hw_.numPixels));
        RGB base = enumerated_[pos % enumeratedCount_];
        float h, s, v;
        rgbToHsv(base, h, s, v);
        setPixel(pos, hsvToRgb(h, s, v * randomFloat(0.2f, 1.0f)));
    }
    showStrip();
}

static RGB sampleSmoothPalette(const RGB* colors, uint8_t count, float phase01) {
    phase01 = fmodf(phase01, 1.0f);
    if (phase01 < 0.0f) phase01 += 1.0f;

    if (count == 0) {
        return hlsToRgb(phase01, 0.5f, 1.0f);
    }
    if (count == 1) {
        // Single color: smooth glowing wave traveling across the tree
        float wave = 0.12f + 0.88f * (0.5f - 0.5f * cosf(phase01 * 2.0f * PI));
        return {
            static_cast<uint8_t>(roundf(colors[0].r * wave)),
            static_cast<uint8_t>(roundf(colors[0].g * wave)),
            static_cast<uint8_t>(roundf(colors[0].b * wave))
        };
    }

    float scaled = phase01 * static_cast<float>(count);
    uint8_t idxA = static_cast<uint8_t>(floorf(scaled)) % count;
    uint8_t idxB = (idxA + 1) % count;
    float frac = scaled - floorf(scaled);
    return lerpRgb(colors[idxA], colors[idxB], frac);
}

void LedEngine::tickVertical() {
    float shift = static_cast<float>(sequence_) / static_cast<float>(sequenceMax_);
    float bands = static_cast<float>(constrain(state_.length, 1, 8));
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        // Subtracting shift sweeps bottom -> top; reverse=true sweeps top -> bottom
        float phase = pxHeight_[i] * bands - shift;
        setPixel(i, sampleSmoothPalette(state_.colors, state_.colorCount, phase));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickHorizontal() {
    float shift = static_cast<float>(sequence_) / static_cast<float>(sequenceMax_);
    float bands = static_cast<float>(constrain(state_.length, 1, 8));
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        // Subtracting shift sweeps left -> right; reverse=true sweeps right -> left
        float phase = pxX_[i] * bands - shift;
        setPixel(i, sampleSmoothPalette(state_.colors, state_.colorCount, phase));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickSpin() {
    float shift = static_cast<float>(sequence_) / static_cast<float>(sequenceMax_);
    float slices = static_cast<float>(constrain(state_.length, 1, 8));
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        float phase = pxAngle_[i] * slices - shift;
        setPixel(i, sampleSmoothPalette(state_.colors, state_.colorCount, phase));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickSpiral() {
    float shift = static_cast<float>(sequence_) / static_cast<float>(sequenceMax_);
    float turns = static_cast<float>(constrain(state_.length, 1, 8));
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        float phase = pxAngle_[i] + pxHeight_[i] * turns - shift;
        setPixel(i, sampleSmoothPalette(state_.colors, state_.colorCount, phase));
    }
    incrementSequence();
    showStrip();
}

void LedEngine::tickTreeRainbow() {
    float shift = static_cast<float>(sequence_) / static_cast<float>(sequenceMax_);
    float twist = static_cast<float>(constrain(state_.length, 1, 6));
    for (uint16_t i = 0; i < hw_.numPixels; ++i) {
        float hue = fmodf(pxHeight_[i] * 0.75f * twist + pxAngle_[i] * 0.5f - shift, 1.0f);
        if (hue < 0.0f) hue += 1.0f;
        setPixel(i, hlsToRgb(hue, 0.5f, 1.0f));
    }
    incrementSequence();
    showStrip();
}
