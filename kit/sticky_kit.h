// Helpers shared by the apps in this repository. Each app is its own ELF, so every app that
// includes this header gets its own copy, and the linker leaves out what it does not use.

#pragma once

#include "StickyAppApi.h"

namespace kit {

inline StickyRect rect(const int x, const int y, const int w, const int h) {
  return StickyRect{static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w),
                    static_cast<int16_t>(h)};
}

// The loader's libc has no snprintf, so text and numbers are joined by hand. Each returns the end
// of what it wrote, so calls chain: put(put(line, "Moves "), moves).
inline char* put(char* out, const char* text) {
  while (*text) *out++ = *text++;
  *out = 0;
  return out;
}

inline char* put(char* out, int number) {
  if (number < 0) {
    *out++ = '-';
    number = -number;
  }
  char digits[10];
  int count = 0;
  do {
    digits[count++] = static_cast<char>('0' + number % 10);
    number /= 10;
  } while (number && count < 10);
  while (count) *out++ = digits[--count];
  *out = 0;
  return out;
}

/**
 * Fills a triangle with horizontal lines, because the host draws no polygons.
 *
 * @param host Host to draw with.
 * @param x0 First corner's x.
 * @param y0 First corner's y.
 * @param x1 Second corner's x.
 * @param y1 Second corner's y.
 * @param x2 Third corner's x.
 * @param y2 Third corner's y.
 */
inline void triangle(const StickyHost* host, int x0, int y0, int x1, int y1, int x2, int y2) {
  auto swap = [](int& a, int& b) {
    const int t = a;
    a = b;
    b = t;
  };
  if (y1 < y0) swap(y0, y1), swap(x0, x1);
  if (y2 < y0) swap(y0, y2), swap(x0, x2);
  if (y2 < y1) swap(y1, y2), swap(x1, x2);
  if (y2 == y0) return;
  for (int y = y0; y <= y2; ++y) {
    const int a = x0 + (x2 - x0) * (y - y0) / (y2 - y0);
    const int b = y < y1 ? (y1 == y0 ? x1 : x0 + (x1 - x0) * (y - y0) / (y1 - y0))
                         : (y2 == y1 ? x1 : x1 + (x2 - x1) * (y - y1) / (y2 - y1));
    host->fill(rect(a < b ? a : b, y, (a < b ? b - a : a - b) + 1, 1), true);
  }
}

/**
 * Draws one of the 12 symbols sticky-toybox's games use (game_symbols.h), with the host's shapes:
 * disc, ring, square, triangle, diamond, plus, star, heart, cross, moon, bolt and framed dot.
 *
 * @param host Host to draw with.
 * @param index Symbol, 0 to 11.
 * @param cx Center x.
 * @param cy Center y.
 * @param size Width and height of the symbol.
 */
