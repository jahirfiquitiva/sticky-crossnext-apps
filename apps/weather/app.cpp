// Weather for Sticky CrossNext: the current weather and a five-day forecast for one city, from
// Open-Meteo. Inspired by estebangel-crypto's sticky-weather and loitq07's version of it, and
// written here, because sticky-weather has no license. It needs app interface version 4.

#include "StickyAppApi.h"
#include "forecast.h"
#include "icons.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kChooseCity = 1, kRefresh, kPlaceFetched, kForecastFetched };
enum class State { Idle, Loading, Failed, NotFound };

constexpr int kButtonHeight = 64;
constexpr int kLine = 34;
constexpr int kMaxCityChars = 40;
constexpr char kPlaceFile[] = "place.json";
constexpr char kForecastFile[] = "forecast.csv";
constexpr char kSearchUrl[] = "https://geocoding-api.open-meteo.com/v1/search?count=1&format=json&name=";

const StickyHost* host = nullptr;
forecast::Place place;
forecast::Weather weather;
bool hasWeather = false;
State state = State::Idle;
char query[kMaxCityChars * 3 + 1];
// Big enough for either answer, which are both under 1 KB.
char answer[2048];

bool loadAnswer(const char* name) {
  uint32_t length = 0;
  if (!host->load(name, answer, sizeof(answer) - 1, &length)) return false;
  answer[length] = 0;
  return true;
}

void fetchForecast() {
  char url[400];
  char* end = put(put(put(url, "https://api.open-meteo.com/v1/forecast?latitude="), place.latitude), "&longitude=");
  end = put(put(end, place.longitude),
            "&current=temperature_2m,apparent_temperature,relative_humidity_2m,"
            "wind_speed_10m,weather_code"
            "&daily=weather_code,temperature_2m_max,temperature_2m_min&"
            "timezone=auto&forecast_days=5&format=csv");
  state = State::Loading;
  host->fetch(url, kForecastFile, kForecastFetched);
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (!host->load("place", &place, sizeof(place), &length) || length != sizeof(place)) place = forecast::Place{};
  if (!place.name[0]) return;
  hasWeather = loadAnswer(kForecastFile) && forecast::parse(answer, weather);
  // Opening the app updates it, showing the last forecast while the new one loads.
  fetchForecast();
}

// Percent-encodes the city for the search URL, byte by byte, so accents and spaces survive.
void encode(const char* text, char* out) {
  static constexpr char kHex[] = "0123456789ABCDEF";
  for (; *text; ++text) {
    const unsigned char c = static_cast<unsigned char>(*text);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' ||
        c == '_') {
      *out++ = static_cast<char>(c);
    } else {
      *out++ = '%';
      *out++ = kHex[c >> 4];
      *out++ = kHex[c & 15];
    }
  }
  *out = 0;
}

// "Today", then the weekday of each date, with Sakamoto's method.
const char* dayLabel(const forecast::Day& day, const int index) {
  static constexpr const char* kNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static constexpr int kMonthOffsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (index == 0) return "Today";
  const char* text = day.date;
  int y = forecast::number(text);
  int m = -forecast::number(text);
  const int d = -forecast::number(text);
  if (m < 1 || m > 12) return "";
  if (m < 3) --y;
  return kNames[(y + y / 4 - y / 100 + y / 400 + kMonthOffsets[m - 1] + d) % 7];
}

// One of the three columns under the current weather. Text that does not fit shrinks.
void detail(const int x, const int y, const int w, const char* label, const int value, const char* unit) {
  char line[48];
  *put(put(put(line, label), value), unit) = 0;
  host->paragraph(rect(x, y, w, kLine), line, STICKY_FONT_SMALL, STICKY_ALIGN_CENTER, 1);
}

void buildWeather(const StickyRect content, const int bottom) {
  const int x = content.x;
  int y = content.y;
  host->text(rect(x, y, content.w, 40), place.name, STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
  host->text(rect(x, y + 40, content.w, 26), place.country, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
  y += 74;
  icons::draw(host, weather.code, x + 60, y + 60, true);
  char line[48];
  *put(put(line, weather.temperature), "°") = 0;
  host->text(rect(x + 140, y + 12, content.w - 140, 56), line, STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
  host->text(rect(x + 140, y + 72, content.w - 140, kLine), icons::labelOf(weather.code), STICKY_FONT_BODY,
             STICKY_ALIGN_LEFT);
  y += 128;
  const int third = content.w / 3;
  detail(x, y, third, "Feels ", weather.feelsLike, "°");
  detail(x + third, y, third, "Humidity ", weather.humidity, "%");
  detail(x + 2 * third, y, third, "Wind ", weather.wind, " km/h");
  y += kLine + 8;
  host->fill(rect(x, y, content.w, 2), true);
  y += 6;
  if (!weather.dayCount) return;
  int row = (bottom - y) / weather.dayCount;
  if (row > 64) row = 64;
  // A row shorter than the small icon leaves the icon out.
  const bool roomForIcons = row >= kSmallIcon;
  for (int i = 0; i < weather.dayCount; ++i, y += row) {
    const forecast::Day& day = weather.days[i];
    host->text(rect(x, y, 140, row), dayLabel(day, i), STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
    if (roomForIcons) icons::draw(host, day.code, x + 190, y + row / 2, false);
    *put(put(put(put(line, day.high), "° / "), day.low), "°") = 0;
    host->text(rect(x + 240, y, content.w - 240, row), line, STICKY_FONT_BODY, STICKY_ALIGN_RIGHT);
  }
}

