#include "schools.h"

// Predefined Division I schools with ESPN team IDs, conference group IDs,
// and LED-tuned primary/secondary colors. Auburn is index 0 (the default).
const SchoolInfo SCHOOLS[] = {
    // ── SEC (MBB group 23, CFB group 8) ──────────────────────────────────
    {"auburn",            "Auburn",            "Tigers",         "SEC",         "2",    "AUB",  "23", "8",  "War Eagle!",        {229, 96,  0},   {11,  35,  128}},
    {"alabama",           "Alabama",           "Crimson Tide",   "SEC",         "333",  "ALA",  "23", "8",  "Roll Tide!",        {185, 15,  38},  {255, 255, 255}},
    {"arkansas",          "Arkansas",          "Razorbacks",     "SEC",         "8",    "ARK",  "23", "8",  "Woo Pig!",          {195, 20,  45},  {255, 255, 255}},
    {"florida",           "Florida",           "Gators",         "SEC",         "57",   "FLA",  "23", "8",  "Go Gators!",        {250, 70,  15},  {0,   45,  210}},
    {"georgia",           "Georgia",           "Bulldogs",       "SEC",         "61",   "UGA",  "23", "8",  "Go Dawgs!",         {215, 10,  35},  {255, 255, 255}},
    {"kentucky",          "Kentucky",          "Wildcats",       "SEC",         "96",   "UK",   "23", "8",  "Go Big Blue!",      {0,   58,  220}, {255, 255, 255}},
    {"lsu",               "LSU",               "Tigers",         "SEC",         "99",   "LSU",  "23", "8",  "Geaux Tigers!",     {115, 25,  195}, {255, 205, 0}},
    {"mississippi_state", "Mississippi State", "Bulldogs",       "SEC",         "344",  "MSST", "23", "8",  "Hail State!",       {135, 18,  42},  {255, 255, 255}},
    {"missouri",          "Missouri",          "Tigers",         "SEC",         "142",  "MIZ",  "23", "8",  "M-I-Z!",            {250, 185, 15},  {255, 255, 255}},
    {"oklahoma",          "Oklahoma",          "Sooners",        "SEC",         "201",  "OU",   "23", "8",  "Boomer Sooner!",    {175, 0,   20},  {255, 240, 210}},
    {"ole_miss",          "Ole Miss",          "Rebels",         "SEC",         "145",  "MISS", "23", "8",  "Hotty Toddy!",      {220, 18,  40},  {15,  45,  150}},
    {"south_carolina",    "South Carolina",    "Gamecocks",      "SEC",         "2579", "SC",   "23", "8",  "Go Cocks!",         {165, 0,   28},  {255, 255, 255}},
    {"tennessee",         "Tennessee",         "Volunteers",     "SEC",         "2633", "TENN", "23", "8",  "Rocky Top!",        {255, 115, 0},   {255, 255, 255}},
    {"texas",             "Texas",             "Longhorns",      "SEC",         "251",  "TEX",  "23", "8",  "Hook 'Em!",         {215, 82,  0},   {255, 255, 255}},
    {"texas_am",          "Texas A&M",         "Aggies",         "SEC",         "245",  "TA&M", "23", "8",  "Gig 'Em!",          {135, 0,   28},  {255, 255, 255}},
    {"vanderbilt",        "Vanderbilt",        "Commodores",     "SEC",         "238",  "VAN",  "23", "8",  "Anchor Down!",      {230, 180, 65},  {255, 255, 255}},

    // ── ACC (MBB group 2, CFB group 1) ───────────────────────────────────
    {"clemson",           "Clemson",           "Tigers",         "ACC",         "228",  "CLEM", "2",  "1",  "Go Tigers!",        {245, 95,  0},   {105, 35,  175}},
    {"duke",              "Duke",              "Blue Devils",    "ACC",         "150",  "DUKE", "2",  "1",  "Go Duke!",          {0,   65,  215}, {255, 255, 255}},
    {"florida_state",     "Florida State",     "Seminoles",      "ACC",         "52",   "FSU",  "2",  "1",  "Go Noles!",         {160, 28,  58},  {235, 190, 85}},
    {"georgia_tech",      "Georgia Tech",      "Yellow Jackets", "ACC",         "59",   "GT",   "2",  "1",  "Go Jackets!",       {220, 180, 65},  {12,  38,  125}},
    {"louisville",        "Louisville",        "Cardinals",      "ACC",         "97",   "LOU",  "2",  "1",  "Go Cards!",         {225, 12,  32},  {255, 255, 255}},
    {"miami",             "Miami",             "Hurricanes",     "ACC",         "2390", "MIA",  "2",  "1",  "Go Canes!",         {245, 95,  15},  {0,   145, 70}},
    {"north_carolina",    "North Carolina",    "Tar Heels",      "ACC",         "153",  "UNC",  "2",  "1",  "Go Heels!",         {95,  175, 245}, {255, 255, 255}},
    {"nc_state",          "NC State",          "Wolfpack",       "ACC",         "152",  "NCSU", "2",  "1",  "Go Pack!",          {225, 0,   18},  {255, 255, 255}},
    {"virginia",          "Virginia",          "Cavaliers",      "ACC",         "258",  "UVA",  "2",  "1",  "Wahoowa!",          {250, 78,  18},  {20,  45,  135}},

    // ── Big Ten (MBB group 7, CFB group 5) ───────────────────────────────
    {"michigan",          "Michigan",          "Wolverines",     "Big Ten",     "130",  "MICH", "7",  "5",  "Go Blue!",          {255, 200, 0},   {0,   45,  150}},
    {"ohio_state",        "Ohio State",        "Buckeyes",       "Big Ten",     "194",  "OSU",  "7",  "5",  "Go Bucks!",         {215, 15,  35},  {210, 220, 232}},
    {"oregon",            "Oregon",            "Ducks",          "Big Ten",     "2483", "ORE",  "7",  "5",  "Go Ducks!",         {0,   175, 65},  {255, 235, 0}},
    {"penn_state",        "Penn State",        "Nittany Lions",  "Big Ten",     "213",  "PSU",  "7",  "5",  "We Are!",           {12,  45,  160}, {255, 255, 255}},
    {"indiana",           "Indiana",           "Hoosiers",       "Big Ten",     "84",   "IU",   "7",  "5",  "Go Hoosiers!",      {185, 10,  28},  {255, 240, 210}},
    {"purdue",            "Purdue",            "Boilermakers",   "Big Ten",     "2509", "PUR",  "7",  "5",  "Boiler Up!",        {225, 185, 85},  {255, 255, 255}},
    {"usc",               "USC",               "Trojans",        "Big Ten",     "30",   "USC",  "7",  "5",  "Fight On!",         {185, 25,  45},  {255, 195, 15}},
    {"ucla",              "UCLA",              "Bruins",         "Big Ten",     "26",   "UCLA", "7",  "5",  "Go Bruins!",        {35,  135, 225}, {255, 185, 0}},
    {"wisconsin",         "Wisconsin",         "Badgers",        "Big Ten",     "275",  "WIS",  "7",  "5",  "On Wisconsin!",     {210, 12,  24},  {255, 255, 255}},

    // ── Big 12 (MBB group 8, CFB group 4) ────────────────────────────────
    {"arizona",           "Arizona",           "Wildcats",       "Big 12",      "12",   "ARIZ", "8",  "4",  "Bear Down!",        {220, 12,  45},  {12,  50,  150}},
    {"baylor",            "Baylor",            "Bears",          "Big 12",      "239",  "BAY",  "8",  "4",  "Sic 'Em!",          {10,  135, 60},  {255, 190, 10}},
    {"byu",               "BYU",               "Cougars",        "Big 12",      "252",  "BYU",  "8",  "4",  "Go Cougs!",         {0,   71,  186}, {255, 255, 255}},
    {"colorado",          "Colorado",          "Buffaloes",      "Big 12",      "38",   "COLO", "8",  "4",  "Sko Buffs!",        {230, 190, 90},  {255, 255, 255}},
    {"houston",           "Houston",           "Cougars",        "Big 12",      "248",  "HOU",  "8",  "4",  "Go Coogs!",         {225, 15,  40},  {255, 255, 255}},
    {"iowa_state",        "Iowa State",        "Cyclones",       "Big 12",      "66",   "ISU",  "8",  "4",  "Go Cyclones!",      {200, 20,  40},  {255, 200, 15}},
    {"kansas",            "Kansas",            "Jayhawks",       "Big 12",      "2305", "KU",   "8",  "4",  "Rock Chalk!",       {0,   80,  220}, {235, 15,  25}},
    {"tcu",               "TCU",               "Horned Frogs",   "Big 12",      "2628", "TCU",  "8",  "4",  "Go Frogs!",         {115, 30,  195}, {255, 255, 255}},
    {"utah",              "Utah",              "Utes",           "Big 12",      "254",  "UTAH", "8",  "4",  "Go Utes!",          {215, 12,  24},  {255, 255, 255}},

    // ── Independent (MBB ACC group 2, CFB Independent group 18) ──────────
    {"notre_dame",        "Notre Dame",        "Fighting Irish", "Independent", "87",   "ND",   "2",  "18", "Go Irish!",         {12,  42,  145}, {235, 175, 15}},
};

const size_t SCHOOLS_COUNT = sizeof(SCHOOLS) / sizeof(SCHOOLS[0]);

const SchoolInfo& defaultSchool() {
    return SCHOOLS[0];
}

const SchoolInfo* lookupSchool(const String& id) {
    String key = id;
    key.trim();
    key.toLowerCase();
    for (size_t i = 0; i < SCHOOLS_COUNT; ++i) {
        if (key == SCHOOLS[i].id) {
            return &SCHOOLS[i];
        }
    }
    return nullptr;
}

const SchoolInfo& findSchool(const String& id) {
    const SchoolInfo* sc = lookupSchool(id);
    return sc ? *sc : defaultSchool();
}

bool isNearWhite(RGB c) {
    return c.r > 200 && c.g > 200 && c.b > 200;
}

uint8_t teamPalette(const SchoolInfo& sc, RGB out[3]) {
    uint8_t n = 0;
    out[n++] = sc.primary;
    if (!isNearWhite(sc.secondary)) out[n++] = RGB{255, 255, 255};
    out[n++] = sc.secondary;
    return n;
}
