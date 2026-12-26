#include "web_server.h"
#include "schools.h"
#include "web_ui.h"
#include "map_ui.h"
#include "api_docs.h"
#include <uri/UriBraces.h>
#include <WiFi.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_system.h>

static const char* resetReasonStr(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_POWERON:  return "poweron";
        case ESP_RST_SW:       return "software";
        case ESP_RST_PANIC:    return "panic";
        case ESP_RST_INT_WDT:  return "int_wdt";
        case ESP_RST_TASK_WDT: return "task_wdt";
        case ESP_RST_WDT:      return "wdt";
        case ESP_RST_BROWNOUT: return "brownout";
        case ESP_RST_EXT:      return "external";
        default:               return "other";
    }
}

static bool isSafeLedPin(uint8_t pin) {
    static const uint8_t SAFE_PINS[] = {4, 5, 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
    for (uint8_t p : SAFE_PINS) {
        if (p == pin) return true;
    }
    return false;
}

IlluminatiWebServer::IlluminatiWebServer(LedEngine& leds, Storage& storage, WifiManager& wifi,
                                         SportsTracker& sports, OtaUpdater& ota)
    : server_(80), leds_(leds), storage_(storage), wifi_(wifi), sports_(sports), ota_(ota) {}

void IlluminatiWebServer::begin() {
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/map", HTTP_GET, [this]() { handleMap(); });
    server_.on("/favicon.ico", HTTP_GET, [this]() { server_.send(204); });
    server_.on("/docs", HTTP_GET, [this]() { handleDocs(); });
    server_.on("/api", HTTP_GET, [this]() { handleDocs(); });
    server_.on("/api/openapi.json", HTTP_GET, [this]() { handleOpenApi(); });
    server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    server_.on("/off", HTTP_GET, [this]() { handleLegacyOff(); });
    server_.on(UriBraces("/routine/{}"), HTTP_GET, [this]() { handleLegacyRoutine(); });

    server_.on("/api/routine", HTTP_POST, [this]() { handleApiRoutine(); });
    server_.on("/api/settings", HTTP_GET, [this]() { handleStatus(); });
    server_.on("/api/settings", HTTP_POST, [this]() { handleApiSettings(); });
    server_.on("/api/test-order", HTTP_POST, [this]() { handleTestOrder(); });

    server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
    server_.on("/api/wifi", HTTP_POST, [this]() { handleWifiSave(); });
    server_.on("/api/wifi/reset", HTTP_POST, [this]() { handleWifiReset(); });

    server_.on("/api/schools", HTTP_GET, [this]() { handleSchoolsList(); });
    server_.on("/api/sports", HTTP_POST, [this]() { handleSportsUpdate(); });
    server_.on("/api/sports/refresh", HTTP_POST, [this]() { handleSportsRefresh(); });
    server_.on("/api/sports/test", HTTP_POST, [this]() { handleSportsTest(); });
    server_.on("/api/alert", HTTP_POST, [this]() { handleAlertTrigger(); });
    server_.on("/api/alert/stop", HTTP_POST, [this]() { handleAlertStop(); });
    server_.on("/api/map", HTTP_GET, [this]() { handleMapGet(); });
    server_.on("/api/map", HTTP_POST, [this]() { handleMapSave(); });
    server_.on("/api/map/clear", HTTP_POST, [this]() { handleMapClear(); });
    server_.on("/api/map/pixel", HTTP_POST, [this]() { handleMapPixel(); });
    server_.on(
        "/api/ota",
        HTTP_POST,
        [this]() { handleOtaComplete(); },
        [this]() { handleOtaUpload(); }
    );
    server_.on("/api/ota/config", HTTP_POST, [this]() { handleOtaConfig(); });
    server_.on("/api/ota/check", HTTP_POST, [this]() { handleOtaCheck(); });
    server_.on("/api/ota/install", HTTP_POST, [this]() { handleOtaInstall(); });

    // CORS preflight support for any external frontend (like original illuminati-web or localhost map studio)
    server_.on("/api/routine", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/settings", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/test-order", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/wifi", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/wifi/reset", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/sports", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/sports/refresh", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/sports/test", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/alert", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/alert/stop", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/map", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/map/clear", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/map/pixel", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/ota", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/ota/config", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/ota/check", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });
    server_.on("/api/ota/install", HTTP_OPTIONS, [this]() { sendCorsHeaders(); server_.send(204); });

    // Captive portal probe paths
    auto portalRedirect = [this]() { handleCaptiveOrNotFound(); };
    server_.on("/generate_204", HTTP_GET, portalRedirect);
    server_.on("/hotspot-detect.html", HTTP_GET, portalRedirect);
    server_.on("/fwlink", HTTP_GET, portalRedirect);
    server_.on("/ncsi.txt", HTTP_GET, portalRedirect);
    server_.on("/connecttest.txt", HTTP_GET, portalRedirect);
    server_.onNotFound(portalRedirect);

    server_.begin();
    Serial.println("[HTTP] Web server listening on port 80");
}

void IlluminatiWebServer::loop() {
    server_.handleClient();
    if (pendingReboot_ && static_cast<int32_t>(millis() - rebootAtMs_) >= 0) {
        Serial.println("[OTA] Shutting down Wi-Fi cleanly and restarting into new firmware...");
        server_.stop();
        WiFi.disconnect(false, false);
        WiFi.mode(WIFI_OFF);
        delay(200);
        ESP.restart();
    }
}

void IlluminatiWebServer::markRoutineDirty() {
    routineDirty_ = true;
    routineDirtyAtMs_ = millis();
}

bool IlluminatiWebServer::consumeRoutineDirty() {
    if (routineDirty_ && (millis() - routineDirtyAtMs_) >= STATE_SAVE_DELAY_MS) {
        routineDirty_ = false;
        return true;
    }
    return false;
}

void IlluminatiWebServer::sendCorsHeaders() {
    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
    server_.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void IlluminatiWebServer::sendJson(int code, const JsonDocument& doc) {
    sendCorsHeaders();
    String out;
    serializeJson(doc, out);
    server_.send(code, "application/json", out);
}

void IlluminatiWebServer::populateRoutineJson(JsonObject obj, const RoutineState& st) {
    obj["name"] = st.name;
    JsonObject args = obj["args"].to<JsonObject>();

    JsonArray cols = args["colors"].to<JsonArray>();
    for (uint8_t i = 0; i < st.colorCount; ++i) {
        JsonArray c = cols.add<JsonArray>();
        c.add(st.colors[i].r);
        c.add(st.colors[i].g);
        c.add(st.colors[i].b);
    }

    args["brightness"] = st.brightness;
    args["delay"] = st.delayMs;
    args["length"] = st.length;
    args["spacing"] = st.spacing;
    args["surround_spacing"] = st.surroundSpacing;
    args["spread"] = st.spread;
    args["reverse"] = st.reverse;
}

void IlluminatiWebServer::handleRoot() {
    server_.sendHeader("Cache-Control", "no-cache");
    server_.sendHeader("Content-Encoding", "gzip");
    server_.send_P(200, "text/html; charset=utf-8",
                   reinterpret_cast<const char*>(WEB_UI_HTML_GZ), WEB_UI_HTML_GZ_LEN);
}

void IlluminatiWebServer::handleMap() {
    server_.sendHeader("Cache-Control", "no-cache");
    server_.sendHeader("Content-Encoding", "gzip");
    server_.send_P(200, "text/html; charset=utf-8",
                   reinterpret_cast<const char*>(MAP_UI_HTML_GZ), MAP_UI_HTML_GZ_LEN);
}

void IlluminatiWebServer::handleDocs() {
    server_.sendHeader("Cache-Control", "no-cache");
    server_.sendHeader("Content-Encoding", "gzip");
    server_.send_P(200, "text/html; charset=utf-8",
                   reinterpret_cast<const char*>(API_DOCS_HTML_GZ), API_DOCS_HTML_GZ_LEN);
}

void IlluminatiWebServer::handleOpenApi() {
    sendCorsHeaders();
    server_.sendHeader("Cache-Control", "no-cache");
    server_.sendHeader("Content-Encoding", "gzip");
    server_.send_P(200, "application/json; charset=utf-8",
                   reinterpret_cast<const char*>(API_OPENAPI_JSON_GZ), API_OPENAPI_JSON_GZ_LEN);
}

void IlluminatiWebServer::handleStatus() {
    JsonDocument doc;
    populateRoutineJson(doc["routine"].to<JsonObject>(), leds_.state());

    JsonArray routines = doc["routines"].to<JsonArray>();
    for (size_t i = 0; i < ROUTINE_NAMES_COUNT; ++i) {
        routines.add(ROUTINE_NAMES[i]);
    }

    JsonObject colorsObj = doc["colors"].to<JsonObject>();
    for (size_t i = 0; i < NAMED_COLORS_COUNT; ++i) {
        JsonArray c = colorsObj[NAMED_COLORS[i].name].to<JsonArray>();
        c.add(NAMED_COLORS[i].rgb.r);
        c.add(NAMED_COLORS[i].rgb.g);
        c.add(NAMED_COLORS[i].rgb.b);
    }

    const SchoolInfo& activeSchool = sports_.school();
    JsonObject themesObj = doc["themes"].to<JsonObject>();
    for (size_t i = 0; i < NAMED_THEMES_COUNT; ++i) {
        JsonArray t = themesObj[NAMED_THEMES[i].name].to<JsonArray>();
        for (size_t j = 0; j < NAMED_THEMES[i].count; ++j) {
            JsonArray c = t.add<JsonArray>();
            c.add(NAMED_THEMES[i].colors[j].r);
            c.add(NAMED_THEMES[i].colors[j].g);
            c.add(NAMED_THEMES[i].colors[j].b);
        }
    }
    {
        JsonArray st = themesObj[activeSchool.id].to<JsonArray>();
        JsonArray c0 = st.add<JsonArray>();
        c0.add(activeSchool.primary.r);
        c0.add(activeSchool.primary.g);
        c0.add(activeSchool.primary.b);
        JsonArray c1 = st.add<JsonArray>();
        c1.add(activeSchool.secondary.r);
        c1.add(activeSchool.secondary.g);
        c1.add(activeSchool.secondary.b);
    }

    const HardwareConfig& hw = leds_.hardware();
    JsonObject hwObj = doc["hardware"].to<JsonObject>();
    hwObj["num_pixels"] = hw.numPixels;
    hwObj["data_pin"] = hw.dataPin;
    hwObj["pixel_order"] = hw.pixelOrder;
    hwObj["is_rgbw"] = leds_.isRgbw();
    hwObj["top_light"] = hw.topLight;
    hwObj["clockwise"] = hw.clockwise;
    hwObj["has_map"] = leds_.hasMap3D();
    hwObj["map_count"] = leds_.map3DCount();

    const NetworkConfig& net = wifi_.config();
    JsonObject netObj = doc["network"].to<JsonObject>();
    netObj["ap_mode"] = wifi_.isApMode();
    netObj["connected"] = wifi_.isStaConnected();
    netObj["ssid"] = net.ssid;
    netObj["hostname"] = net.hostname;
    netObj["tz"] = net.tz;
    netObj["ip"] = wifi_.ipAddress();
    netObj["rssi"] = wifi_.rssi();
    netObj["time_synced"] = wifi_.isTimeSynced();
    netObj["local_time"] = wifi_.formattedLocalTime();

    JsonObject alertObj = doc["alert"].to<JsonObject>();
    alertObj["active"] = leds_.isCelebrationActive();
    alertObj["label"] = leds_.activeCelebrationLabel();

    JsonObject preObj = doc["pregame"].to<JsonObject>();
    preObj["active"] = leds_.isPregameActive();
    preObj["preview"] = leds_.isPregamePreview();
    preObj["stage"] = leds_.pregameStage();
    preObj["label"] = leds_.pregameLabel();
    preObj["remaining_sec"] = leds_.pregameRemainingSec();

    auto writeGame = [&activeSchool](JsonObject obj, const TrackedGame& g) {
        obj["sport"] = g.sportKey;
        obj["label"] = g.sportLabel;
        obj["event_id"] = g.eventId;
        obj["short_name"] = g.shortName;
        obj["state"] = g.statusState;
        obj["detail"] = g.statusDetail;
        obj["team_abbr"] = activeSchool.abbr;
        obj["opp_abbr"] = g.oppAbbr;
        obj["team_score"] = g.teamScore;
        obj["opp_score"] = g.oppScore;
        obj["team_winner"] = g.teamWinner;
        obj["auburn_score"] = g.teamScore;
        obj["auburn_winner"] = g.teamWinner;
        obj["poll_ok"] = g.lastPollOk;
        obj["error"] = g.lastError;
    };

    SportsConfig scfg = sports_.config();
    JsonObject spObj = doc["sports"].to<JsonObject>();
    spObj["school_id"] = activeSchool.id;
    JsonObject scObj = spObj["school"].to<JsonObject>();
    scObj["id"] = activeSchool.id;
    scObj["name"] = activeSchool.name;
    scObj["mascot"] = activeSchool.mascot;
    scObj["conference"] = activeSchool.conference;
    scObj["abbr"] = activeSchool.abbr;
    scObj["rally_cry"] = activeSchool.rallyCry;
    JsonArray scCols = scObj["colors"].to<JsonArray>();
    JsonArray scC0 = scCols.add<JsonArray>();
    scC0.add(activeSchool.primary.r); scC0.add(activeSchool.primary.g); scC0.add(activeSchool.primary.b);
    JsonArray scC1 = scCols.add<JsonArray>();
    scC1.add(activeSchool.secondary.r); scC1.add(activeSchool.secondary.g); scC1.add(activeSchool.secondary.b);
    spObj["basketball_enabled"] = scfg.basketballEnabled;
    spObj["football_enabled"] = scfg.footballEnabled;
    spObj["game_ambiance"] = scfg.gameAmbiance;
    spObj["pregame_enabled"] = scfg.pregameEnabled;
    spObj["pregame_minutes"] = scfg.pregameMinutes;
    spObj["live_poll_sec"] = scfg.livePollSec;
    writeGame(spObj["basketball"].to<JsonObject>(), sports_.basketballSnapshot());
    writeGame(spObj["football"].to<JsonObject>(), sports_.footballSnapshot());

    JsonObject fwObj = doc["firmware"].to<JsonObject>();
    fwObj["version"] = FIRMWARE_VERSION;
    fwObj["build"] = String(__DATE__) + " " + String(__TIME__);
    const esp_partition_t* running = esp_ota_get_running_partition();
    fwObj["partition"] = running ? running->label : "unknown";
    fwObj["uptime_sec"] = millis() / 1000UL;
    fwObj["reset_reason"] = resetReasonStr(esp_reset_reason());
    fwObj["free_heap"] = ESP.getFreeHeap();

    OtaConfig ocfg = ota_.config();
    OtaStatus ost = ota_.status();
    JsonObject otaObj = doc["ota"].to<JsonObject>();
    otaObj["auto_update"] = ocfg.autoUpdate;
    otaObj["repo"] = ocfg.repo;
    otaObj["check_interval_hours"] = ocfg.checkIntervalHours;
    otaObj["state"] = ost.state;
    otaObj["current_version"] = ost.currentVersion;
    otaObj["latest_version"] = ost.latestVersion;
    otaObj["update_available"] = ost.updateAvailable;
    otaObj["asset_name"] = ost.assetName;
    otaObj["progress"] = ost.progress;
    otaObj["last_check_ago_sec"] = (ost.lastCheckMs > 0) ? static_cast<int32_t>((millis() - ost.lastCheckMs) / 1000UL) : -1;
    otaObj["last_error"] = ost.lastError;

    sendJson(200, doc);
}

void IlluminatiWebServer::handleLegacyOff() {
    RoutineState next = leds_.state();
    next.name = "off";
    leds_.setRoutine(next, true);
    markRoutineDirty();

    JsonDocument doc;
    populateRoutineJson(doc.to<JsonObject>(), leds_.state());
    sendJson(200, doc);
}

void IlluminatiWebServer::handleLegacyRoutine() {
    String name = server_.pathArg(0);
    name.toLowerCase();
    if (!LedEngine::isValidRoutine(name)) {
        JsonDocument err;
        err["error"] = "Unknown routine";
        sendJson(400, err);
        return;
    }

    RoutineState next = leds_.state();
    bool hasColorsParam = false;
    RGB parsedColors[MAX_COLORS];
    size_t parsedCount = 0;

    // Reset routine defaults (matching original Flask behavior where each routine class starts from defaults)
    LedEngine::applyRoutineDefaults(name, next);

    for (int i = 0; i < server_.args(); ++i) {
        String key = server_.argName(i);
        String val = server_.arg(i);
        if (key == "color") {
            hasColorsParam = true;
            if (parsedCount < MAX_COLORS) {
                parsedCount += decodeColorToken(val, &parsedColors[parsedCount], MAX_COLORS - parsedCount);
            }
        } else if (key == "brightness") {
            next.brightness = constrain(val.toInt(), 1, 100);
        } else if (key == "delay") {
            next.delayMs = constrain(val.toInt(), 5, 2000);
        } else if (key == "length") {
            next.length = constrain(val.toInt(), 1, 100);
        } else if (key == "spacing") {
            next.spacing = constrain(val.toInt(), 0, 50);
        } else if (key == "surround_spacing") {
            next.surroundSpacing = constrain(val.toInt(), 0, 50);
        } else if (key == "spread") {
            next.spread = constrain(val.toInt(), 0, 180);
        } else if (key == "reverse") {
            String lv = val;
            lv.toLowerCase();
            next.reverse = (lv == "true" || lv == "1" || lv == "yes");
        }
    }

    if (hasColorsParam) {
        next.colorCount = static_cast<uint8_t>(parsedCount);
        for (uint8_t i = 0; i < next.colorCount; ++i) {
            next.colors[i] = parsedColors[i];
        }
    }

    leds_.setRoutine(next, true);
    markRoutineDirty();

    JsonDocument doc;
    populateRoutineJson(doc.to<JsonObject>(), leds_.state());
    sendJson(200, doc);
}

void IlluminatiWebServer::handleApiRoutine() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    RoutineState next = leds_.state();
    String name = req["name"] | next.name.c_str();
    name.toLowerCase();
    if (!LedEngine::isValidRoutine(name)) {
        JsonDocument res;
        res["error"] = "Unknown routine";
        sendJson(400, res);
        return;
    }

    bool applyDefaults = req["apply_defaults"] | false;
    if (applyDefaults) {
        LedEngine::applyRoutineDefaults(name, next);
    } else {
        next.name = name;
    }

    if (req["colors"].is<JsonArray>()) {
        JsonArray arr = req["colors"].as<JsonArray>();
        next.colorCount = 0;
        for (JsonVariant v : arr) {
            if (next.colorCount >= MAX_COLORS) break;
            if (v.is<JsonArray>()) {
                JsonArray rgb = v.as<JsonArray>();
                if (rgb.size() >= 3) {
                    next.colors[next.colorCount++] = {
                        static_cast<uint8_t>(constrain(rgb[0].as<int>(), 0, 255)),
                        static_cast<uint8_t>(constrain(rgb[1].as<int>(), 0, 255)),
                        static_cast<uint8_t>(constrain(rgb[2].as<int>(), 0, 255))
                    };
                }
            } else if (v.is<const char*>()) {
                next.colorCount += decodeColorToken(String(v.as<const char*>()),
                                                    &next.colors[next.colorCount],
                                                    MAX_COLORS - next.colorCount);
            }
        }
    }

    if (req["brightness"].is<int>())       next.brightness      = constrain(req["brightness"].as<int>(), 1, 100);
    if (req["delay"].is<int>())            next.delayMs         = constrain(req["delay"].as<int>(), 5, 2000);
    if (req["length"].is<int>())           next.length          = constrain(req["length"].as<int>(), 1, 100);
    if (req["spacing"].is<int>())          next.spacing         = constrain(req["spacing"].as<int>(), 0, 50);
    if (req["surround_spacing"].is<int>()) next.surroundSpacing = constrain(req["surround_spacing"].as<int>(), 0, 50);
    if (req["spread"].is<int>())           next.spread          = constrain(req["spread"].as<int>(), 0, 180);
    if (req["reverse"].is<bool>())         next.reverse         = req["reverse"].as<bool>();

    leds_.setRoutine(next, true);
    markRoutineDirty();

    JsonDocument doc;
    populateRoutineJson(doc.to<JsonObject>(), leds_.state());
    sendJson(200, doc);
}

void IlluminatiWebServer::handleApiSettings() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    HardwareConfig hw = leds_.hardware();
    bool hwChanged = false;

    if (req["num_pixels"].is<int>()) {
        uint16_t n = constrain(req["num_pixels"].as<int>(), 1, MAX_PIXELS);
        if (n != hw.numPixels) { hw.numPixels = n; hwChanged = true; }
    }
    if (req["data_pin"].is<int>()) {
        uint8_t p = static_cast<uint8_t>(req["data_pin"].as<int>());
        if (isSafeLedPin(p) && p != hw.dataPin) { hw.dataPin = p; hwChanged = true; }
    }
    if (req["pixel_order"].is<const char*>()) {
        String ord = LedEngine::normalizePixelOrder(String(req["pixel_order"].as<const char*>()));
        if (ord != hw.pixelOrder) { hw.pixelOrder = ord; hwChanged = true; }
    }
    if (req["top_light"].is<int>()) {
        uint16_t t = constrain(req["top_light"].as<int>(), 0, max<int>(0, hw.numPixels - 1));
        if (t != hw.topLight) { hw.topLight = t; hwChanged = true; }
    }
    if (req["clockwise"].is<bool>()) {
        bool cw = req["clockwise"].as<bool>();
        if (cw != hw.clockwise) { hw.clockwise = cw; hwChanged = true; }
    }

    if (hwChanged) {
        storage_.saveHardware(hw);
        leds_.applyHardware(hw);
    }

    NetworkConfig net = wifi_.config();
    bool netChanged = false;
    if (req["hostname"].is<const char*>()) {
        String host = String(req["hostname"].as<const char*>());
        host.trim();
        host.toLowerCase();
        if (host.length() > 0 && host != net.hostname) {
            net.hostname = host;
            netChanged = true;
        }
    }
    if (req["tz"].is<const char*>()) {
        String tz = String(req["tz"].as<const char*>());
        tz.trim();
        if (tz.length() > 0 && tz != net.tz) {
            net.tz = tz;
            netChanged = true;
        }
    }

    if (netChanged) {
        storage_.saveNetwork(net);
        wifi_.updateConfig(net, false);
    }

    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleTestOrder() {
    leds_.startColorOrderTest(6000);
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleWifiScan() {
    int n = WiFi.scanNetworks(false, false);
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    // Deduplicate SSIDs keeping strongest RSSI
    for (int i = 0; i < n; ++i) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) continue;
        int32_t rssi = WiFi.RSSI(i);
        bool secure = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);

        bool duplicate = false;
        for (JsonObject existing : arr) {
            if (ssid == existing["ssid"].as<const char*>()) {
                if (rssi > existing["rssi"].as<int>()) {
                    existing["rssi"] = rssi;
                }
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            JsonObject item = arr.add<JsonObject>();
            item["ssid"] = ssid;
            item["rssi"] = rssi;
            item["secure"] = secure;
        }
    }
    WiFi.scanDelete();
    sendJson(200, doc);
}

void IlluminatiWebServer::handleWifiSave() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err || !req["ssid"].is<const char*>()) {
        JsonDocument res;
        res["error"] = "Missing SSID";
        sendJson(400, res);
        return;
    }

    NetworkConfig net = wifi_.config();
    net.ssid = String(req["ssid"].as<const char*>());
    net.ssid.trim();
    net.password = String(req["password"] | "");

    storage_.saveNetwork(net);

    JsonDocument res;
    res["ok"] = true;
    res["ssid"] = net.ssid;
    res["hostname"] = net.hostname;
    sendJson(200, res);

    wifi_.updateConfig(net, true);
}

