#include "school_json.h"
#include "config.h"

static void writeRgb(JsonArray out, RGB c) {
    out.add(c.r);
    out.add(c.g);
    out.add(c.b);
}

void writeSchoolColors(JsonArray out, const SchoolInfo& sc) {
    writeRgb(out.add<JsonArray>(), sc.primary);
    writeRgb(out.add<JsonArray>(), sc.secondary);
}

void writeSchoolJson(JsonObject out, const SchoolInfo& sc) {
    out["id"] = sc.id;
    out["name"] = sc.name;
    out["mascot"] = sc.mascot;
    out["conference"] = sc.conference;
    out["abbr"] = sc.abbr;
    out["rally_cry"] = sc.rallyCry;
    writeSchoolColors(out["colors"].to<JsonArray>(), sc);
}

void writeSchoolsList(JsonDocument& doc, const SchoolInfo& selected) {
    doc["default"] = DEFAULT_SCHOOL_ID;
    doc["selected"] = selected.id;
    JsonArray arr = doc["schools"].to<JsonArray>();
    for (size_t i = 0; i < SCHOOLS_COUNT; ++i) {
        writeSchoolJson(arr.add<JsonObject>(), SCHOOLS[i]);
    }
}
