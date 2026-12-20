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

void build() {
  host->header("HANDWRITING PAD");
  const StickyRect content = host->content();
  if (!canvas) {
    host->paragraph(content, "Not enough memory to open the pad.", STICKY_FONT_BODY, STICKY_ALIGN_CENTER, 3);
    return;
  }
  const int small = 56;
  char label[24];
  host->button(rect(content.x, content.y, small, kBar), "<", kPrevious, 0, false);
  *put(put(put(label, page + 1), " / "), kPages) = '\0';
  host->text(rect(content.x + small, content.y, 120, kBar), label, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);
  host->button(rect(content.x + small + 120, content.y, small, kBar), ">", kNext, 0, false);
  if (canUndo)
    host->button(rect(content.x + content.w - 120, content.y, 120, kBar), undone ? "REDO" : "UNDO", kUndo, 0, false);

  drawCanvas();
  host->frame(area);

  const int y = area.y + area.h + kGap;
  const int quarter = (content.w - 3 * kGap) / 4;
  *put(put(label, "SIZE "), pen.size + 1) = '\0';
  host->button(rect(content.x, y, quarter, kBar), pen_style_label(pen.style), kStyle, 0, false);
  host->button(rect(content.x + quarter + kGap, y, quarter, kBar), label, kSize, 0, false);
  host->button(rect(content.x + 2 * (quarter + kGap), y, quarter, kBar), colorLabel(), kColor, 0, false);
  host->button(rect(content.x + 3 * (quarter + kGap), y, quarter, kBar), clearArmed ? "SURE?" : "CLEAR", kClear, 0,
               clearArmed);
}

void action(const int id, int, bool) {
  if (!canvas) return;
  if (id != kClear) clearArmed = false;
  switch (id) {
    case kPrevious:
      loadPage(page - 1);
      break;
    case kNext:
      loadPage(page + 1);
      break;
    case kUndo: {
      for (size_t i = 0; i < pixelBytes; ++i) {
        const uint8_t byte = pixels[i];
        pixels[i] = undoPixels[i];
        undoPixels[i] = byte;
      }
      undone = !undone;
      changed = true;
      break;
    }
    case kStyle:
      pen.style = static_cast<PenStyle>((static_cast<int>(pen.style) + 1) % kPenStyleCount);
      break;
    case kSize:
      pen.size = static_cast<uint8_t>((pen.size + 1) % kPenSizeCount);
      break;
    case kColor:
      pen.color = static_cast<GrayLevel>((static_cast<int>(pen.color) + 1) % kPenColorCount);
      break;
    case kClear:
      // A second tap clears, so one stray tap does not wipe the page.
      if (!clearArmed) {
        clearArmed = true;
        break;
      }
      clearArmed = false;
      std::memcpy(undoPixels, pixels, pixelBytes);
      canUndo = true;
      undone = false;
      canvas->clear(GrayLevel::White);
      changed = true;
      break;
    default:
      return;
  }
  host->refresh();
}

void touch(const int phase, const int16_t x, const int16_t y) {
  if (!canvas) return;
  const int cx = x - area.x, cy = y - area.y;
  if (phase == STICKY_TOUCH_DOWN) {
    if (cx < 0 || cy < 0 || cx >= area.w || cy >= area.h) return;
    std::memcpy(undoPixels, pixels, pixelBytes);
    canUndo = true;
    undone = clearArmed = false;
    drawing = true;
    stroke.begin(*canvas, pen, BrushClip{0, 0, area.w, area.h}, cx, cy, host->millis());
  } else if (drawing && phase == STICKY_TOUCH_MOVE) {
    stroke.extend(cx, cy, host->millis());
  } else if (drawing && phase == STICKY_TOUCH_UP) {
    drawing = false;
  } else {
    return;
  }
  changed = true;
  host->refresh();
}

// The side buttons turn the page.
void nav(const int amount) { action(amount > 0 ? kNext : kPrevious, 0, false); }

void stop() {
  if (canvas) savePage();
  std::free(pixels);
  std::free(undoPixels);
  std::free(ink);
  canvas = nullptr;
}

const StickyApp kApp = {
    3,
    "handwriting-pad",
    "Handwriting Pad",
    STICKY_APP_VERSION("1.0.0"),
    start,
    build,
    action,
    nav,
    nullptr,
    nullptr,
    stop,
    nullptr,
    touch,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// Lucide's signature icon (ISC license), from icon.svg through scripts/app-icon.py.
STICKY_APP_ICON(
    "FFFFFFFFFFFF9FFFFFFE07FFFFFC03FFFFFC63FFFFF8F1FFFFF8F1FFFFF8E3FF"
    "FFF9C3FFFFF1C7FFFFF1FFFFFFF1FFFFFFF1FFFFFFF3FFFFFFE3FFFFF803FFFF"
    "F000FFFFE1C03FFFE3C41FFFE7C70E3FE38F8E0FE01F8007F01FC047F87FC0E7"
    "FFFFFFFFFFFFFFFFFFFFFFFFE0000007E0000007FFFFFFFFFFFFFFFFFFFFFFFF");