void IlluminatiWebServer::handleWifiReset() {
    storage_.clearWifiCredentials();

    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);

    NetworkConfig net = wifi_.config();
    net.ssid = "";
    net.password = "";
    wifi_.updateConfig(net, true);
}

void IlluminatiWebServer::handleSchoolsList() {
    JsonDocument doc;
    doc["default"] = DEFAULT_SCHOOL_ID;
    doc["selected"] = sports_.school().id;
    JsonArray arr = doc["schools"].to<JsonArray>();
    for (size_t i = 0; i < SCHOOLS_COUNT; ++i) {
        const SchoolInfo& sc = SCHOOLS[i];
        JsonObject o = arr.add<JsonObject>();
        o["id"] = sc.id;
        o["name"] = sc.name;
        o["mascot"] = sc.mascot;
        o["conference"] = sc.conference;
        o["abbr"] = sc.abbr;
        o["rally_cry"] = sc.rallyCry;
        JsonArray cols = o["colors"].to<JsonArray>();
        JsonArray c0 = cols.add<JsonArray>();
        c0.add(sc.primary.r); c0.add(sc.primary.g); c0.add(sc.primary.b);
        JsonArray c1 = cols.add<JsonArray>();
        c1.add(sc.secondary.r); c1.add(sc.secondary.g); c1.add(sc.secondary.b);
    }
    sendJson(200, doc);
}

