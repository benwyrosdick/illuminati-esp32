#include "sports_tracker.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

static const RGB PURE_WHITE = {255, 255, 255};

static bool isNearWhite(RGB c) {
    return c.r > 200 && c.g > 200 && c.b > 200;
}

// Buffered reader for ArduinoJson over WiFiClientSecure: avoids 1-byte virtual reads
// and properly waits across 16 KB TLS record boundaries instead of returning false EOF.
struct TlsReader {
    WiFiClient* client;
    uint8_t buf[512];
    size_t pos = 0;
    size_t len = 0;

    explicit TlsReader(WiFiClient* c) : client(c) {}

    bool refill() {
        pos = 0;
        len = 0;
        uint32_t start = millis();
        while (millis() - start < 6000) {
            int avail = client->available();
            if (avail > 0) {
                int n = client->read(buf, min<size_t>(sizeof(buf), static_cast<size_t>(avail)));
                if (n > 0) {
                    len = static_cast<size_t>(n);
                    return true;
                }
            }
            if (!client->connected()) {
                return false;
            }
            vTaskDelay(pdMS_TO_TICKS(2));
        }
        return false;
    }

    int read() {
        if (pos >= len && !refill()) return -1;
        return buf[pos++];
    }

    size_t readBytes(char* out, size_t maxLen) {
        size_t total = 0;
        while (total < maxLen) {
            if (pos >= len && !refill()) break;
            size_t take = min(maxLen - total, len - pos);
            memcpy(out + total, buf + pos, take);
            pos += take;
            total += take;
        }
        return total;
    }
};

SportsTracker::SportsTracker() {
    mutex_ = xSemaphoreCreateMutex();
    school_ = &defaultSchool();
    cfg_.schoolId = school_->id;
    resetTrackedGamesForSchool(*school_);
}

void SportsTracker::resetTrackedGamesForSchool(const SchoolInfo& sc) {
    basketball_ = TrackedGame{};
    basketball_.sportKey   = "basketball";
    basketball_.sportLabel = String(sc.name) + " Basketball";
    basketball_.sportPath  = "basketball/mens-college-basketball";
    basketball_.confGroup  = sc.mbbGroup;

    football_ = TrackedGame{};
    football_.sportKey     = "football";
    football_.sportLabel   = String(sc.name) + " Football";
    football_.sportPath    = "football/college-football";
    football_.confGroup    = sc.cfbGroup;

    pendingEvent_ = PendingSportsEvent{};
}

void SportsTracker::begin(const SportsConfig& cfg) {
    updateConfig(cfg);
    forcePoll_ = true;

    // Run HTTPS ESPN polling on Core 0 so Core 1 LED animations & WebServer never stutter
    xTaskCreatePinnedToCore(
        taskEntry,
        "SportsTracker",
        16384,
        this,
        1,
        nullptr,
        0
    );
}

void SportsTracker::updateConfig(const SportsConfig& cfg) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) == pdTRUE) {
        const SchoolInfo& nextSchool = findSchool(cfg.schoolId);
        bool changedSchool = (school_ != &nextSchool);

        cfg_ = cfg;
        cfg_.schoolId = nextSchool.id;
        cfg_.livePollSec = constrain(cfg_.livePollSec, 5, 60);
        cfg_.pregameMinutes = constrain(cfg_.pregameMinutes, 5, 60);

        if (changedSchool) {
            school_ = &nextSchool;
            resetTrackedGamesForSchool(nextSchool);
            schoolDirtyForLeds_ = true;
            Serial.printf("[Sports] Switched tracked school -> %s (%s, ESPN #%s)\n",
                          nextSchool.name, nextSchool.abbr, nextSchool.espnId);
        }
        xSemaphoreGive(mutex_);
    }
    forcePoll_ = true;
}

void SportsTracker::requestImmediatePoll() {
    forcePoll_ = true;
}

SportsConfig SportsTracker::config() const {
    SportsConfig copy;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        copy = cfg_;
        xSemaphoreGive(mutex_);
    }
    return copy;
}

