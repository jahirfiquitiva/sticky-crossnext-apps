// Handwriting Pad for Sticky CrossNext. The drawing surface and the four pens are canvas.cpp and
// handwrite_brush.cpp from limengdu's reterminal_sticky_handwriting_pad, built unchanged from the
// pinned checkout in sources/. This file only lays out the toolbars, follows the finger and
// keeps the 20 pages on the card.

#include <cstdlib>
#include <cstring>
#include <new>

#include "StickyAppApi.h"
#include "handwrite_brush.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kPrevious = 1, kNext, kUndo, kStyle, kSize, kColor, kClear };

constexpr int kPages = 20;
constexpr int kBar = 52;
constexpr int kGap = 8;

const StickyHost* host = nullptr;
StickyRect area{};
uint8_t* pixels = nullptr;
uint8_t* undoPixels = nullptr;
uint8_t* ink = nullptr;
size_t pixelBytes = 0;
Canvas* canvas = nullptr;
alignas(Canvas) unsigned char canvasStorage[sizeof(Canvas)];
BrushStroke stroke;
PenSettings pen;
int page = 0;
bool drawing = false;
bool changed = false;
// Undo swaps the page with the copy taken before the last stroke, so a second tap redoes it.
bool canUndo = false;
bool undone = false;
bool clearArmed = false;

void pageName(char* out, const int index) { *put(put(out, "page-"), index + 1) = '\0'; }

void savePage() {
  if (!changed) return;
  char name[16];
  pageName(name, page);
  host->save(name, pixels, static_cast<uint32_t>(pixelBytes));
  changed = false;
}

void loadPage(const int index) {
  savePage();
  page = (index + kPages) % kPages;
  char name[16];
  pageName(name, page);
  uint32_t length = 0;
  if (!host->load(name, pixels, static_cast<uint32_t>(pixelBytes), &length) || length != pixelBytes)
    canvas->clear(GrayLevel::White);
  canUndo = undone = clearArmed = false;
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  const StickyRect content = host->content();
  area = rect(content.x, content.y + kBar + kGap, content.w, content.h - 2 * (kBar + kGap));
  pixelBytes = static_cast<size_t>((area.w + 3) / 4) * area.h;
  pixels = static_cast<uint8_t*>(std::malloc(pixelBytes));
  undoPixels = static_cast<uint8_t*>(std::malloc(pixelBytes));
  ink = static_cast<uint8_t*>(std::malloc(static_cast<size_t>((area.w + 7) / 8) * area.h));
  if (!pixels || !undoPixels || !ink) return;
  canvas = new (canvasStorage) Canvas(area.w, area.h, pixels, pixelBytes);
  loadPage(0);
}

// The screen shows black and white, so the two grays are drawn as dot patterns, as in loitq07's
// port: dark gray every other pixel, light gray one in four.
void drawCanvas() {
  const int rowBytes = (area.w + 7) / 8;
  std::memset(ink, 0, static_cast<size_t>(rowBytes) * area.h);
  for (int y = 0; y < area.h; ++y) {
    for (int x = 0; x < area.w; ++x) {
      const GrayLevel level = canvas->pixel_at(x, y);
      const bool black = level == GrayLevel::Black || (level == GrayLevel::DarkGray && ((x + y) & 1) == 0) ||
                         (level == GrayLevel::LightGray && (x & 1) == 0 && (y & 1) == 0);
      if (black) ink[y * rowBytes + x / 8] |= static_cast<uint8_t>(0x80 >> (x & 7));
    }
  }
  host->bitmap(area, ink);
}

const char* colorLabel() {
  switch (pen.color) {
    case GrayLevel::Black:
      return "INK";
    case GrayLevel::DarkGray:
      return "DARK";
    case GrayLevel::LightGray:
      return "LIGHT";
    default:
      return "ERASER";
  }
}

