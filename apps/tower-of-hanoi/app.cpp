// Tower of Hanoi for Sticky CrossNext. The rules are z4b333's hanoi_rules.h from sticky-toybox,
// included unchanged from the pinned checkout in sources/. This file only draws the board and
// turns taps into the rules' moves.

#include "StickyAppApi.h"
#include "sticky-toybox/toybox-core/src/tools/hanoi_rules.h"

namespace {

enum Action { kPeg = 1, kUndo, kRestart, kDiscs };

constexpr int kDiscHeight = 22;
constexpr int kButtonHeight = 56;
constexpr int kGap = 12;

const StickyHost* host = nullptr;
hn::Game game;
int discs = hn::DEFAULT_DISCS;

StickyRect rect(const int x, const int y, const int w, const int h) {
  return StickyRect{static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w),
                    static_cast<int16_t>(h)};
}

// The loader's libc has no snprintf, so text and numbers are joined by hand.
char* put(char* out, const char* text) {
  while (*text) *out++ = *text++;
  *out = 0;
  return out;
}

char* put(char* out, int number) {
  char digits[8];
  int count = 0;
  do {
    digits[count++] = static_cast<char>('0' + number % 10);
    number /= 10;
  } while (number && count < 8);
  while (count) *out++ = digits[--count];
  *out = 0;
  return out;
}

int discWidth(const int size, const int pegWidth) {
  return 40 + (size - 1) * (pegWidth - 52) / (game.discs > 1 ? game.discs - 1 : 1);
}

void save() { host->save("state", &game, sizeof(game)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (host->load("state", &game, sizeof(game), &length) && length == sizeof(game) &&
      game.discs >= hn::MIN_DISCS && game.discs <= hn::MAX_DISCS &&
      game.n[0] + game.n[1] + game.n[2] == game.discs) {
    game.held = -1;
    discs = game.discs;
    return;
  }
  hn::reset(game, discs);
}

void build() {
  host->header("TOWER OF HANOI");
  const StickyRect content = host->content();

  char line[48];
  char* end = put(line, hn::solved(game) ? "Solved in " : "Moves ");
  end = put(end, game.moves);
  end = put(end, hn::solved(game) ? " moves, fewest " : "  ·  Fewest ");
  put(end, hn::minMoves(game.discs));
  host->text(rect(content.x, content.y + 8, content.w, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsY = content.y + content.h - kButtonHeight;
  const int baseY = buttonsY - 2 * kGap;
  const int poleTop = baseY - hn::MAX_DISCS * kDiscHeight - 24;
  const int boardTop = poleTop - kDiscHeight - 24;
  const int pegWidth = content.w / hn::PEGS;
  host->fill(rect(content.x, baseY, content.w, 6), true);
  for (int peg = 0; peg < hn::PEGS; ++peg) {
    const int left = content.x + peg * pegWidth;
    const int center = left + pegWidth / 2;
    host->fill(rect(center - 3, poleTop, 6, baseY - poleTop), true);
    for (int i = 0; i < game.n[peg]; ++i) {
      const bool lifted = game.held == peg && i == game.n[peg] - 1;
      const int width = discWidth(game.peg[peg][i], pegWidth);
      const int top = lifted ? poleTop - kDiscHeight - 12 : baseY - (i + 1) * kDiscHeight;
      const StickyRect disc = rect(center - width / 2, top + 2, width, kDiscHeight - 4);
      // The lifted disc is drawn hollow, so it is clear which one moves next.
      host->fill(disc, !lifted);
      if (lifted) host->frame(disc);
    }
    host->hit(rect(left, boardTop, pegWidth, baseY - boardTop + 6), kPeg, peg);
  }

  const int buttonWidth = (content.w - 2 * kGap) / 3;
  char discsLabel[16];
  put(put(discsLabel, "DISCS "), discs);
  host->button(rect(content.x, buttonsY, buttonWidth, kButtonHeight), "UNDO", kUndo, 0, false);
  host->button(rect(content.x + buttonWidth + kGap, buttonsY, buttonWidth, kButtonHeight), "RESTART", kRestart, 0,
               false);
  host->button(rect(content.x + 2 * (buttonWidth + kGap), buttonsY, buttonWidth, kButtonHeight), discsLabel, kDiscs, 0,
               false);
}

void action(const int id, const int value, bool) {
  switch (id) {
    case kPeg:
      if (hn::solved(game) || !hn::tap(game, value)) return;
      break;
    case kUndo:
      if (!hn::undo(game)) return;
      break;
    case kRestart:
      hn::reset(game, discs);
      break;
    case kDiscs:
      discs = discs >= hn::MAX_DISCS ? hn::MIN_DISCS : discs + 1;
      // A game already in progress keeps its stack, and the new count applies on Restart.
      if (game.moves == 0) hn::reset(game, discs);
      break;
    default:
      return;
  }
  save();
  host->refresh();
}

// Back puts a lifted disc down before it leaves the game.
bool back() {
  if (game.held < 0) return false;
  game.held = -1;
  host->refresh();
  return true;
}

void stop() { save(); }

const StickyApp kApp = {
    1, "tower-of-hanoi", "Tower of Hanoi", STICKY_APP_VERSION("1.0.1"), start, build, action, nullptr, nullptr, back,
    stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");
STICKY_APP_TITLE("Tower of Hanoi");

// The icon sticky-toybox draws for its Hanoi tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFE7FFFFFFE7FFFFFFE7FFF"
    "FFFE7FFFFFFE7FFFFFF00FFFFFF00FFFFFF00FFFFFF00FFFFFFE7FFFFF8001FF"
    "FF8001FFFF8001FFFF8001FFFFFE7FFFFC00003FFC00003FFC00003FFC00003F"
    "FC00003FFFFE7FFFF0000007F0000007FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