const SchoolInfo& SportsTracker::school() const {
    const SchoolInfo* sc = &defaultSchool();
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        if (school_) sc = school_;
        xSemaphoreGive(mutex_);
    }
    return *sc;
}

TrackedGame SportsTracker::basketballSnapshot() const {
    TrackedGame copy;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        copy = basketball_;
        xSemaphoreGive(mutex_);
    }
    return copy;
}

TrackedGame SportsTracker::footballSnapshot() const {
    TrackedGame copy;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        copy = football_;
        xSemaphoreGive(mutex_);
    }
    return copy;
}

bool SportsTracker::isAnyGameLive() const {
    bool live = false;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(100)) == pdTRUE) {
        live = (cfg_.basketballEnabled && basketball_.statusState == "in") ||
               (cfg_.footballEnabled && football_.statusState == "in");
        xSemaphoreGive(mutex_);
    }
    return live;
}

void SportsTracker::taskEntry(void* param) {
    static_cast<SportsTracker*>(param)->taskLoop();
}

void SportsTracker::taskLoop() {
    // Brief startup delay so Wi-Fi & mDNS finish coming up first
    vTaskDelay(pdMS_TO_TICKS(3500));

    while (true) {
        if (WiFi.status() == WL_CONNECTED && !paused_) {
            SportsConfig cfg = config();
            const SchoolInfo& sc = school();
            String polledSchoolId = sc.id;
            bool force = forcePoll_;
            if (force) forcePoll_ = false;

            if (cfg.basketballEnabled) {
                TrackedGame local = basketballSnapshot();
                pollGame(local, sc, polledSchoolId, true, cfg.livePollSec, cfg.pregameMinutes, force);
            }
            if (cfg.footballEnabled) {
                TrackedGame local = footballSnapshot();
                pollGame(local, sc, polledSchoolId, true, cfg.livePollSec, cfg.pregameMinutes, force);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

time_t SportsTracker::parseIsoUtc(const String& iso) {
    // Format: "2026-12-19T21:00Z" or "2026-12-19T21:00:00Z"
    if (iso.length() < 16) return 0;
    int yr = iso.substring(0, 4).toInt();
    int mo = iso.substring(5, 7).toInt();
    int dy = iso.substring(8, 10).toInt();
    int hr = iso.substring(11, 13).toInt();
    int mn = iso.substring(14, 16).toInt();
    if (yr < 2020 || mo < 1 || mo > 12 || dy < 1 || dy > 31) return 0;

    // Howard Hinnant's days-from-civil algorithm (UTC epoch without TZ side effects)
    int y = yr - (mo <= 2 ? 1 : 0);
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dy - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    int64_t days = static_cast<int64_t>(era) * 146097 + doe - 719468;
    return static_cast<time_t>(days * 86400LL + hr * 3600LL + mn * 60LL);
}

uint32_t SportsTracker::nextPollIntervalMs(const TrackedGame& game, uint16_t livePollSec, uint16_t pregameMinutes) const {
    if (!game.lastPollOk) {
        return 30000;  // Retry after 30s on network glitch
    }
    if (game.statusState == "in") {
        return static_cast<uint32_t>(livePollSec) * 1000UL;
    }
    if (game.statusState == "pre") {
        time_t now = time(nullptr);
        time_t startUtc = parseIsoUtc(game.eventDateIso);
        if (now > 1700000000 && startUtc > 0) {
            int64_t secsUntilStart = static_cast<int64_t>(startUtc) - static_cast<int64_t>(now);
            int64_t preWindow = max<int64_t>(1200, static_cast<int64_t>(pregameMinutes) * 60);
            if (secsUntilStart <= preWindow) {
                return SPORTS_PREGAME_POLL_MS;
            }
            return SPORTS_IDLE_POLL_MS;
        }
        return 60000;
    }
    // "post" or empty
    return SPORTS_IDLE_POLL_MS;
}

static int parseScoreVariant(JsonVariant v) {
    if (v.is<JsonObject>()) {
        return v["value"] | -1;
    }
    if (v.is<const char*>()) {
        const char* s = v.as<const char*>();
        if (s && s[0] != '\0') return atoi(s);
    }
    if (v.is<int>()) {
        return v.as<int>();
    }
    return -1;
}

static void extractCompetitionFields(JsonObject comp, const SchoolInfo& sc,
                                     String& outState, String& outDetail,
                                     String& outOppAbbr, int& outTeamScore,
                                     int& outOppScore, bool& outTeamWinner) {
    outState = comp["status"]["type"]["state"] | "";
    outDetail = comp["status"]["type"]["shortDetail"] | "";
    outOppAbbr = "";
    outTeamScore = -1;
    outOppScore = -1;
    outTeamWinner = false;

    JsonArray competitors = comp["competitors"].as<JsonArray>();
    for (JsonObject c : competitors) {
        String id = c["id"] | "";
        String abbr = c["team"]["abbreviation"] | "";
        int scVal = parseScoreVariant(c["score"]);
        bool win = c["winner"] | false;
        if (id == sc.espnId || abbr == sc.abbr) {
            outTeamScore = scVal;
            outTeamWinner = win;
        } else {
            outOppAbbr = abbr;
            outOppScore = scVal;
        }
    }
}

bool SportsTracker::fetchConferenceScoreboard(const String& sportPath, const String& confGroup,
                                              const SchoolInfo& sc,
                                              bool& outFound, String& outEventId,
                                              String& outShortName, String& outDateIso,
                                              String& outState, String& outDetail,
                                              String& outOppAbbr, int& outTeamScore, int& outOppScore,
                                              bool& outTeamWinner, String& outErr) {
    outFound = false;
    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(8);

    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(10000);
    String url = "https://site.api.espn.com/apis/site/v2/sports/" + sportPath + "/scoreboard?groups=" + confGroup;

    if (!http.begin(client, url)) {
        outErr = "HTTP begin failed";
        return false;
    }
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        outErr = "HTTP " + String(code);
        http.end();
        return false;
    }

    JsonDocument filter;
    JsonObject evF = filter["events"][0].to<JsonObject>();
    evF["id"] = true;
    evF["shortName"] = true;
    evF["date"] = true;
    JsonObject compF = evF["competitions"][0].to<JsonObject>();
    compF["status"]["type"]["state"] = true;
    compF["status"]["type"]["shortDetail"] = true;
    JsonObject cF = compF["competitors"][0].to<JsonObject>();
    cF["id"] = true;
    cF["team"]["abbreviation"] = true;
    cF["score"] = true;
    cF["winner"] = true;

    JsonDocument doc;
    TlsReader reader(http.getStreamPtr());
    DeserializationError derr = deserializeJson(
        doc, reader,
        DeserializationOption::Filter(filter),
        DeserializationOption::NestingLimit(24));
    http.end();

    if (derr) {
        outErr = String("JSON: ") + derr.c_str();
        return false;
    }

    // Prioritize any LIVE ("in") game for the school, then "pre", then "post"
    int bestRank = -1;
    JsonArray events = doc["events"].as<JsonArray>();
    for (JsonObject ev : events) {
        JsonObject comp = ev["competitions"][0];
        bool hasTeam = false;
        JsonArray comps = comp["competitors"].as<JsonArray>();
        for (JsonObject c : comps) {
            String cid = c["id"] | "";
            String abbr = c["team"]["abbreviation"] | "";
            if (cid == sc.espnId || abbr == sc.abbr) {
                hasTeam = true;
                break;
            }
        }
        if (!hasTeam) continue;

        String st = comp["status"]["type"]["state"] | "";
        int rank = (st == "in") ? 3 : ((st == "pre") ? 2 : 1);
        if (rank > bestRank) {
            bestRank = rank;
            outFound = true;
            outEventId   = ev["id"] | "";
            outShortName = ev["shortName"] | "";
            outDateIso   = ev["date"] | "";
            extractCompetitionFields(comp, sc, outState, outDetail, outOppAbbr, outTeamScore, outOppScore, outTeamWinner);
        }
    }
    return true;
}

bool SportsTracker::fetchTeamNextEvent(const String& sportPath, const SchoolInfo& sc,
                                       String& outEventId,
                                       String& outShortName, String& outDateIso,
                                       String& outState, String& outDetail,
                                       String& outOppAbbr, int& outTeamScore, int& outOppScore,
                                       bool& outTeamWinner, String& outErr) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(8);

    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(8000);
    String url = "https://site.api.espn.com/apis/site/v2/sports/" + sportPath + "/teams/" + sc.espnId;

    if (!http.begin(client, url)) {
        outErr = "HTTP begin failed";
        return false;
    }
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        outErr = "HTTP " + String(code);
        http.end();
        return false;
    }

    JsonDocument filter;
    JsonObject evF = filter["team"]["nextEvent"][0].to<JsonObject>();
    evF["id"] = true;
    evF["shortName"] = true;
    evF["date"] = true;
    JsonObject compF = evF["competitions"][0].to<JsonObject>();
    compF["status"]["type"]["state"] = true;
    compF["status"]["type"]["shortDetail"] = true;
    JsonObject cF = compF["competitors"][0].to<JsonObject>();
    cF["id"] = true;
    cF["team"]["abbreviation"] = true;
    cF["score"] = true;
    cF["winner"] = true;

    JsonDocument doc;
    TlsReader reader(http.getStreamPtr());
    DeserializationError derr = deserializeJson(
        doc, reader,
        DeserializationOption::Filter(filter),
        DeserializationOption::NestingLimit(24));
    http.end();

    if (derr) {
        outErr = String("JSON: ") + derr.c_str();
        return false;
    }

    JsonArray nextEvents = doc["team"]["nextEvent"].as<JsonArray>();
    if (nextEvents.size() == 0) {
        outEventId = "";
        outShortName = "No upcoming game";
        outDateIso = "";
        outState = "";
        outDetail = "Offseason / TBD";
        outOppAbbr = "";
        outTeamScore = -1;
        outOppScore = -1;
        outTeamWinner = false;
        return true;
    }

    JsonObject ev = nextEvents[0];
    outEventId   = ev["id"] | "";
    outShortName = ev["shortName"] | "";
    outDateIso   = ev["date"] | "";

    JsonObject comp = ev["competitions"][0];
    extractCompetitionFields(comp, sc, outState, outDetail, outOppAbbr, outTeamScore, outOppScore, outTeamWinner);
    return true;
}

bool SportsTracker::fetchEventScoreboard(const String& sportPath, const String& eventId,
                                         const SchoolInfo& sc,
                                         String& outShortName, String& outDateIso,
                                         String& outState, String& outDetail,
                                         String& outOppAbbr, int& outTeamScore, int& outOppScore,
                                         bool& outTeamWinner, String& outErr) {
    WiFiClientSecure client;
    client.setInsecure();
    client.setHandshakeTimeout(8);

    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(8000);
    String url = "https://site.api.espn.com/apis/site/v2/sports/" + sportPath + "/scoreboard/" + eventId;

    if (!http.begin(client, url)) {
        outErr = "HTTP begin failed";
        return false;
    }
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        outErr = "HTTP " + String(code);
        http.end();
        return false;
    }

    JsonDocument filter;
    filter["id"] = true;
    filter["shortName"] = true;
    filter["date"] = true;
    JsonObject compF = filter["competitions"][0].to<JsonObject>();
    compF["status"]["type"]["state"] = true;
    compF["status"]["type"]["shortDetail"] = true;
    JsonObject cF = compF["competitors"][0].to<JsonObject>();
    cF["id"] = true;
    cF["team"]["abbreviation"] = true;
    cF["score"] = true;
    cF["winner"] = true;

    JsonDocument doc;
    TlsReader reader(http.getStreamPtr());
    DeserializationError derr = deserializeJson(
        doc, reader,
        DeserializationOption::Filter(filter),
        DeserializationOption::NestingLimit(24));
    http.end();

    if (derr) {
        outErr = String("JSON: ") + derr.c_str();
        return false;
    }

    outShortName = doc["shortName"] | "";
    outDateIso   = doc["date"] | "";
    JsonObject comp = doc["competitions"][0];
    extractCompetitionFields(comp, sc, outState, outDetail, outOppAbbr, outTeamScore, outOppScore, outTeamWinner);
    return true;
}

