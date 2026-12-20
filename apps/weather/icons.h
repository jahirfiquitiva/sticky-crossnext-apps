// Picks the Lucide icon and the label for each of Open-Meteo's WMO weather codes.

#pragma once

#include "sticky_kit.h"
#include "weather_icons.h"

namespace icons {

// In the order of the bitmaps in weather_icons.h.
enum Sky { kClear, kPartly, kCloudy, kFog, kDrizzle, kRain, kSnow, kStorm };

inline Sky skyOf(const int code) {
  if (code == 0) return kClear;
  if (code <= 2) return kPartly;
  if (code == 3) return kCloudy;
  if (code == 45 || code == 48) return kFog;
  if (code >= 51 && code <= 57) return kDrizzle;
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return kRain;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return kSnow;
  if (code >= 95) return kStorm;
  return kCloudy;
}

inline const char* labelOf(const int code) {
  static constexpr const char* kLabels[] = {"Clear",   "Partly cloudy", "Cloudy", "Fog",
                                            "Drizzle", "Rain",          "Snow",   "Thunderstorm"};
  return kLabels[skyOf(code)];
}

/**
 * Draws the icon for a weather code centered on a point.
 *
 * @param host Host to draw with.
 * @param code Open-Meteo's WMO weather code.
 * @param cx Center x.
 * @param cy Center y.
 * @param large The 96 pixel icon when true, the 40 pixel one otherwise.
 */
inline void draw(const StickyHost* host, const int code, const int cx, const int cy, const bool large) {
  const int size = large ? kLargeIcon : kSmallIcon;
  const uint8_t* bits = large ? kLargeIcons[skyOf(code)] : kSmallIcons[skyOf(code)];
  host->bitmap(kit::rect(cx - size / 2, cy - size / 2, size, size), bits);
}

}  // namespace icons
