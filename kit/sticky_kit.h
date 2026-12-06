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