void SportsTracker::pollGame(TrackedGame& game, const SchoolInfo& sc, const String& polledSchoolId,
                             bool enabled, uint16_t livePollSec, uint16_t pregameMinutes, bool force) {
    if (!enabled) return;
    uint32_t now = millis();
    uint32_t interval = nextPollIntervalMs(game, livePollSec, pregameMinutes);
    if (!force && game.lastPollMs != 0 && (now - game.lastPollMs) < interval) {
        return;
    }

    // Decide whether to poll the tracked event directly (live or recent post-game)
    // or discover the school's next event via conference scoreboard + /teams/<id>
    bool trackExistingEvent = false;
    if (game.eventId.length() > 0) {
        if (game.statusState == "in") {
            trackExistingEvent = true;
        } else if (game.statusState == "post") {
            if (game.postGameStartedMs == 0 || (now - game.postGameStartedMs) < SPORTS_POSTGAME_HOLD_MS) {
                trackExistingEvent = true;
            }
        } else if (game.statusState == "pre") {
            time_t utcNow = time(nullptr);
            time_t startUtc = parseIsoUtc(game.eventDateIso);
            if (utcNow > 1700000000 && startUtc > 0 && (startUtc - utcNow) <= 1800) {
                trackExistingEvent = true;
            }
        }
    }

    String newEventId = game.eventId;
    String shortName, dateIso, state, detail, oppAbbr, err;
    int teamScore = -1, oppScore = -1;
    bool teamWinner = false;
    bool ok = false;

    if (trackExistingEvent) {
        ok = fetchEventScoreboard(game.sportPath, game.eventId, sc,
                                  shortName, dateIso, state, detail,
                                  oppAbbr, teamScore, oppScore, teamWinner, err);
    } else {
        // First check today's conference scoreboard so in-progress games are ALWAYS found
        // (ESPN's /teams/<id> endpoint drops games from nextEvent as soon as they tip off!)
        bool foundInScoreboard = false;
        ok = fetchConferenceScoreboard(game.sportPath, game.confGroup, sc, foundInScoreboard,
                                       newEventId, shortName, dateIso, state, detail,
                                       oppAbbr, teamScore, oppScore, teamWinner, err);
        if (!ok || !foundInScoreboard) {
            ok = fetchTeamNextEvent(game.sportPath, sc, newEventId,
                                    shortName, dateIso, state, detail,
                                    oppAbbr, teamScore, oppScore, teamWinner, err);
        }
    }

    PendingSportsEvent triggered;

    if (ok) {
        bool sameEvent = (game.eventId.length() > 0 && game.eventId == newEventId);
        int prevTeamScore = sameEvent ? game.teamScore : -1;
        String prevState = sameEvent ? game.statusState : "";
        bool hadBaseline = sameEvent ? game.hasBaseline : false;

        if (!sameEvent) {
            game.winCelebrated = false;
            game.postGameStartedMs = 0;
        }

        // Detect live score increase!
        if (hadBaseline && (state == "in" || state == "post") && teamScore > prevTeamScore && prevTeamScore >= 0) {
            triggered.valid = true;
            triggered.sportKey = game.sportKey;
            triggered.delta = teamScore - prevTeamScore;
            triggered.isWin = false;
            triggered.teamScore = teamScore;
            triggered.oppScore = max(0, oppScore);
            triggered.oppAbbr = oppAbbr;
            Serial.printf("[Sports] %s SCORE! %s +%d -> %d-%d vs %s\n",
                          game.sportLabel.c_str(), sc.abbr, triggered.delta,
                          teamScore, oppScore, oppAbbr.c_str());
        }

        // Detect victory transition (in -> post)!
        if (sameEvent && prevState == "in" && state == "post" && !game.winCelebrated) {
            game.postGameStartedMs = now;
            if (teamWinner || (teamScore > oppScore && teamScore > 0)) {
                game.winCelebrated = true;
                triggered.valid = true;
                triggered.sportKey = game.sportKey;
                triggered.delta = 0;
                triggered.isWin = true;
                triggered.teamScore = teamScore;
                triggered.oppScore = max(0, oppScore);
                triggered.oppAbbr = oppAbbr;
                Serial.printf("[Sports] %s VICTORY! %s %d-%d vs %s\n",
                              game.sportLabel.c_str(), sc.rallyCry, teamScore, oppScore, oppAbbr.c_str());
            }
        }

        game.eventId = newEventId;
        game.shortName = shortName;
        game.eventDateIso = dateIso;
        game.statusState = state;
        game.statusDetail = detail;
        game.oppAbbr = oppAbbr;
        game.teamScore = teamScore;
        game.oppScore = oppScore;
        game.teamWinner = teamWinner;
        game.hasBaseline = true;
        game.lastPollOk = true;
        game.lastError = "";
        game.lastPollMs = now;

        Serial.printf("[Sports] %s: %s (%s) %d-%d\n",
                      game.sportLabel.c_str(), game.shortName.c_str(),
                      game.statusDetail.c_str(), game.teamScore, game.oppScore);
    } else {
        game.lastPollOk = false;
        game.lastError = err;
        game.lastPollMs = now;
        Serial.printf("[Sports] %s poll error: %s\n", game.sportLabel.c_str(), err.c_str());
    }

    // Commit updated snapshot + any triggered event atomically (discard if school changed mid-poll)
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) == pdTRUE) {
        if (cfg_.schoolId == polledSchoolId) {
            if (game.sportKey == "basketball") {
                basketball_ = game;
            } else {
                football_ = game;
            }
            if (triggered.valid) {
                pendingEvent_ = triggered;
            }
        }
        xSemaphoreGive(mutex_);
    }
}

