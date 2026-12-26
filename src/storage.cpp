#include "storage.h"
#include "schools.h"
#include <Preferences.h>

static const char* NVS_NS = "illuminati";

void Storage::loadHardware(HardwareConfig& hw) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return;
    }
    hw.numPixels  = prefs.getUShort("hw_pixels", DEFAULT_NUM_PIXELS);
    hw.dataPin    = prefs.getUChar("hw_pin", DEFAULT_LED_PIN);
    hw.pixelOrder = prefs.getString("hw_order", DEFAULT_PIXEL_ORDER);
    hw.topLight   = prefs.getUShort("hw_top", DEFAULT_TOP_LIGHT);
    hw.clockwise  = prefs.getBool("hw_cw", DEFAULT_CLOCKWISE);
    prefs.end();
}

void Storage::saveHardware(const HardwareConfig& hw) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putUShort("hw_pixels", hw.numPixels);
    prefs.putUChar("hw_pin", hw.dataPin);
    prefs.putString("hw_order", hw.pixelOrder);
    prefs.putUShort("hw_top", hw.topLight);
    prefs.putBool("hw_cw", hw.clockwise);
    prefs.end();
}

void Storage::loadRoutine(RoutineState& state) {
    Preferences prefs;
    bool opened = prefs.begin(NVS_NS, true);
    if (!opened || !prefs.isKey("r_name")) {
        if (opened) prefs.end();
        // Friendly out-of-box default so wiring is immediately verifiable on first boot
        LedEngine::applyRoutineDefaults("rainbow", state);
        state.brightness = 40;
        state.colorCount = 3;
        state.colors[0] = {255, 0, 0};
        state.colors[1] = {0, 255, 0};
        state.colors[2] = {0, 0, 255};
        return;
    }

    state.name            = prefs.getString("r_name", "rainbow");
    if (!LedEngine::isValidRoutine(state.name)) state.name = "rainbow";
    state.brightness      = prefs.getUChar("r_bright", 50);
    state.delayMs         = prefs.getUShort("r_delay", 100);
    state.length          = prefs.getUShort("r_len", 1);
    state.spacing         = prefs.getUShort("r_space", 0);
    state.surroundSpacing = prefs.getUShort("r_sspace", 0);
    state.spread          = prefs.getUShort("r_spread", 0);
    state.reverse         = prefs.getBool("r_rev", false);

    String colorCsv = prefs.getString("r_colors", "ff0000,00ff00,0000ff");
    prefs.end();

    state.colorCount = 0;
    int start = 0;
    while (start < static_cast<int>(colorCsv.length()) && state.colorCount < MAX_COLORS) {
        int comma = colorCsv.indexOf(',', start);
        String token = (comma < 0) ? colorCsv.substring(start) : colorCsv.substring(start, comma);
        RGB parsed;
        if (parseHexColor(token, parsed)) {
            state.colors[state.colorCount++] = parsed;
        }
        if (comma < 0) break;
        start = comma + 1;
    }
}

void Storage::saveRoutine(const RoutineState& state) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putString("r_name", state.name);
    prefs.putUChar("r_bright", state.brightness);
    prefs.putUShort("r_delay", state.delayMs);
    prefs.putUShort("r_len", state.length);
    prefs.putUShort("r_space", state.spacing);
    prefs.putUShort("r_sspace", state.surroundSpacing);
    prefs.putUShort("r_spread", state.spread);
    prefs.putBool("r_rev", state.reverse);

    String csv;
    for (uint8_t i = 0; i < state.colorCount; ++i) {
        if (i > 0) csv += ",";
        csv += rgbToHex(state.colors[i]);
    }
    prefs.putString("r_colors", csv);
    prefs.end();
}

void Storage::loadNetwork(NetworkConfig& net) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return;
    }
    net.ssid     = prefs.getString("net_ssid", "");
    net.password = prefs.getString("net_pass", "");
    net.hostname = prefs.getString("net_host", DEFAULT_HOSTNAME);
    net.tz       = prefs.getString("net_tz", DEFAULT_TZ);
    prefs.end();

    if (net.hostname.length() == 0) net.hostname = DEFAULT_HOSTNAME;
    if (net.tz.length() == 0) net.tz = DEFAULT_TZ;
}

