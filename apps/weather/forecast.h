// Reading Open-Meteo's answers without a JSON library or sscanf, which the firmware does not
// export to apps. The forecast comes as CSV, and the place search only as JSON, so we pick the
// few fields we need out of it.

#pragma once

#include "sticky_kit.h"

namespace forecast {

constexpr int kDays = 5;

struct Place {
  char name[64];
  char country[48];
  // Kept as text, the way the search gives them, because they only go back into a URL.
  char latitude[16];
  char longitude[16];
};

struct Day {
  char date[11];  // "2026-12-19"
  int code;
  int high;
  int low;
};

struct Weather {
  char time[6];  // "16:30", the local time of the reading
  int temperature;
  int feelsLike;
  int humidity;
  int wind;
  int code;
  Day days[kDays];
  int dayCount;
};

// Reads a number such as "-3.6", rounded to the nearest whole number, and moves `text` past it.
inline int number(const char*& text) {
  const bool negative = *text == '-';
  if (negative) ++text;
  int whole = 0;
  while (*text >= '0' && *text <= '9') whole = whole * 10 + (*text++ - '0');
  if (*text == '.') {
    ++text;
    if (*text >= '5' && *text <= '9') ++whole;
    while (*text >= '0' && *text <= '9') ++text;
  }
  return negative ? -whole : whole;
}

inline void copyField(const char*& text, char* out, const int capacity) {
  int length = 0;
  while (*text && *text != ',' && *text != '\n' && *text != '\r' && *text != '"') {
    if (length < capacity - 1) out[length++] = *text;
    ++text;
  }
  out[length] = 0;
}

inline void skipField(const char*& text) {
  while (*text && *text != ',' && *text != '\n') ++text;
  if (*text == ',') ++text;
}

inline const char* nextLine(const char* text) {
  while (*text && *text != '\n') ++text;
  return *text ? text + 1 : text;
}

/**
 * Reads the CSV the forecast URL in app.cpp asks for: a block about the place, a block with the
 * current reading and a block with one row a day, each with its header row, separated by blank
 * lines.
 *
 * @param text The whole answer, ending in a zero byte.
 * @param out Where the reading goes.
 * @return False when the current reading is missing.
 */
inline bool parse(const char* text, Weather& out) {
  out = Weather{};
  int block = 0;
  bool header = true;
  bool current = false;
  for (const char* line = text; *line; line = nextLine(line)) {
    if (*line == '\n' || *line == '\r') {
      ++block;
      header = true;
      continue;
    }
    if (header) {
      header = false;
      continue;
    }
    const char* field = line;
    if (block == 1 && !current) {
      // 2026-12-19T16:30, keeping the time after the T.
      while (*field && *field != 'T' && *field != ',') ++field;
      if (*field == 'T') ++field;
      copyField(field, out.time, sizeof(out.time));
      skipField(field);
      out.temperature = number(field), skipField(field);
      out.feelsLike = number(field), skipField(field);
      out.humidity = number(field), skipField(field);
      out.wind = number(field), skipField(field);
      out.code = number(field);
      current = true;
    } else if (block == 2 && out.dayCount < kDays) {
      Day& day = out.days[out.dayCount++];
      copyField(field, day.date, sizeof(day.date));
      skipField(field);
      day.code = number(field), skipField(field);
      day.high = number(field), skipField(field);
      day.low = number(field);
    }
  }
  return current;
}

// Copies the value after `"key":` in `json`, without quotes. Returns false when it is missing.
inline bool jsonValue(const char* json, const char* key, char* out, const int capacity) {
  char pattern[24];
  *kit::put(kit::put(kit::put(pattern, "\""), key), "\":") = 0;
  for (const char* at = json; *at; ++at) {
    int i = 0;
    while (pattern[i] && at[i] == pattern[i]) ++i;
    if (pattern[i]) continue;
    const char* value = at + i;
    const bool quoted = *value == '"';
    int length = 0;
    // A name can include commas, such as "Washington, D.C.", so quoted values end at the quote.
    for (value += quoted; *value && (quoted ? *value != '"' : *value != ',' && *value != '}'); ++value)
      if (length < capacity - 1) out[length++] = *value;
    out[length] = 0;
    return length > 0;
  }
  return false;
}

// Reads the first result of a place search. Returns false when nothing was found.
inline bool parsePlace(const char* json, Place& out) {
  out = Place{};
  jsonValue(json, "country", out.country, sizeof(out.country));
  return jsonValue(json, "name", out.name, sizeof(out.name)) &&
         jsonValue(json, "latitude", out.latitude, sizeof(out.latitude)) &&
         jsonValue(json, "longitude", out.longitude, sizeof(out.longitude));
}

}  // namespace forecast