void SportsTracker::applyEventCelebration(LedEngine& leds, const SchoolInfo& sc, const PendingSportsEvent& ev) {
    const RGB twoCols[]   = {sc.primary, sc.secondary};
    const RGB threeCols[] = {sc.primary, PURE_WHITE, sc.secondary};
    const bool secWhite   = isNearWhite(sc.secondary);
    const RGB* bigCols    = secWhite ? twoCols : threeCols;
    const uint8_t bigCnt  = secWhite ? 2 : 3;

    if (ev.isWin) {
        String cry = sc.rallyCry;
        cry.toUpperCase();
        String label = cry + " VICTORY! (" + String(ev.teamScore) + "-" + String(ev.oppScore) + ")";
        leds.triggerCelebration(label, "twinkle", bigCols, bigCnt,
                                3500, 80, 45000, 60, 3, 0, 90);
        return;
    }

    if (ev.sportKey == "basketball") {
        if (ev.delta >= 3) {
            String label = String(sc.name) + " 3-POINTER! (+" + String(ev.delta) + ")";
            leds.triggerCelebration(label, "trails", bigCols, bigCnt,
                                    2200, 85, 14000, 45, 14, 0, 85);
        } else if (ev.delta == 2) {
            String label = String(sc.name) + " Bucket! (+2)";
            leds.triggerCelebration(label, "chase", twoCols, 2,
                                    1400, 120, 10000, 70, 4, 2, 80);
        } else {
            String label = String(sc.name) + " Free Throw! (+1)";
            leds.triggerCelebration(label, "chase", twoCols, 2,
                                    900, 150, 6500, 90, 3, 2, 75);
        }
    } else {
        // Football
        if (ev.delta >= 6) {
            String upperName = sc.name;
            upperName.toUpperCase();
            String label = "TOUCHDOWN " + upperName + "! (+" + String(ev.delta) + ")";
            leds.triggerCelebration(label, "trails", bigCols, bigCnt,
                                    3000, 80, 20000, 40, 16, 0, 90);
        } else if (ev.delta >= 3) {
            String label = String(sc.name) + " Field Goal! (+3)";
            leds.triggerCelebration(label, "chase", bigCols, bigCnt,
                                    1800, 110, 12000, 60, 4, 2, 85);
        } else if (ev.delta == 2) {
            String label = String(sc.name) + " +2! (2-Pt / Safety)";
            leds.triggerCelebration(label, "chase", twoCols, 2,
                                    1500, 120, 10000, 65, 4, 2, 80);
        } else {
            String label = String(sc.name) + " Extra Point! (+1)";
            leds.triggerCelebration(label, "chase", twoCols, 2,
                                    900, 150, 6000, 90, 3, 2, 75);
        }
    }
}

