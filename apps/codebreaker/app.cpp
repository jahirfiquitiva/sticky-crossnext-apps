// Codebreaker for Sticky CrossNext. The rules and scoring are z4b333's code_rules.h from
// sticky-toybox, included unchanged from the pinned checkout in sources/. This file only draws the
// board and turns taps into guesses.

#include "StickyAppApi.h"
#include "sticky-toybox/toybox-core/src/tools/code_rules.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kSlot = 1, kSymbol, kCheck, kLevel, kNew };

constexpr int kButtonHeight = 56;
constexpr int kStatusHeight = 40;
constexpr int kGap = 10;

struct Saved {
  cb::Game game;
  // The level the next new game uses, so a game in progress keeps its own.
  uint8_t nextLevel;
};

const StickyHost* host = nullptr;
Saved saved;
kit::Random random;
int slot = 0;

void save() { host->save("state", &saved, sizeof(saved)); }

// cb::reset takes the generator by value, so it gets one that uses ours, or every code would match.
void newGame() {
  cb::reset(saved.game, saved.nextLevel, [] { return random(); });
  slot = 0;
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (host->load("state", &saved, sizeof(saved), &length) && length == sizeof(saved) &&
      saved.nextLevel < cb::LEVELS && saved.game.slots <= cb::MAXS)
    return;
  saved.nextLevel = 1;
  newGame();
}

const char* status(char* line) {
  const cb::Game& game = saved.game;
  if (game.done == 2) return "Out of tries. The code was:";
  if (game.done == 1)
    put(put(put(line, "Broken in "), game.row), game.row == 1 ? " try" : " tries");
  else
    put(put(put(line, "Try "), game.row + 1), " of 10  ·  Fill the row, then Check");
  return line;
}

void build() {
  host->header("CODEBREAKER");
  const StickyRect content = host->content();
  const cb::Game& game = saved.game;
  char line[64];
  host->text(rect(content.x, content.y, content.w, kStatusHeight), status(line), STICKY_FONT_BODY,
             STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int paletteTop = buttonsTop - kGap - kButtonHeight;
  const int boardTop = content.y + kStatusHeight;
  // One extra row shows the code once the game is over.
  const int rowHeight = (paletteTop - kGap - boardTop) / (cb::TRIES + 1);
  const int cell = rowHeight - 6;
  const int pegsWidth = cb::MAXS * (rowHeight / 3 + 4);
  const int slotsLeft = content.x + (content.w - game.slots * rowHeight - pegsWidth - kGap) / 2;
  const int pegsLeft = slotsLeft + game.slots * rowHeight + kGap;
  for (int row = 0; row <= cb::TRIES; ++row) {
    const int y = boardTop + row * rowHeight;
    const bool answer = row == cb::TRIES;
    if (answer && !game.done) break;
    const uint8_t* symbols = answer ? game.secret : game.guess[row];
    for (int i = 0; i < game.slots; ++i) {
      const StickyRect r = rect(slotsLeft + i * rowHeight, y + 3, cell, cell);
      const bool current = !game.done && row == game.row;
      if (current && i == slot)
        host->fill(rect(r.x, r.y + r.h - 4, r.w, 4), true);
      if (current || answer) host->frame(r);
      if (symbols[i] < cb::SYMS) kit::symbol(host, symbols[i], r.x + cell / 2, r.y + cell / 2, cell * 3 / 5);
      else if (!current && row < game.row) host->disc(r.x + cell / 2, r.y + cell / 2, 2, true);
      if (current) host->hit(r, kSlot, i);
    }
    if (row >= game.row || answer) continue;
    // A solid peg for each symbol in the right place, then a ring for each one in the wrong place.
    const int peg = rowHeight / 3;
    for (int i = 0; i < game.exact[row] + game.near[row]; ++i) {
      const int cx = pegsLeft + i * (peg + 4) + peg / 2;
      host->disc(cx, y + rowHeight / 2, peg / 2, true);
      if (i >= game.exact[row]) host->disc(cx, y + rowHeight / 2, peg / 2 - 3, false);
    }
  }

  const int symbolWidth = (content.w - (cb::SYMS - 1) * kGap) / cb::SYMS;
  for (int k = 0; k < cb::SYMS; ++k) {
    const StickyRect r = rect(content.x + k * (symbolWidth + kGap), paletteTop, symbolWidth, kButtonHeight);
    host->frame(r);
    kit::symbol(host, k, r.x + r.w / 2, r.y + r.h / 2, 30);
    host->hit(r, kSymbol, k);
  }

  const int third = (content.w - 2 * kGap) / 3;
  char level[16];
  put(level, cb::levelName(saved.nextLevel));
  for (char* c = level; *c; ++c)
    if (*c >= 'a' && *c <= 'z') *c = static_cast<char>(*c - 32);
  host->button(rect(content.x, buttonsTop, third, kButtonHeight), "CHECK", kCheck, 0, cb::rowFull(game));
  host->button(rect(content.x + third + kGap, buttonsTop, third, kButtonHeight), level, kLevel, 0, false);
  host->button(rect(content.x + 2 * (third + kGap), buttonsTop, third, kButtonHeight), "NEW GAME", kNew, 0, false);
}

void action(const int id, const int value, bool) {
  cb::Game& game = saved.game;
  switch (id) {
    case kSlot:
      slot = value;
      host->refresh();
      return;
    case kSymbol:
      if (game.done || !cb::allowed(game, slot, value)) return;
      game.guess[game.row][slot] = static_cast<uint8_t>(value);
      if (slot < game.slots - 1) ++slot;
      break;
    case kCheck:
      if (!cb::submit(game)) return;
      slot = 0;
      break;
    case kLevel:
      saved.nextLevel = static_cast<uint8_t>((saved.nextLevel + 1) % cb::LEVELS);
      // A game with no guesses yet switches right away.
      if (game.row == 0 && !cb::rowFull(game)) newGame();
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
    1, "codebreaker", "Codebreaker", STICKY_APP_VERSION("1.0.1"), start, build, action, nullptr,
    nullptr, nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon sticky-toybox draws for its Codebreaker tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00F"
    "FFFFF00FFF7F700FFC1C100FF808000FF808800FF808000FFC1C100FFF7F700F"
    "FFFFFFFFFFFFFFFFF0000007F0000007FFFFFFFFFFFFFFFFFFEF7BFFFF8000FF"
    "FF8000FFFF8000FFFFEF7BFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
