#include "colors.h"
#include "schools.h"
#include <math.h>

const NamedColor NAMED_COLORS[] = {
    {"red",    {255, 0,   0}},
    {"orange", {255, 127, 0}},
    {"yellow", {255, 255, 0}},
    {"green",  {0,   255, 0}},
    {"blue",   {0,   0,   255}},
    {"indigo", {75,  0,   130}},
    {"violet", {143, 0,   255}},
    {"white",  {255, 255, 255}},
    {"black",  {0,   0,   0}},
};
const size_t NAMED_COLORS_COUNT = sizeof(NAMED_COLORS) / sizeof(NAMED_COLORS[0]);

static const RGB THEME_MARDI_GRAS[] = {{0, 255, 0}, {255, 255, 0}, {128, 0, 255}};
static const RGB THEME_RAINBOW[]    = {{255, 0, 0}, {255, 127, 0}, {255, 255, 0}, {0, 255, 0}, {0, 0, 255}, {128, 0, 255}, {255, 0, 255}};
static const RGB THEME_XMAS[]       = {{255, 0, 0}, {0, 255, 0}, {255, 255, 255}};
static const RGB THEME_EASTER[]     = {{0, 255, 255}, {0, 255, 96}, {255, 0, 255}, {255, 255, 0}};
static const RGB THEME_RGB[]        = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};

const NamedTheme NAMED_THEMES[] = {
    {"mardi_gras", THEME_MARDI_GRAS, sizeof(THEME_MARDI_GRAS) / sizeof(RGB)},
    {"rainbow",    THEME_RAINBOW,    sizeof(THEME_RAINBOW) / sizeof(RGB)},
    {"xmas",       THEME_XMAS,       sizeof(THEME_XMAS) / sizeof(RGB)},
    {"easter",     THEME_EASTER,     sizeof(THEME_EASTER) / sizeof(RGB)},
    {"rgb",        THEME_RGB,        sizeof(THEME_RGB) / sizeof(RGB)},
};
const size_t NAMED_THEMES_COUNT = sizeof(NAMED_THEMES) / sizeof(NAMED_THEMES[0]);

const char* ROUTINE_NAMES[] = {
    "off",
    "solid",
    "chase",
    "fade",
    "flicker",
    "trails",
    "twinkle",
    "vertical",
    "horizontal",
    "spin",
    "spiral",
    "cycle",
    "rainbow",
    "tree_rainbow",
};
const size_t ROUTINE_NAMES_COUNT = sizeof(ROUTINE_NAMES) / sizeof(ROUTINE_NAMES[0]);

static float hueToChannel(float m1, float m2, float hue) {
    hue = fmodf(hue, 1.0f);
    if (hue < 0.0f) hue += 1.0f;
    if (hue < 1.0f / 6.0f) return m1 + (m2 - m1) * hue * 6.0f;
    if (hue < 0.5f)        return m2;
    if (hue < 2.0f / 3.0f) return m1 + (m2 - m1) * (2.0f / 3.0f - hue) * 6.0f;
    return m1;
}

RGB hlsToRgb(float h, float l, float s) {
    if (s <= 0.0f) {
        uint8_t v = static_cast<uint8_t>(roundf(constrain(l, 0.0f, 1.0f) * 255.0f));
        return {v, v, v};
    }
    float m2 = (l <= 0.5f) ? (l * (1.0f + s)) : (l + s - (l * s));
    float m1 = 2.0f * l - m2;
    uint8_t r = static_cast<uint8_t>(roundf(constrain(hueToChannel(m1, m2, h + 1.0f / 3.0f), 0.0f, 1.0f) * 255.0f));
    uint8_t g = static_cast<uint8_t>(roundf(constrain(hueToChannel(m1, m2, h), 0.0f, 1.0f) * 255.0f));
    uint8_t b = static_cast<uint8_t>(roundf(constrain(hueToChannel(m1, m2, h - 1.0f / 3.0f), 0.0f, 1.0f) * 255.0f));
    return {r, g, b};
}

