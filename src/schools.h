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
const SchoolInfo& findSchool(const String& id);
bool isValidSchoolId(const String& id);
