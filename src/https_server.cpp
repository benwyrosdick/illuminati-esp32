#include "https_server.h"
#include "tls_cert.h"
#include "web_ui.h"
#include "map_ui.h"
#include "api_docs.h"
#include <ArduinoJson.h>
#include <esp_ota_ops.h>
#include <esp_system.h>

IlluminatiHttpsServer::IlluminatiHttpsServer(LedEngine& leds, Storage& storage,
                                             WifiManager& wifi, SportsTracker& sports,
                                             SemaphoreHandle_t ledMutex)
    : leds_(leds), storage_(storage), wifi_(wifi), sports_(sports), ledMutex_(ledMutex) {}

bool IlluminatiHttpsServer::begin() {
    if (handle_ != nullptr) return true;

    httpd_ssl_config_t conf = HTTPD_SSL_CONFIG_DEFAULT();
    conf.servercert = reinterpret_cast<const uint8_t*>(SERVER_CERT_PEM);
    conf.servercert_len = SERVER_CERT_PEM_LEN;
    conf.prvtkey_pem = reinterpret_cast<const uint8_t*>(SERVER_KEY_PEM);
    conf.prvtkey_len = SERVER_KEY_PEM_LEN;
    conf.port_secure = 443;
    conf.httpd.max_open_sockets = 2;  // Keep TLS heap usage safe alongside ESPN client
    conf.httpd.lru_purge_enable = true;
    conf.httpd.max_uri_handlers = 14;
    conf.httpd.stack_size = 10240;
    conf.httpd.core_id = 0;

    esp_err_t err = httpd_ssl_start(&handle_, &conf);
    if (err != ESP_OK) {
        Serial.printf("[HTTPS] Failed to start on port 443: 0x%x\n", err);
        handle_ = nullptr;
        return false;
    }

    auto reg = [&](const char* uri, httpd_method_t method, esp_err_t (*fn)(httpd_req_t*)) {
        httpd_uri_t h = {};
        h.uri = uri;
        h.method = method;
        h.handler = fn;
        h.user_ctx = this;
        httpd_register_uri_handler(handle_, &h);
    };

    reg("/", HTTP_GET, onRoot);
    reg("/map", HTTP_GET, onMap);
    reg("/docs", HTTP_GET, onDocs);
    reg("/api/openapi.json", HTTP_GET, onOpenApi);
    reg("/favicon.ico", HTTP_GET, onFavicon);
    reg("/api/status", HTTP_GET, onStatus);
    reg("/api/routine", HTTP_POST, onRoutine);
    reg("/api/map", HTTP_GET, onMapGet);
    reg("/api/map", HTTP_POST, onMapSave);
    reg("/api/map/clear", HTTP_POST, onMapClear);
    reg("/api/map/pixel", HTTP_POST, onMapPixel);

    Serial.println("[HTTPS] Secure server listening on port 443 (self-signed ECDSA P-256)");
    return true;
}

void IlluminatiHttpsServer::stop() {
    if (handle_ != nullptr) {
        httpd_ssl_stop(handle_);
        handle_ = nullptr;
    }
}

esp_err_t IlluminatiHttpsServer::readBody(httpd_req_t* req, String& out, size_t maxBytes) {
    if (req->content_len <= 0) {
        out = "";
        return ESP_OK;
    }
    if (static_cast<size_t>(req->content_len) > maxBytes) {
        return ESP_ERR_INVALID_SIZE;
    }
    out.reserve(req->content_len + 1);
    char buf[512];
    size_t remaining = req->content_len;
    while (remaining > 0) {
        int r = httpd_req_recv(req, buf, min(sizeof(buf), remaining));
        if (r <= 0) {
            if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
            return ESP_FAIL;
        }
        out.concat(buf, r);
        remaining -= static_cast<size_t>(r);
    }
    return ESP_OK;
}

esp_err_t IlluminatiHttpsServer::sendJson(httpd_req_t* req, const char* status, const String& json) {
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, json.c_str(), json.length());
}

esp_err_t IlluminatiHttpsServer::sendGzipAsset(httpd_req_t* req, const char* contentType,
                                               const uint8_t* data, size_t len) {
    httpd_resp_set_type(req, contentType);
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    return httpd_resp_send(req, reinterpret_cast<const char*>(data), len);
}

esp_err_t IlluminatiHttpsServer::onRoot(httpd_req_t* req) {
    return sendGzipAsset(req, "text/html; charset=utf-8", WEB_UI_HTML_GZ, WEB_UI_HTML_GZ_LEN);
}