void IlluminatiWebServer::handleSportsUpdate() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    SportsConfig cfg = sports_.config();
    if (req["school_id"].is<const char*>()) {
        String sid = String(req["school_id"].as<const char*>());
        sid.trim();
        sid.toLowerCase();
        if (!isValidSchoolId(sid)) {
            JsonDocument res;
            res["error"] = "Unknown school_id";
            sendJson(400, res);
            return;
        }
        cfg.schoolId = sid;
    }
    if (req["basketball_enabled"].is<bool>()) cfg.basketballEnabled = req["basketball_enabled"].as<bool>();
    if (req["football_enabled"].is<bool>())   cfg.footballEnabled   = req["football_enabled"].as<bool>();
    if (req["game_ambiance"].is<bool>())      cfg.gameAmbiance      = req["game_ambiance"].as<bool>();
    if (req["pregame_enabled"].is<bool>())    cfg.pregameEnabled    = req["pregame_enabled"].as<bool>();
    if (req["pregame_minutes"].is<int>())     cfg.pregameMinutes    = constrain(req["pregame_minutes"].as<int>(), 5, 60);
    if (req["live_poll_sec"].is<int>())       cfg.livePollSec       = constrain(req["live_poll_sec"].as<int>(), 5, 60);

    storage_.saveSports(cfg);
    sports_.updateConfig(cfg);

    const SchoolInfo& sc = findSchool(cfg.schoolId);
    leds_.setTeamTheme(sc.primary, sc.secondary, sc.rallyCry);

    if (req["apply_colors"] | false) {
        RoutineState next = leds_.state();
        next.colorCount = 2;
        next.colors[0] = sc.primary;
        next.colors[1] = sc.secondary;
        if (next.name == "off") next.name = "solid";
        leds_.setRoutine(next, true);
        markRoutineDirty();
    }

    JsonDocument res;
    res["ok"] = true;
    res["school_id"] = sc.id;
    sendJson(200, res);
}