inline void symbol(const StickyHost* host, const int index, const int cx, const int cy, const int size) {
  const int h = size / 2;
  const int t = size / 8 + 2;
  switch (index) {
    case 0:
      host->disc(cx, cy, h, true);
      break;
    case 1:
      host->disc(cx, cy, h, true);
      host->disc(cx, cy, h - t, false);
      break;
    case 2:
      host->fill(rect(cx - h + 2, cy - h + 2, size - 4, size - 4), true);
      break;
    case 3:
      triangle(host, cx, cy - h, cx - h, cy + h, cx + h, cy + h);
      break;
    case 4:
      host->line(cx, cy - h, cx + h, cy, t);
      host->line(cx + h, cy, cx, cy + h, t);
      host->line(cx, cy + h, cx - h, cy, t);
      host->line(cx - h, cy, cx, cy - h, t);
      break;
    case 5:
      host->fill(rect(cx - h, cy - t, size, 2 * t), true);
      host->fill(rect(cx - t, cy - h, 2 * t, size), true);
      break;
    case 6:
      triangle(host, cx, cy - h, cx - h, cy + h / 2, cx + h, cy + h / 2);
      triangle(host, cx, cy + h, cx - h, cy - h / 2, cx + h, cy - h / 2);
      break;
    case 7:
      host->disc(cx - h / 2, cy - h / 3, h / 2 + 1, true);
      host->disc(cx + h / 2, cy - h / 3, h / 2 + 1, true);
      triangle(host, cx - h, cy - h / 4, cx + h, cy - h / 4, cx, cy + h);
      break;
    case 8:
      host->line(cx - h, cy - h, cx + h, cy + h, t);
      host->line(cx - h, cy + h, cx + h, cy - h, t);
      break;
    case 9:
      host->disc(cx, cy, h, true);
      host->disc(cx + h / 2 + 2, cy - h / 3, h - 2, false);
      break;
    case 10:
      triangle(host, cx + size / 20, cy - h, cx - h + size * 3 / 20, cy + size / 10, cx + size / 20, cy + size / 10);
      triangle(host, cx - size / 20, cy - size / 10, cx + h - size * 3 / 20, cy - size / 10, cx - size / 20, cy + h);
      break;
    default:
      host->frame(rect(cx - h + 1, cy - h + 1, size - 2, size - 2));
      host->disc(cx, cy, size / 8 + 1, true);
      break;
  }
}

/**
 * Draws a card suit: 0 spade, 1 heart, 2 diamond, 3 club. Hearts and diamonds are outlined, as
 * sticky-toybox draws them, because the screen has no red.
 *
 * @param host Host to draw with.
 * @param suit Suit, 0 to 3.
 * @param cx Center x.
 * @param cy Center y.
 * @param size Width and height of the suit.
 */
inline void suit(const StickyHost* host, const int suit, const int cx, const int cy, const int size) {
  const int h = size / 2;
  const int t = size / 10 + 2;
  switch (suit) {
    case 0:
      triangle(host, cx, cy - h, cx - h, cy + h / 4, cx + h, cy + h / 4);
      host->disc(cx - h / 2, cy + h / 5, h / 2, true);
      host->disc(cx + h / 2, cy + h / 5, h / 2, true);
      triangle(host, cx, cy, cx - h / 3, cy + h, cx + h / 3, cy + h);
      break;
    case 1:
      host->disc(cx - h / 2, cy - h / 3, h / 2 + 1, true);
      host->disc(cx + h / 2, cy - h / 3, h / 2 + 1, true);
      host->disc(cx - h / 2, cy - h / 3, h / 2 + 1 - t, false);
      host->disc(cx + h / 2, cy - h / 3, h / 2 + 1 - t, false);
      host->fill(rect(cx - h + t, cy - h / 3, 2 * (h - t), t), false);
      host->line(cx - h, cy - h / 4, cx, cy + h, t);
      host->line(cx + h, cy - h / 4, cx, cy + h, t);
      break;
    case 2:
      host->line(cx, cy - h, cx + h * 3 / 4, cy, t);
      host->line(cx + h * 3 / 4, cy, cx, cy + h, t);
      host->line(cx, cy + h, cx - h * 3 / 4, cy, t);
      host->line(cx - h * 3 / 4, cy, cx, cy - h, t);
      break;
    default:
      host->disc(cx, cy - h / 2, h / 2, true);
      host->disc(cx - h / 2, cy + h / 6, h / 2, true);
      host->disc(cx + h / 2, cy + h / 6, h / 2, true);
      triangle(host, cx, cy, cx - h / 3, cy + h, cx + h / 3, cy + h);
      break;
  }
}

/**
 * Draws a face-up card from sticky-toybox's deck.h numbering (card / 13 is the suit, card % 13
 * the rank from ace to king): a frame, the rank in the corner and a large suit in the middle.
 *
 * @param host Host to draw with.
 * @param area Where the card goes.
 * @param card Card, 0 to 51.
 */
