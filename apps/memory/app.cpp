// Memory for Sticky CrossNext. The rules are z4b333's memory_rules.h from sticky-toybox, included
// unchanged from the pinned checkout in sources/. This file only draws the cards and turns taps
// into flips.

#include "StickyAppApi.h"
#include "sticky-toybox/toybox-core/src/tools/memory_rules.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kCard = 1, kGrid, kNew };

constexpr int kButtonHeight = 56;
constexpr int kStatusHeight = 48;
constexpr int kGap = 12;
constexpr int kCardGap = 8;

struct Saved {
  mp::Game game;
  uint16_t best[mp::SIZES];
  // The grid size the next new game uses, so a game in progress keeps its own.
  uint8_t nextSize;
};

const StickyHost* host = nullptr;
Saved saved;
kit::Random random;

void save() { host->save("state", &saved, sizeof(saved)); }

// mp::reset takes the generator by value, so it gets one that uses ours, or every deal would match.
void newGame() { mp::reset(saved.game, saved.nextSize, [] { return random(); }); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (host->load("state", &saved, sizeof(saved), &length) && length == sizeof(saved) &&
      saved.nextSize < mp::SIZES && saved.game.size < mp::SIZES)
    return;
  saved = Saved{};
  saved.nextSize = 1;
  newGame();
}

void build() {
  host->header("MEMORY");
  const StickyRect content = host->content();
  const mp::Game& game = saved.game;

  char line[64];
  char* end = put(put(put(line, mp::won(game) ? "All pairs in " : "Flips "), game.flips), mp::won(game) ? " flips" : "");
  end = put(put(put(put(end, "  ·  Pairs "), game.found), "/"), mp::pairsFor(game.size));
  if (saved.best[game.size]) put(put(end, "  ·  Best "), saved.best[game.size]);
  host->text(rect(content.x, content.y, content.w, kStatusHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int cols = mp::COLS[game.size];
  const int rows = mp::ROWS[game.size];
  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int top = content.y + kStatusHeight + kGap;
  const int byWidth = (content.w - (cols - 1) * kCardGap) / cols;
  const int byHeight = (buttonsTop - kGap - top - (rows - 1) * kCardGap) / rows;
  const int card = byWidth < byHeight ? byWidth : byHeight;
  const int left = content.x + (content.w - cols * card - (cols - 1) * kCardGap) / 2;
  for (int i = 0; i < mp::cellsFor(game.size); ++i) {
    if (mp::isBlank(game, i)) continue;
    const StickyRect r = rect(left + (i % cols) * (card + kCardGap), top + (i / cols) * (card + kCardGap), card, card);
    // A face-down card is solid, a turned card is framed, and a matched pair has no frame.
    if (game.st[i] == mp::DOWN) {
      host->fill(r, true);
    } else {
      if (game.st[i] == mp::UP) host->frame(rect(r.x, r.y, r.w, r.h));
      kit::symbol(host, game.sym[i], r.x + card / 2, r.y + card / 2, card / 2);
    }
    host->hit(r, kCard, i);
  }

  const int half = (content.w - kGap) / 2;
  char grid[16];
  put(put(grid, "GRID "), mp::sizeName(saved.nextSize));
  host->button(rect(content.x, buttonsTop, half, kButtonHeight), grid, kGrid, 0, false);
  host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "NEW GAME", kNew, 0, false);
}

void action(const int id, const int value, bool) {
  switch (id) {
    case kCard: {
      if (mp::tap(saved.game, value) == mp::NOTHING) return;
      uint16_t& best = saved.best[saved.game.size];
      if (mp::won(saved.game) && (!best || saved.game.flips < best)) best = saved.game.flips;
      break;
    }
    case kGrid:
      saved.nextSize = static_cast<uint8_t>((saved.nextSize + 1) % mp::SIZES);
      // A game that has not started yet switches right away.
      if (saved.game.flips == 0) newGame();
      break;
    case kNew:
      newGame();
      break;
    default:
      return;
  }
  save();
  host->refresh();
}

void stop() { save(); }

const StickyApp kApp = {
    1, "memory", "Memory", STICKY_APP_VERSION("1.0.1"), start, build, action, nullptr, nullptr,
    nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon sticky-toybox draws for its Memory tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFE0FF07FF803C01FF1F18F8FF3F99FCF"
    "F3D99FCFF3019FCFF3019FCFF3019FCFF1D18F8FF803C01FFE0FF07FFFFFFFFF"
    "FFFFFFFFFE0FF07FF803C01FF1F18F8FF3F99DCFF3F9904FF3F9904FF3F9904F"
    "F3F99DCFF1F18F8FF803C01FFE0FF07FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
