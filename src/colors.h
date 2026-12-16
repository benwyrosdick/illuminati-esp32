#pragma once

#include <Arduino.h>

struct RGB {
    uint8_t r;
    uint8_t g;
    uint8_t b;

    bool operator==(const RGB& other) const {
        return r == other.r && g == other.g && b == other.b;
    }
    bool operator!=(const RGB& other) const {
        return !(*this == other);
    }
};

struct NamedColor {
    const char* name;
    RGB rgb;
};

struct NamedTheme {
    const char* name;
    const RGB* colors;
    size_t count;
};

extern const NamedColor NAMED_COLORS[];
extern const size_t NAMED_COLORS_COUNT;

extern const NamedTheme NAMED_THEMES[];
extern const size_t NAMED_THEMES_COUNT;

extern const char* ROUTINE_NAMES[];
extern const size_t ROUTINE_NAMES_COUNT;

RGB hlsToRgb(float h, float l, float s);
RGB hsvToRgb(float h, float s, float v);
void rgbToHsv(RGB c, float& h, float& s, float& v);
bool parseHexColor(const String& hexStr, RGB& out);
String rgbToHex(RGB c);

// Decodes a theme name, color name, 6-char hex string, or hue degree into RGB(s).
// Returns number of colors written to `out`.
size_t decodeColorToken(const String& token, RGB* out, size_t maxOut);
