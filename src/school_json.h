#pragma once

#include <ArduinoJson.h>
#include "schools.h"

// JSON builders shared by the HTTP and HTTPS servers.
void writeSchoolColors(JsonArray out, const SchoolInfo& sc);  // [[r,g,b],[r,g,b]]
void writeSchoolJson(JsonObject out, const SchoolInfo& sc);
void writeSchoolsList(JsonDocument& doc, const SchoolInfo& selected);
