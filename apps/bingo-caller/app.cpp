// Bingo Caller for Sticky CrossNext. The calls and the shuffling are Srijith's
// bingocaller_rules.h from PocketPlay, included unchanged from the pinned checkout in sources/.
// This file only draws the board and turns taps into calls.

#include "StickyAppApi.h"
#include "pocketplay/src/games/bingocaller/bingocaller_rules.h"
#include "sticky_kit.h"

namespace {

namespace bc = bingocaller;
using kit::put;
using kit::rect;

enum Action { kCall = 1, kNew, kMode, kBoard };

constexpr int kButtonHeight = 64;
constexpr int kBigHeight = 120;
constexpr int kGap = 12;
constexpr int kColumns = 10;

const StickyHost* host = nullptr;
bc::State state;
bc::Source source;
// New Game asks for a second tap, so one stray tap does not throw away the calls.
bool newArmed = false;

void save() { host->save("state", &state, sizeof(state)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  source.stir(host->millis());
  uint32_t length = 0;
  if (host->load("state", &state, sizeof(state), &length) && length == sizeof(state) && state.mode < bc::kModes &&
      state.count <= bc::balls(state))
    return;
  bc::start(state, 1);
}

char* ballName(char* out, const int number) {
  const char letter = bc::letter(state, number);
  if (letter) {
    *out++ = letter;
    *out++ = ' ';
  }
  return put(out, number);
}

void build() {
  host->header("BINGO CALLER");
  const StickyRect content = host->content();

  char line[48];
  char* end = put(put(put(line, "Called "), state.count), " of ");
  put(put(end, bc::balls(state)), " balls");
  host->text(rect(content.x, content.y, content.w, 36), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const StickyRect big = rect(content.x, content.y + 40, content.w, kBigHeight);
  host->frame(big);
  if (state.count) {
    ballName(line, bc::last(state));
    host->text(big, line, STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  } else {
    host->text(big, "Tap Call", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  }

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int boardTop = big.y + big.h + kGap;
  const int rows = (bc::balls(state) + kColumns - 1) / kColumns;
  const int cellWidth = content.w / kColumns;
  const int cellHeight = (buttonsTop - kGap - boardTop) / rows;
  for (int number = 1; number <= bc::balls(state); ++number) {
    const StickyRect cell = rect(content.x + ((number - 1) % kColumns) * cellWidth,
                                 boardTop + ((number - 1) / kColumns) * cellHeight, cellWidth - 2, cellHeight - 2);
    put(line, number);
    // Called numbers are filled, so the board reads at a glance.
    if (bc::isCalled(state, number))
      host->button(cell, line, kBoard, number, true);
    else
      host->text(cell, line, STICKY_FONT_SMALL, STICKY_ALIGN_CENTER);
  }

  const int third = (content.w - 2 * kGap) / 3;
  put(put(line, "BALLS "), bc::balls(state));
  // The ball count changes only before the first call.
  if (state.count == 0) host->button(rect(content.x, buttonsTop, third, kButtonHeight), line, kMode, 0, false);
  else host->button(rect(content.x, buttonsTop, third, kButtonHeight), newArmed ? "SURE?" : "NEW GAME", kNew, 0, newArmed);
  host->button(rect(content.x + third + kGap, buttonsTop, 2 * third + kGap, kButtonHeight),
               bc::finished(state) ? "ALL CALLED" : "CALL", kCall, 0, !bc::finished(state));
}

void action(const int id, int, bool) {
  if (id == kBoard) return;
  if (id != kNew) newArmed = false;
  switch (id) {
    case kCall:
      if (!bc::call(state, source, host->millis())) return;
      break;
    case kMode:
      bc::start(state, (state.mode + 1) % bc::kModes);
      break;
    case kNew:
      if (!newArmed) {
        newArmed = true;
        host->refresh();
        return;
      }
      newArmed = false;
      bc::start(state, state.mode);
      break;
    default:
      return;
  }
  save();
  host->refresh();
}

// The side buttons call the next ball.
void nav(int) { action(kCall, 0, false); }

void stop() { save(); }

const StickyApp kApp = {
    1, "bingo-caller", "Bingo Caller", STICKY_APP_VERSION("1.0.2"), start, build, action, nav,
    nullptr, nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's bingocaller_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFF000000FE0000007E3FE7FC7E7FE7FE7E7FE7FE7"
    "E7FE7FE7E7FE7FE7E7FE7FE7E7FE7FE7E7FE7FE7E7FE7FE7E7FE7FE7E0000007"
    "E0000007E7FE7FFFE7FE7FFFE7FE7FFFE7FE7FFFE7FE7FFBE7FE7FF1E7FE7FE3"
    "E7FE73C7E7FE718FE3FE781FE0007C3FF0007E7FFFFFFFFFFFFFFFFFFFFFFFFF");