inline void card(const StickyHost* host, const StickyRect area, const int card) {
  static constexpr const char* kRanks[13] = {"A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
  host->fill(area, false);
  host->frame(area);
  const int corner = area.w < 120 ? 32 : 44;
  host->text(rect(area.x + 8, area.y + 6, corner + 16, corner), kRanks[card % 13],
             area.w < 120 ? STICKY_FONT_BODY : STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
  const int big = (area.w < area.h ? area.w : area.h) * 2 / 5;
  suit(host, card / 13, area.x + area.w / 2, area.y + area.h / 2 + corner / 4, big);
}

/**
 * Draws a face-down card: a frame with diagonal stripes.
 *
 * @param host Host to draw with.
 * @param area Where the card goes.
 */
inline void cardBack(const StickyHost* host, const StickyRect area) {
  host->fill(area, false);
  host->frame(area);
  for (int d = 12; d < area.w + area.h - 24; d += 14) {
    const int x0 = area.x + 6 + (d < area.h - 12 ? 0 : d - (area.h - 12));
    const int y0 = area.y + 6 + (d < area.h - 12 ? d : area.h - 12);
    const int x1 = area.x + 6 + (d < area.w - 12 ? d : area.w - 12);
    const int y1 = area.y + 6 + (d < area.w - 12 ? 0 : d - (area.w - 12));
    host->line(x0, y0, x1, y1, 2);
  }
}

/**
 * Draws digits and colons as seven-segment numbers, centered in an area, for results and times
 * that read small in the largest font.
 *
 * @param host Host to draw with.
 * @param area Where the digits go. Their height is 3/5 of it.
 * @param text Digits and ':' only.
 */
inline void segments(const StickyHost* host, const StickyRect area, const char* text) {
  static constexpr uint8_t kSegments[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  const int h = area.h * 3 / 5, w = h / 2, t = h / 9, step = w + 2 * t, colonStep = 3 * t;
  int total = 0;
  for (const char* c = text; *c; ++c) total += *c == ':' ? colonStep : step;
  int x = area.x + (area.w - total + 2 * t) / 2;
  const int y = area.y + (area.h - h) / 2;
  for (const char* c = text; *c; ++c) {
    if (*c == ':') {
      host->fill(rect(x, y + h / 3 - t / 2, t, t), true);
      host->fill(rect(x, y + 2 * h / 3 - t / 2, t, t), true);
      x += colonStep;
      continue;
    }
    const uint8_t on = kSegments[*c - '0'];
    if (on & 0x01) host->fill(rect(x, y, w, t), true);
    if (on & 0x02) host->fill(rect(x + w - t, y, t, h / 2), true);
    if (on & 0x04) host->fill(rect(x + w - t, y + h / 2, t, h - h / 2), true);
    if (on & 0x08) host->fill(rect(x, y + h - t, w, t), true);
    if (on & 0x10) host->fill(rect(x, y + h / 2, t, h - h / 2), true);
    if (on & 0x20) host->fill(rect(x, y, t, h / 2), true);
    if (on & 0x40) host->fill(rect(x, y + (h - t) / 2, w, t), true);
    x += step;
  }
}

// A small xorshift generator. Seed it from host->millis() in start().
struct Random {
  uint32_t state = 0x9E3779B9u;
  uint32_t operator()() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
  }
  void seed(const uint32_t value) { state ^= value | 1; }
};

}  // namespace kit

// Copies that move structs compile to memmove, which the firmware does not export to apps. Each app
// is one source file, so this is defined once per app, and the linker leaves it out when unused.
extern "C" void* memmove(void* to, const void* from, const unsigned int length) {
  auto* out = static_cast<unsigned char*>(to);
  const auto* in = static_cast<const unsigned char*>(from);
  if (out < in)
    for (unsigned int i = 0; i < length; ++i) out[i] = in[i];
  else
    for (unsigned int i = length; i > 0; --i) out[i - 1] = in[i - 1];
  return to;
}