esp_err_t IlluminatiHttpsServer::onMap(httpd_req_t* req) {
    return sendGzipAsset(req, "text/html; charset=utf-8", MAP_UI_HTML_GZ, MAP_UI_HTML_GZ_LEN);
}

esp_err_t IlluminatiHttpsServer::onDocs(httpd_req_t* req) {
    return sendGzipAsset(req, "text/html; charset=utf-8", API_DOCS_HTML_GZ, API_DOCS_HTML_GZ_LEN);
}

esp_err_t IlluminatiHttpsServer::onOpenApi(httpd_req_t* req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return sendGzipAsset(req, "application/json; charset=utf-8", API_OPENAPI_JSON_GZ, API_OPENAPI_JSON_GZ_LEN);
}

esp_err_t IlluminatiHttpsServer::onFavicon(httpd_req_t* req) {
    httpd_resp_set_status(req, "204 No Content");
    return httpd_resp_send(req, nullptr, 0);
}

esp_err_t IlluminatiHttpsServer::onStatus(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);

    RoutineState st;
    HardwareConfig hw;
    bool isRgbw = false, hasMap = false, alertAct = false, preAct = false, prePrev = false;
    uint16_t mapCnt = 0;
    uint8_t preStage = 0;
    uint32_t preRem = 0;
    String alertLbl, preLbl;

    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(250)) == pdTRUE) {
        st = self->leds_.state();
        hw = self->leds_.hardware();
        isRgbw = self->leds_.isRgbw();
        hasMap = self->leds_.hasMap3D();
        mapCnt = self->leds_.map3DCount();
        alertAct = self->leds_.isCelebrationActive();
        alertLbl = self->leds_.activeCelebrationLabel();
        preAct = self->leds_.isPregameActive();
        prePrev = self->leds_.isPregamePreview();
        preStage = self->leds_.pregameStage();
        preLbl = self->leds_.pregameLabel();
        preRem = self->leds_.pregameRemainingSec();
        xSemaphoreGive(self->ledMutex_);
    }

    JsonDocument doc;
    JsonObject rObj = doc["routine"].to<JsonObject>();
    rObj["name"] = st.name;
    JsonObject args = rObj["args"].to<JsonObject>();
    JsonArray cols = args["colors"].to<JsonArray>();
    for (uint8_t i = 0; i < st.colorCount; ++i) {
        JsonArray c = cols.add<JsonArray>();
        c.add(st.colors[i].r); c.add(st.colors[i].g); c.add(st.colors[i].b);
    }
    args["brightness"] = st.brightness;
    args["delay"] = st.delayMs;
    args["length"] = st.length;
    args["spacing"] = st.spacing;
    args["surround_spacing"] = st.surroundSpacing;
    args["spread"] = st.spread;
    args["reverse"] = st.reverse;

    JsonArray routines = doc["routines"].to<JsonArray>();
    for (size_t i = 0; i < ROUTINE_NAMES_COUNT; ++i) routines.add(ROUTINE_NAMES[i]);

    JsonObject colorsObj = doc["colors"].to<JsonObject>();
    for (size_t i = 0; i < NAMED_COLORS_COUNT; ++i) {
        JsonArray c = colorsObj[NAMED_COLORS[i].name].to<JsonArray>();
        c.add(NAMED_COLORS[i].rgb.r); c.add(NAMED_COLORS[i].rgb.g); c.add(NAMED_COLORS[i].rgb.b);
    }

    JsonObject themesObj = doc["themes"].to<JsonObject>();
    for (size_t i = 0; i < NAMED_THEMES_COUNT; ++i) {
        JsonArray t = themesObj[NAMED_THEMES[i].name].to<JsonArray>();
        for (size_t j = 0; j < NAMED_THEMES[i].count; ++j) {
            JsonArray c = t.add<JsonArray>();
            c.add(NAMED_THEMES[i].colors[j].r); c.add(NAMED_THEMES[i].colors[j].g); c.add(NAMED_THEMES[i].colors[j].b);
        }
    }

    JsonObject hwObj = doc["hardware"].to<JsonObject>();
    hwObj["num_pixels"] = hw.numPixels;
    hwObj["data_pin"] = hw.dataPin;
    hwObj["pixel_order"] = hw.pixelOrder;
    hwObj["is_rgbw"] = isRgbw;
    hwObj["top_light"] = hw.topLight;
    hwObj["clockwise"] = hw.clockwise;
    hwObj["has_map"] = hasMap;
    hwObj["map_count"] = mapCnt;

    const NetworkConfig& net = self->wifi_.config();
    JsonObject netObj = doc["network"].to<JsonObject>();
    netObj["ap_mode"] = self->wifi_.isApMode();
    netObj["connected"] = self->wifi_.isStaConnected();
    netObj["ssid"] = net.ssid;
    netObj["hostname"] = net.hostname;
    netObj["tz"] = net.tz;
    netObj["ip"] = self->wifi_.ipAddress();
    netObj["rssi"] = self->wifi_.rssi();
    netObj["time_synced"] = self->wifi_.isTimeSynced();
    netObj["local_time"] = self->wifi_.formattedLocalTime();

    JsonObject alertObj = doc["alert"].to<JsonObject>();
    alertObj["active"] = alertAct;
    alertObj["label"] = alertLbl;

    JsonObject preObj = doc["pregame"].to<JsonObject>();
    preObj["active"] = preAct;
    preObj["preview"] = prePrev;
    preObj["stage"] = preStage;
    preObj["label"] = preLbl;
    preObj["remaining_sec"] = preRem;

    auto writeGame = [](JsonObject obj, const TrackedGame& g) {
        obj["sport"] = g.sportKey;
        obj["label"] = g.sportLabel;
        obj["event_id"] = g.eventId;
        obj["short_name"] = g.shortName;
        obj["state"] = g.statusState;
        obj["detail"] = g.statusDetail;
        obj["opp_abbr"] = g.oppAbbr;
        obj["auburn_score"] = g.auburnScore;
        obj["opp_score"] = g.oppScore;
        obj["auburn_winner"] = g.auburnWinner;
        obj["poll_ok"] = g.lastPollOk;
        obj["error"] = g.lastError;
    };
    SportsConfig scfg = self->sports_.config();
    JsonObject spObj = doc["sports"].to<JsonObject>();
    spObj["basketball_enabled"] = scfg.basketballEnabled;
    spObj["football_enabled"] = scfg.footballEnabled;
    spObj["game_ambiance"] = scfg.gameAmbiance;
    spObj["pregame_enabled"] = scfg.pregameEnabled;
    spObj["pregame_minutes"] = scfg.pregameMinutes;
    spObj["live_poll_sec"] = scfg.livePollSec;
    writeGame(spObj["basketball"].to<JsonObject>(), self->sports_.basketballSnapshot());
    writeGame(spObj["football"].to<JsonObject>(), self->sports_.footballSnapshot());

    JsonObject fwObj = doc["firmware"].to<JsonObject>();
    fwObj["build"] = String(__DATE__) + " " + String(__TIME__);
    const esp_partition_t* running = esp_ota_get_running_partition();
    fwObj["partition"] = running ? running->label : "unknown";
    fwObj["uptime_sec"] = millis() / 1000UL;
    fwObj["free_heap"] = ESP.getFreeHeap();
    fwObj["https"] = true;

    String out;
    serializeJson(doc, out);
    return sendJson(req, "200 OK", out);
}