bool SportsTracker::triggerTestCelebration(LedEngine& leds, const String& preset) {
    const SchoolInfo& sc = school();
    leds.setTeamTheme(sc.primary, sc.secondary, sc.rallyCry);

    if (preset == "pregame") {
        leds.startPregamePreview(20000);
        return true;
    }

    PendingSportsEvent ev;
    ev.valid = true;
    ev.teamScore = 78;
    ev.oppScore = 72;
    ev.oppAbbr = "OPP";

    if (preset == "mbb_1") {
        ev.sportKey = "basketball"; ev.delta = 1;
    } else if (preset == "mbb_2") {
        ev.sportKey = "basketball"; ev.delta = 2;
    } else if (preset == "mbb_3") {
        ev.sportKey = "basketball"; ev.delta = 3;
    } else if (preset == "cfb_1") {
        ev.sportKey = "football"; ev.delta = 1;
    } else if (preset == "cfb_2") {
        ev.sportKey = "football"; ev.delta = 2;
    } else if (preset == "cfb_3") {
        ev.sportKey = "football"; ev.delta = 3;
    } else if (preset == "cfb_td") {
        ev.sportKey = "football"; ev.delta = 6;
    } else if (preset == "win") {
        ev.sportKey = "basketball"; ev.isWin = true;
    } else {
        return false;
    }
    applyEventCelebration(leds, sc, ev);
    return true;
}