void IlluminatiWebServer::handleSportsRefresh() {
    sports_.requestImmediatePoll();
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleSportsTest() {
    String preset = server_.arg("preset");
    if (preset.length() == 0 && server_.hasArg("plain")) {
        JsonDocument req;
        if (!deserializeJson(req, server_.arg("plain"))) {
            preset = req["preset"] | "";
        }
    }

    if (!sports_.triggerTestCelebration(leds_, preset)) {
        JsonDocument res;
        res["error"] = "Unknown preset (use mbb_1, mbb_2, mbb_3, cfb_1, cfb_2, cfb_3, cfb_td, win, pregame)";
        sendJson(400, res);
        return;
    }

    JsonDocument res;
    res["ok"] = true;
    res["label"] = leds_.isPregamePreview() ? "4-Stage Pre-Game Preview (20s)" : leds_.activeCelebrationLabel();
    sendJson(200, res);
}

void IlluminatiWebServer::handleAlertTrigger() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    String label   = req["label"] | "Alert!";
    String pattern = req["pattern"] | "chase";
    uint32_t flashMs    = constrain(req["flash_ms"] | 1500, 0, 10000);
    uint16_t flashInt   = constrain(req["flash_interval_ms"] | 120, 40, 1000);
    uint32_t durationMs = constrain(req["duration_ms"] | 10000, 1000, 60000);
    uint16_t delayMs    = constrain(req["delay"] | 75, 15, 500);
    uint8_t brightness  = constrain(req["brightness"] | 80, 10, 100);

    RGB cols[MAX_COLORS];
    uint8_t colCount = 0;
    if (req["colors"].is<JsonArray>()) {
        for (JsonVariant v : req["colors"].as<JsonArray>()) {
            if (colCount >= MAX_COLORS) break;
            if (v.is<JsonArray>()) {
                JsonArray a = v.as<JsonArray>();
                if (a.size() >= 3) {
                    cols[colCount++] = {
                        static_cast<uint8_t>(constrain(a[0].as<int>(), 0, 255)),
                        static_cast<uint8_t>(constrain(a[1].as<int>(), 0, 255)),
                        static_cast<uint8_t>(constrain(a[2].as<int>(), 0, 255))
                    };
                }
            } else if (v.is<const char*>()) {
                colCount += decodeColorToken(String(v.as<const char*>()), &cols[colCount], MAX_COLORS - colCount);
            }
        }
    }

    leds_.triggerCelebration(label, pattern, cols, colCount, flashMs, flashInt, durationMs, delayMs, 4, 2, brightness);

    JsonDocument res;
    res["ok"] = true;
    res["label"] = leds_.activeCelebrationLabel();
    sendJson(200, res);
}

