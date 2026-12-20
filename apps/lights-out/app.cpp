// Lights Out for Sticky CrossNext. The rules, puzzles and solver are lightsout_rules.h from
// Srijith's PocketPlay, which builds on Omer Faruk Inel's touch-licorice-apps, included unchanged
// from the pinned checkout in sources/. This file only draws the board and turns taps into presses.

#include "StickyAppApi.h"
#include "sticky_kit.h"
#include "pocketplay/src/games/lightsout/lightsout_rules.h"

namespace {

using kit::put;
using kit::rect;

namespace lo = lightsout;

enum Action { kCell = 1, kUndo, kHint, kLevel, kNew };

constexpr int kButtonHeight = 56;
constexpr int kStatusHeight = 48;
constexpr int kGap = 12;
constexpr int kInset = 4;

struct Saved {
  lo::Game game;
  uint8_t level;
};

const StickyHost* host = nullptr;
Saved saved;
uint32_t rng = 0;
int hinted = -1;

void save() { host->save("state", &saved, sizeof(saved)); }

void newPuzzle() {
  lo::newPuzzle(saved.game, saved.level, rng);
  hinted = -1;
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  rng = host->millis() | 1;
  uint32_t length = 0;
  if (host->load("state", &saved, sizeof(saved), &length) && length == sizeof(saved) &&
      saved.level < lo::kLevelCount)
    return;
  saved.level = lo::kDefaultLevel;
  newPuzzle();
}

void build() {
  host->header("LIGHTS OUT");
  const StickyRect content = host->content();

  char line[48];
  if (lo::solved(saved.game))
    put(put(put(put(line, "Solved in "), saved.game.moves), " presses, fewest "), saved.game.par);
  else
    put(put(put(put(line, "Presses "), saved.game.moves), "  ·  Fewest "), saved.game.par);
  host->text(rect(content.x, content.y, content.w, kStatusHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - 2 * kButtonHeight - kGap;
  const int room = buttonsTop - kGap - (content.y + kStatusHeight + kGap);
  const int cellSize = (room < content.w ? room : content.w) / lo::kSize;
  const int boardLeft = content.x + (content.w - cellSize * lo::kSize) / 2;
  const int boardTop = content.y + kStatusHeight + kGap;
  for (int i = 0; i < lo::kCells; ++i) {
    const int left = boardLeft + (i % lo::kSize) * cellSize;
    const int top = boardTop + (i / lo::kSize) * cellSize;
    const StickyRect light = rect(left + kInset, top + kInset, cellSize - 2 * kInset, cellSize - 2 * kInset);
    const bool on = (saved.game.board >> i) & 1;
    host->fill(light, on);
    host->frame(light);
    // The hinted light gets a dot in the opposite color, so it shows on a lit and an unlit light.
    if (i == hinted) host->disc(left + cellSize / 2, top + cellSize / 2, cellSize / 6, !on);
    host->hit(rect(left, top, cellSize, cellSize), kCell, i);
  }

  const int third = (content.w - 2 * kGap) / 3;
  host->button(rect(content.x, buttonsTop, third, kButtonHeight), "UNDO", kUndo, 0, false);
  host->button(rect(content.x + third + kGap, buttonsTop, third, kButtonHeight), "HINT", kHint, 0, false);
  host->button(rect(content.x + 2 * (third + kGap), buttonsTop, third, kButtonHeight), lo::kLevels[saved.level].name,
               kLevel, 0, false);
  host->button(rect(content.x, buttonsTop + kButtonHeight + kGap, content.w, kButtonHeight), "NEW PUZZLE", kNew, 0,
               false);
}

void action(const int id, const int value, bool) {
  switch (id) {
    case kCell:
      if (!lo::press(saved.game, value)) return;
      hinted = -1;
      break;
    case kUndo:
      if (!lo::undo(saved.game)) return;
      hinted = -1;
      break;
    case kHint:
      hinted = lo::hint(saved.game);
      host->refresh();
      return;
    case kLevel:
      // The level applies from the next new puzzle, so a puzzle in progress is kept.
      saved.level = static_cast<uint8_t>((saved.level + 1) % lo::kLevelCount);
      break;
    case kNew:
      newPuzzle();
      break;
    default:
      return;
  }
  save();
  host->refresh();
}

void stop() { save(); }

const StickyApp kApp = {
    1, "lights-out", "Lights Out", STICKY_APP_VERSION("1.0.1"), start, build, action, nullptr,
    nullptr, nullptr, stop,
};

}  // namespace


extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's lightsout_icon.h.
STICKY_APP_ICON(
    "FFFFFFFF80700E0180700E019E700E799E700E799E700E799E700E7980700E01"
    "80700E01FFFFFFFFFFFFFFFFFFFFFFFF80700E0180700E0180700E0180700E01"
    "80700E0180700E0180700E0180700E01FFFFFFFFFFFFFFFFFFFFFFFF80700E01"
    "80700E019E700E799E700E799E700E799E700E7980700E0180700E01FFFFFFFF");