void SportsTracker::loop(LedEngine& leds) {
    PendingSportsEvent ev;
    SportsConfig cfgCopy;
    TrackedGame mbbCopy;
    TrackedGame cfbCopy;
    const SchoolInfo* scPtr = &defaultSchool();
    bool gotSnap = false;
    bool schoolChanged = false;

    if (xSemaphoreTake(mutex_, 0) == pdTRUE) {
        if (pendingEvent_.valid) {
            ev = pendingEvent_;
            pendingEvent_.valid = false;
        }
        cfgCopy = cfg_;
        if (school_) scPtr = school_;
        mbbCopy = basketball_;
        cfbCopy = football_;
        if (schoolDirtyForLeds_) {
            schoolChanged = true;
            schoolDirtyForLeds_ = false;
        }
        gotSnap = true;
        xSemaphoreGive(mutex_);
    }

    if (!gotSnap) return;

    const SchoolInfo& sc = *scPtr;

    if (schoolChanged) {
        leds.setTeamTheme(sc.primary, sc.secondary, sc.rallyCry);
        activePregameEventId_ = "";
        activePregameSport_ = "";
        activePregameName_ = "";
        tipoffCelebratedEventId_ = "";
        leds.setPregameState(false, 0.0f, "", 0);
        if (ambianceActive_) {
            leds.setRoutine(preAmbianceRoutine_, false, true);
            ambianceActive_ = false;
        }
    }

    bool anyLive = (cfgCopy.basketballEnabled && mbbCopy.statusState == "in") ||
                   (cfgCopy.footballEnabled && cfbCopy.statusState == "in");
    bool wantAmbiance = cfgCopy.gameAmbiance && anyLive;

    // 4-Stage Pre-Game Countdown check (requires NTP UTC time sync)
    bool pregameMatched = false;
    time_t nowUtc = time(nullptr);
    if (cfgCopy.pregameEnabled && !anyLive && nowUtc > 1700000000) {
        int64_t windowSec = static_cast<int64_t>(constrain(cfgCopy.pregameMinutes, 5, 60)) * 60LL;
        const TrackedGame* bestGame = nullptr;
        int64_t bestSecs = windowSec + 1;

        auto consider = [&](const TrackedGame& g, bool en) {
            if (!en || g.statusState != "pre" || g.eventDateIso.length() == 0) return;
            time_t startUtc = parseIsoUtc(g.eventDateIso);
            if (startUtc <= 0) return;
            int64_t secsUntil = static_cast<int64_t>(startUtc) - static_cast<int64_t>(nowUtc);
            if (secsUntil > 0 && secsUntil <= windowSec && secsUntil < bestSecs) {
                bestSecs = secsUntil;
                bestGame = &g;
            }
        };
        consider(mbbCopy, cfgCopy.basketballEnabled);
        consider(cfbCopy, cfgCopy.footballEnabled);

        if (bestGame != nullptr) {
            pregameMatched = true;
            float progress = 1.0f - static_cast<float>(bestSecs) / static_cast<float>(windowSec);
            activePregameEventId_ = bestGame->eventId;
            activePregameSport_ = bestGame->sportKey;
            activePregameName_ = bestGame->shortName;
            leds.setPregameState(true, progress, bestGame->shortName, static_cast<uint32_t>(bestSecs));
        }
    }

    if (!pregameMatched) {
        leds.setPregameState(false, 0.0f, "", 0);
        // If we were actively counting down and reached tipoff/kickoff (or game went live!), fire celebration!
        if (activePregameEventId_.length() > 0) {
            bool shouldCelebrateTipoff = cfgCopy.pregameEnabled &&
                                         (tipoffCelebratedEventId_ != activePregameEventId_);
            if (shouldCelebrateTipoff) {
                // Only celebrate if time has reached/passed start or game is now live
                const TrackedGame& g = (activePregameSport_ == "basketball") ? mbbCopy : cfbCopy;
                time_t startUtc = parseIsoUtc(g.eventDateIso);
                bool reachedStart = (g.statusState == "in") ||
                                    (nowUtc > 1700000000 && startUtc > 0 && nowUtc >= startUtc && (nowUtc - startUtc) <= 180);
                if (reachedStart) {
                    tipoffCelebratedEventId_ = activePregameEventId_;
                    const RGB tipColors3[] = {sc.primary, PURE_WHITE, sc.secondary};
                    const RGB tipColors2[] = {sc.primary, sc.secondary};
                    bool secWhite = isNearWhite(sc.secondary);
                    String prefix = (activePregameSport_ == "basketball") ? "TIPOFF! " : "KICKOFF! ";
                    leds.triggerCelebration(prefix + activePregameName_, "trails",
                                            secWhite ? tipColors2 : tipColors3,
                                            secWhite ? 2 : 3,
                                            2500, 85, 14000, 45, 14, 0, 85);
                }
            }
            activePregameEventId_ = "";
            activePregameSport_ = "";
            activePregameName_ = "";
        }
    }

    // Manage optional live Game-Day Ambiance cleanly (preserveAlert=true so Tipoff/Score flashes aren't cancelled!)
    if (wantAmbiance && !ambianceActive_) {
        preAmbianceRoutine_ = leds.state();
        RoutineState teamAmb;
        LedEngine::applyRoutineDefaults("fade", teamAmb);
        teamAmb.brightness = max<uint8_t>(preAmbianceRoutine_.brightness, 45);
        teamAmb.delayMs = 120;
        teamAmb.length = 40;
        teamAmb.colorCount = 2;
        teamAmb.colors[0] = sc.primary;
        teamAmb.colors[1] = sc.secondary;
        leds.setRoutine(teamAmb, false, true);
        ambianceActive_ = true;
        Serial.printf("[Sports] %s game-day ambiance activated\n", sc.name);
    } else if (!wantAmbiance && ambianceActive_) {
        leds.setRoutine(preAmbianceRoutine_, false, true);
        ambianceActive_ = false;
        Serial.println("[Sports] Game-day ambiance ended; restored previous routine");
    }

    if (ev.valid) {
        applyEventCelebration(leds, sc, ev);
    }
}