RGB hsvToRgb(float h, float s, float v) {
    v = constrain(v, 0.0f, 1.0f);
    s = constrain(s, 0.0f, 1.0f);
    if (s <= 0.0f) {
        uint8_t gray = static_cast<uint8_t>(roundf(v * 255.0f));
        return {gray, gray, gray};
    }
    h = fmodf(h, 1.0f);
    if (h < 0.0f) h += 1.0f;

    int i = static_cast<int>(floorf(h * 6.0f));
    float f = (h * 6.0f) - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));

    float rf = 0, gf = 0, bf = 0;
    switch (i % 6) {
        case 0: rf = v; gf = t; bf = p; break;
        case 1: rf = q; gf = v; bf = p; break;
        case 2: rf = p; gf = v; bf = t; break;
        case 3: rf = p; gf = q; bf = v; break;
        case 4: rf = t; gf = p; bf = v; break;
        case 5: rf = v; gf = p; bf = q; break;
    }
    return {
        static_cast<uint8_t>(roundf(rf * 255.0f)),
        static_cast<uint8_t>(roundf(gf * 255.0f)),
        static_cast<uint8_t>(roundf(bf * 255.0f))
    };
}

void rgbToHsv(RGB c, float& h, float& s, float& v) {
    float r = c.r / 255.0f;
    float g = c.g / 255.0f;
    float b = c.b / 255.0f;
    float maxc = max(r, max(g, b));
    float minc = min(r, min(g, b));
    v = maxc;
    if (maxc == minc) {
        h = 0.0f;
        s = 0.0f;
        return;
    }
    float delta = maxc - minc;
    s = delta / maxc;
    if (r == maxc) {
        h = (g - b) / delta;
    } else if (g == maxc) {
        h = 2.0f + (b - r) / delta;
    } else {
        h = 4.0f + (r - g) / delta;
    }
    h = fmodf(h / 6.0f, 1.0f);
    if (h < 0.0f) h += 1.0f;
}

static int hexNibble(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

bool parseHexColor(const String& hexStr, RGB& out) {
    String s = hexStr;
    s.trim();
    if (s.startsWith("#")) s = s.substring(1);
    if (s.length() != 6) return false;
    int vals[6];
    for (int i = 0; i < 6; ++i) {
        vals[i] = hexNibble(s[i]);
        if (vals[i] < 0) return false;
    }
    out.r = static_cast<uint8_t>((vals[0] << 4) | vals[1]);
    out.g = static_cast<uint8_t>((vals[2] << 4) | vals[3]);
    out.b = static_cast<uint8_t>((vals[4] << 4) | vals[5]);
    return true;
}

String rgbToHex(RGB c) {
    char buf[7];
    snprintf(buf, sizeof(buf), "%02x%02x%02x", c.r, c.g, c.b);
    return String(buf);
}

size_t decodeColorToken(const String& rawToken, RGB* out, size_t maxOut) {
    if (maxOut == 0) return 0;
    String token = rawToken;
    token.trim();
    token.toLowerCase();
    if (token.length() == 0) return 0;

    // 1. Check themes
    for (size_t i = 0; i < NAMED_THEMES_COUNT; ++i) {
        if (token == NAMED_THEMES[i].name) {
            size_t n = min(NAMED_THEMES[i].count, maxOut);
            for (size_t j = 0; j < n; ++j) {
                out[j] = NAMED_THEMES[i].colors[j];
            }
            return n;
        }
    }

    // 1b. Check predefined schools (e.g. "auburn", "alabama", "georgia", "lsu")
    for (size_t i = 0; i < SCHOOLS_COUNT; ++i) {
        if (token == SCHOOLS[i].id) {
            out[0] = SCHOOLS[i].primary;
            if (maxOut >= 2) {
                out[1] = SCHOOLS[i].secondary;
                return 2;
            }
            return 1;
        }
    }

    // 2. Check named colors
    for (size_t i = 0; i < NAMED_COLORS_COUNT; ++i) {
        if (token == NAMED_COLORS[i].name) {
            out[0] = NAMED_COLORS[i].rgb;
            return 1;
        }
    }

    // 3. Check 6-char hex (with optional #)
    RGB hexColor;
    if (parseHexColor(token, hexColor)) {
        out[0] = hexColor;
        return 1;
    }

    // 4. Fallback: hue in degrees (matching original lights.py)
    float deg = token.toFloat();
    out[0] = hlsToRgb(deg / 360.0f, 0.5f, 1.0f);
    return 1;
}
