#pragma once

#include <Arduino.h>
#include "colors.h"

struct SchoolInfo {
    const char* id;          // Stable lowercase key, e.g. "auburn", "ohio_state"
    const char* name;        // Display name, e.g. "Auburn", "Ohio State"
    const char* mascot;      // e.g. "Tigers", "Buckeyes"
    const char* conference;  // "SEC", "ACC", "Big Ten", "Big 12", "Independent"
    const char* espnId;      // ESPN team ID (shared across MBB and CFB)
    const char* abbr;        // ESPN abbreviation, e.g. "AUB", "OSU"
    const char* mbbGroup;    // ESPN MBB conference group ID
    const char* cfbGroup;    // ESPN CFB conference group ID
    const char* rallyCry;    // Celebration rally cry, e.g. "War Eagle!"
    RGB primary;             // Primary LED color
    RGB secondary;           // Secondary LED color
};

extern const SchoolInfo SCHOOLS[];
extern const size_t SCHOOLS_COUNT;

const SchoolInfo& defaultSchool();
const SchoolInfo* lookupSchool(const String& id);  // Case-insensitive; nullptr if unknown
const SchoolInfo& findSchool(const String& id);    // Falls back to defaultSchool()

bool isNearWhite(RGB c);

// Celebration palette: {primary, white, secondary}, or {primary, secondary} when the
// secondary is already near-white. Returns the number of colors written.
uint8_t teamPalette(const SchoolInfo& sc, RGB out[3]);