esp_err_t IlluminatiHttpsServer::onRoutine(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);
    String body;
    if (readBody(req, body, 4096) != ESP_OK) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Failed reading body\"}");
    }
    JsonDocument jreq;
    if (deserializeJson(jreq, body)) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Invalid JSON\"}");
    }

    RoutineState next;
    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(250)) == pdTRUE) {
        next = self->leds_.state();
        String name = jreq["name"] | next.name.c_str();
        name.toLowerCase();
        if (!LedEngine::isValidRoutine(name)) {
            xSemaphoreGive(self->ledMutex_);
            return sendJson(req, "400 Bad Request", "{\"error\":\"Unknown routine\"}");
        }
        if (jreq["apply_defaults"] | false) {
            LedEngine::applyRoutineDefaults(name, next);
        } else {
            next.name = name;
        }
        if (jreq["colors"].is<JsonArray>()) {
            JsonArray arr = jreq["colors"].as<JsonArray>();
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
        if (jreq["brightness"].is<int>())       next.brightness      = constrain(jreq["brightness"].as<int>(), 1, 100);
        if (jreq["delay"].is<int>())            next.delayMs         = constrain(jreq["delay"].as<int>(), 5, 2000);
        if (jreq["length"].is<int>())           next.length          = constrain(jreq["length"].as<int>(), 1, 100);
        if (jreq["spacing"].is<int>())          next.spacing         = constrain(jreq["spacing"].as<int>(), 0, 50);
        if (jreq["surround_spacing"].is<int>()) next.surroundSpacing = constrain(jreq["surround_spacing"].as<int>(), 0, 50);
        if (jreq["spread"].is<int>())           next.spread          = constrain(jreq["spread"].as<int>(), 0, 180);
        if (jreq["reverse"].is<bool>())         next.reverse         = jreq["reverse"].as<bool>();

        self->leds_.setRoutine(next, true);
        self->storage_.saveRoutine(self->leds_.state());
        next = self->leds_.state();
        xSemaphoreGive(self->ledMutex_);
    }

    JsonDocument doc;
    doc["name"] = next.name;
    JsonObject args = doc["args"].to<JsonObject>();
    JsonArray cols = args["colors"].to<JsonArray>();
    for (uint8_t i = 0; i < next.colorCount; ++i) {
        JsonArray c = cols.add<JsonArray>();
        c.add(next.colors[i].r); c.add(next.colors[i].g); c.add(next.colors[i].b);
    }
    args["brightness"] = next.brightness;
    args["delay"] = next.delayMs;
    args["length"] = next.length;
    args["spacing"] = next.spacing;
    args["surround_spacing"] = next.surroundSpacing;
    args["spread"] = next.spread;
    args["reverse"] = next.reverse;

    String out;
    serializeJson(doc, out);
    return sendJson(req, "200 OK", out);
}