void Storage::saveNetwork(const NetworkConfig& net) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putString("net_ssid", net.ssid);
    prefs.putString("net_pass", net.password);
    prefs.putString("net_host", net.hostname);
    prefs.putString("net_tz", net.tz);
    prefs.end();
}

void Storage::clearWifiCredentials() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putString("net_ssid", "");
    prefs.putString("net_pass", "");
    prefs.end();
}

void Storage::loadSports(SportsConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return;
    }
    cfg.schoolId          = prefs.getString("sp_school", DEFAULT_SCHOOL_ID);
    if (!isValidSchoolId(cfg.schoolId)) cfg.schoolId = DEFAULT_SCHOOL_ID;
    cfg.basketballEnabled = prefs.getBool("sp_mbb", true);
    cfg.footballEnabled   = prefs.getBool("sp_cfb", true);
    cfg.gameAmbiance      = prefs.getBool("sp_amb", false);
    cfg.pregameEnabled    = prefs.getBool("sp_pre", true);
    cfg.pregameMinutes    = prefs.getUShort("sp_pre_m", 30);
    cfg.livePollSec       = prefs.getUShort("sp_poll", DEFAULT_SPORTS_POLL_SEC);
    prefs.end();
}

void Storage::saveSports(const SportsConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putString("sp_school", isValidSchoolId(cfg.schoolId) ? cfg.schoolId : String(DEFAULT_SCHOOL_ID));
    prefs.putBool("sp_mbb", cfg.basketballEnabled);
    prefs.putBool("sp_cfb", cfg.footballEnabled);
    prefs.putBool("sp_amb", cfg.gameAmbiance);
    prefs.putBool("sp_pre", cfg.pregameEnabled);
    prefs.putUShort("sp_pre_m", cfg.pregameMinutes);
    prefs.putUShort("sp_poll", cfg.livePollSec);
    prefs.end();
}

uint16_t Storage::loadMap3D(Pixel3D* outPoints, uint16_t maxPoints) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return 0;
    }
    size_t len = prefs.getBytesLength("map3d");
    if (len == 0 || (len % sizeof(Pixel3D)) != 0) {
        prefs.end();
        return 0;
    }
    uint16_t count = static_cast<uint16_t>(len / sizeof(Pixel3D));
    if (count > maxPoints) count = maxPoints;
    size_t readBytes = prefs.getBytes("map3d", outPoints, count * sizeof(Pixel3D));
    prefs.end();
    return static_cast<uint16_t>(readBytes / sizeof(Pixel3D));
}

void Storage::saveMap3D(const Pixel3D* points, uint16_t count) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    if (count == 0) {
        prefs.remove("map3d");
    } else {
        prefs.putBytes("map3d", points, count * sizeof(Pixel3D));
    }
    prefs.end();
}

void Storage::clearMap3D() {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.remove("map3d");
    prefs.end();
}

void Storage::loadOta(OtaConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, true)) {
        return;
    }
    cfg.autoUpdate         = prefs.getBool("ota_auto", DEFAULT_OTA_AUTO);
    cfg.repo               = prefs.getString("ota_repo", DEFAULT_GITHUB_REPO);
    cfg.checkIntervalHours = prefs.getUShort("ota_hrs", DEFAULT_OTA_CHECK_HOURS);
    prefs.end();
    if (cfg.repo.length() == 0) cfg.repo = DEFAULT_GITHUB_REPO;
}

void Storage::saveOta(const OtaConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) {
        return;
    }
    prefs.putBool("ota_auto", cfg.autoUpdate);
    prefs.putString("ota_repo", cfg.repo);
    prefs.putUShort("ota_hrs", cfg.checkIntervalHours);
    prefs.end();
}