void IlluminatiWebServer::handleAlertStop() {
    leds_.cancelCelebration();
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleOtaUpload() {
    HTTPUpload& upload = server_.upload();
    if (upload.status == UPLOAD_FILE_START) {
        otaOk_ = false;
        otaBytesWritten_ = 0;
        otaError_ = "";
        Serial.printf("[OTA] HTTP upload started: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            otaError_ = Update.errorString();
            Serial.printf("[OTA] Update.begin failed: %s\n", otaError_.c_str());
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (otaError_.length() == 0) {
            size_t written = Update.write(upload.buf, upload.currentSize);
            if (written != upload.currentSize) {
                otaError_ = Update.errorString();
                Serial.printf("[OTA] Update.write failed: %s\n", otaError_.c_str());
            } else {
                otaBytesWritten_ += written;
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (otaError_.length() == 0) {
            if (otaBytesWritten_ == 0) {
                otaError_ = "Empty firmware file";
                Update.abort();
            } else if (Update.end(true)) {
                otaOk_ = true;
                Serial.printf("[OTA] HTTP upload complete (%u bytes)\n",
                              static_cast<unsigned int>(otaBytesWritten_));
            } else {
                otaError_ = Update.errorString();
                Serial.printf("[OTA] Update.end failed: %s\n", otaError_.c_str());
            }
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
        otaOk_ = false;
        otaError_ = "Upload aborted";
        Serial.println("[OTA] HTTP upload aborted");
    }
}

void IlluminatiWebServer::handleOtaComplete() {
    JsonDocument res;
    if (otaOk_ && !Update.hasError()) {
        res["ok"] = true;
        res["bytes"] = otaBytesWritten_;
        res["rebooting"] = true;
        sendJson(200, res);
        pendingReboot_ = true;
        rebootAtMs_ = millis() + 600;
    } else {
        res["ok"] = false;
        res["error"] = otaError_.length() > 0 ? otaError_ : String(Update.errorString());
        sendJson(500, res);
    }
}

void IlluminatiWebServer::handleOtaConfig() {
    JsonDocument req;
    if (deserializeJson(req, server_.arg("plain"))) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    OtaConfig cfg = ota_.config();
    if (req["auto_update"].is<bool>()) cfg.autoUpdate = req["auto_update"].as<bool>();
    if (req["repo"].is<const char*>()) {
        String r = String(req["repo"].as<const char*>());
        r.trim();
        if (r.length() > 0) cfg.repo = r;
    }
    if (req["check_interval_hours"].is<int>()) {
        cfg.checkIntervalHours = constrain(req["check_interval_hours"].as<int>(), 1, 168);
    }

    storage_.saveOta(cfg);
    ota_.updateConfig(cfg);

    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleOtaCheck() {
    bool install = false;
    if (server_.hasArg("plain") && server_.arg("plain").length() > 0) {
        JsonDocument req;
        if (!deserializeJson(req, server_.arg("plain"))) {
            install = req["install"] | false;
        }
    }
    ota_.requestCheck(install);
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleOtaInstall() {
    ota_.requestInstall();
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleMapGet() {
    JsonDocument doc;
    doc["has_map"] = leds_.hasMap3D();
    doc["count"] = leds_.map3DCount();
    doc["num_pixels"] = leds_.hardware().numPixels;
    JsonArray pts = doc["points"].to<JsonArray>();
    const Pixel3D* p = leds_.map3DPoints();
    for (uint16_t i = 0; i < leds_.map3DCount(); ++i) {
        JsonArray row = pts.add<JsonArray>();
        row.add(p[i].x);
        row.add(p[i].y);
        row.add(p[i].z);
    }
    sendJson(200, doc);
}

void IlluminatiWebServer::handleMapSave() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err || !req["points"].is<JsonArray>()) {
        JsonDocument res;
        res["error"] = "Expected JSON {\"points\": [[x,y,z], ...]}";
        sendJson(400, res);
        return;
    }

    JsonArray arr = req["points"].as<JsonArray>();
    static Pixel3D parsed[MAX_PIXELS];
    uint16_t count = 0;
    for (JsonVariant v : arr) {
        if (count >= MAX_PIXELS) break;
        if (!v.is<JsonArray>()) continue;
        JsonArray row = v.as<JsonArray>();
        if (row.size() < 3) continue;
        parsed[count].x = static_cast<int8_t>(constrain(row[0].as<int>(), -100, 100));
        parsed[count].y = static_cast<uint8_t>(constrain(row[1].as<int>(), 0, 255));
        parsed[count].z = static_cast<int8_t>(constrain(row[2].as<int>(), -100, 100));
        count++;
    }

    if (count == 0) {
        JsonDocument res;
        res["error"] = "No valid 3D points";
        sendJson(400, res);
        return;
    }

    storage_.saveMap3D(parsed, count);
    leds_.exitCalibration();
    leds_.setMap3D(parsed, count);
    Serial.printf("[Map3D] Saved %u 3D pixel coordinates to flash\n", count);

    JsonDocument res;
    res["ok"] = true;
    res["count"] = count;
    sendJson(200, res);
}

void IlluminatiWebServer::handleMapClear() {
    storage_.clearMap3D();
    leds_.clearMap3D();
    JsonDocument res;
    res["ok"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleMapPixel() {
    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        JsonDocument res;
        res["error"] = "Invalid JSON";
        sendJson(400, res);
        return;
    }

    if (req["exit"] | false) {
        leds_.exitCalibration();
        JsonDocument res;
        res["ok"] = true;
        res["active"] = false;
        sendJson(200, res);
        return;
    }

    int index = req["index"] | -1;
    uint8_t brightness = constrain(req["brightness"] | 85, 10, 100);
    leds_.setCalibrationPixel(index, brightness);

    JsonDocument res;
    res["ok"] = true;
    res["index"] = index;
    res["active"] = true;
    sendJson(200, res);
}

void IlluminatiWebServer::handleCaptiveOrNotFound() {
    if (wifi_.isApMode()) {
        String target = "http://" + WiFi.softAPIP().toString() + "/";
        server_.sendHeader("Location", target, true);
        server_.send(302, "text/plain", "");
        return;
    }
    sendCorsHeaders();
    server_.send(404, "text/plain", "Not found");
}