esp_err_t IlluminatiHttpsServer::onMapGet(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);
    JsonDocument doc;

    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(250)) == pdTRUE) {
        doc["has_map"] = self->leds_.hasMap3D();
        doc["count"] = self->leds_.map3DCount();
        doc["num_pixels"] = self->leds_.hardware().numPixels;
        JsonArray pts = doc["points"].to<JsonArray>();
        const Pixel3D* p = self->leds_.map3DPoints();
        for (uint16_t i = 0; i < self->leds_.map3DCount(); ++i) {
            JsonArray row = pts.add<JsonArray>();
            row.add(p[i].x);
            row.add(p[i].y);
            row.add(p[i].z);
        }
        xSemaphoreGive(self->ledMutex_);
    }

    String out;
    serializeJson(doc, out);
    return sendJson(req, "200 OK", out);
}

esp_err_t IlluminatiHttpsServer::onMapSave(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);
    String body;
    if (readBody(req, body, 16384) != ESP_OK) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Body too large or read error\"}");
    }
    JsonDocument jreq;
    if (deserializeJson(jreq, body) || !jreq["points"].is<JsonArray>()) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Expected JSON {points: [[x,y,z],...]}\"}");
    }

    static Pixel3D parsed[MAX_PIXELS];
    uint16_t count = 0;
    for (JsonVariant v : jreq["points"].as<JsonArray>()) {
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
        return sendJson(req, "400 Bad Request", "{\"error\":\"No valid 3D points\"}");
    }

    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(500)) == pdTRUE) {
        self->storage_.saveMap3D(parsed, count);
        self->leds_.exitCalibration();
        self->leds_.setMap3D(parsed, count);
        xSemaphoreGive(self->ledMutex_);
    }
    self->sports_.setPaused(false);
    Serial.printf("[HTTPS/Map3D] Saved %u 3D pixel coordinates to flash\n", count);

    JsonDocument res;
    res["ok"] = true;
    res["count"] = count;
    String out;
    serializeJson(res, out);
    return sendJson(req, "200 OK", out);
}

esp_err_t IlluminatiHttpsServer::onMapClear(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);
    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(250)) == pdTRUE) {
        self->storage_.clearMap3D();
        self->leds_.clearMap3D();
        xSemaphoreGive(self->ledMutex_);
    }
    return sendJson(req, "200 OK", "{\"ok\":true}");
}

esp_err_t IlluminatiHttpsServer::onMapPixel(httpd_req_t* req) {
    auto* self = static_cast<IlluminatiHttpsServer*>(req->user_ctx);
    String body;
    if (readBody(req, body, 1024) != ESP_OK) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Read failed\"}");
    }
    JsonDocument jreq;
    if (deserializeJson(jreq, body)) {
        return sendJson(req, "400 Bad Request", "{\"error\":\"Invalid JSON\"}");
    }

    bool doExit = jreq["exit"] | false;
    int index = jreq["index"] | -1;
    uint8_t brightness = constrain(jreq["brightness"] | 85, 10, 100);

    // Pause ESPN TLS polls during active calibration so HTTPS has full RAM headroom
    self->sports_.setPaused(!doExit);

    if (xSemaphoreTake(self->ledMutex_, pdMS_TO_TICKS(250)) == pdTRUE) {
        if (doExit) {
            self->leds_.exitCalibration();
        } else {
            self->leds_.setCalibrationPixel(index, brightness);
        }
        xSemaphoreGive(self->ledMutex_);
    }

    JsonDocument res;
    res["ok"] = true;
    res["active"] = !doExit;
    res["index"] = index;
    String out;
    serializeJson(res, out);
    return sendJson(req, "200 OK", out);
}
