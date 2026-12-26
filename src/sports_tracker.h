#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "led_engine.h"
#include "schools.h"

struct SportsConfig {
    String schoolId = DEFAULT_SCHOOL_ID;
    bool basketballEnabled = true;
    bool footballEnabled = true;
    bool gameAmbiance = false;
    bool pregameEnabled = true;
    uint16_t pregameMinutes = 30;
    uint16_t livePollSec = DEFAULT_SPORTS_POLL_SEC;
};

struct TrackedGame {
    String sportKey;      // "basketball" or "football"
    String sportLabel;    // "<School> Basketball" or "<School> Football"
    String sportPath;     // ESPN path segment
    String confGroup;     // ESPN conference group ID
    String eventId;
    String shortName;
    String statusState;   // "pre", "in", "post", ""
    String statusDetail;
    String eventDateIso;
    String oppAbbr;
    int teamScore = -1;
    int oppScore = -1;
    bool teamWinner = false;
    bool hasBaseline = false;
    bool winCelebrated = false;
    bool lastPollOk = false;
    String lastError;
    uint32_t lastPollMs = 0;
    uint32_t postGameStartedMs = 0;
};

struct PendingSportsEvent {
    bool valid = false;
    String sportKey;
    int delta = 0;
    bool isWin = false;
    int teamScore = 0;
    int oppScore = 0;
    String oppAbbr;
};

class SportsTracker {
public:
    SportsTracker();

    void begin(const SportsConfig& cfg);
    void updateConfig(const SportsConfig& cfg);
    void requestImmediatePoll();
    void setPaused(bool paused) { paused_ = paused; }

    // Called from Core 1 main loop() to apply score celebrations & optional game-day ambiance
    void loop(LedEngine& leds);

    // Manually trigger a named celebration using the currently selected school
    bool triggerTestCelebration(LedEngine& leds, const String& preset);

    SportsConfig config() const;
    const SchoolInfo& school() const;
    TrackedGame basketballSnapshot() const;
    TrackedGame footballSnapshot() const;
    bool isAnyGameLive() const;

private:
    mutable SemaphoreHandle_t mutex_ = nullptr;
    SportsConfig cfg_;
    const SchoolInfo* school_ = nullptr;
    TrackedGame basketball_;
    TrackedGame football_;
    PendingSportsEvent pendingEvent_;
    volatile bool forcePoll_ = false;
    volatile bool paused_ = false;
    volatile bool schoolDirtyForLeds_ = true;

    bool ambianceActive_ = false;
    RoutineState preAmbianceRoutine_;

    String activePregameEventId_;
    String activePregameSport_;
    String activePregameName_;
    String tipoffCelebratedEventId_;

    void resetTrackedGamesForSchool(const SchoolInfo& sc);

    static void taskEntry(void* param);
    void taskLoop();

    void pollGame(TrackedGame& game, const SchoolInfo& sc, const String& polledSchoolId,
                  bool enabled, uint16_t livePollSec, uint16_t pregameMinutes, bool force);
    bool fetchConferenceScoreboard(const String& sportPath, const String& confGroup,
                                   const SchoolInfo& sc,
                                   bool& outFound, String& outEventId,
                                   String& outShortName, String& outDateIso,
                                   String& outState, String& outDetail,
                                   String& outOppAbbr, int& outTeamScore, int& outOppScore,
                                   bool& outTeamWinner, String& outErr);
    bool fetchTeamNextEvent(const String& sportPath, const SchoolInfo& sc,
                            String& outEventId,
                            String& outShortName, String& outDateIso,
                            String& outState, String& outDetail,
                            String& outOppAbbr, int& outTeamScore, int& outOppScore,
                            bool& outTeamWinner, String& outErr);
    bool fetchEventScoreboard(const String& sportPath, const String& eventId,
                              const SchoolInfo& sc,
                              String& outShortName, String& outDateIso,
                              String& outState, String& outDetail,
                              String& outOppAbbr, int& outTeamScore, int& outOppScore,
                              bool& outTeamWinner, String& outErr);

    uint32_t nextPollIntervalMs(const TrackedGame& game, uint16_t livePollSec, uint16_t pregameMinutes) const;
    static time_t parseIsoUtc(const String& iso);
    static void applyEventCelebration(LedEngine& leds, const SchoolInfo& sc, const PendingSportsEvent& ev);
};
