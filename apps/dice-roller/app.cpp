// Dice Roller for Sticky CrossNext. The fair roll and the count are diceroller_rules.h and
// diceroller_save.cpp from Srijith's PocketPlay, included unchanged from the pinned checkout in
// sources/. This file only draws the dice and turns taps into rolls.

#include "StickyAppApi.h"
#include "pocketplay/src/games/diceroller/diceroller_save.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

namespace dr = diceroller;

enum Action { kRoll = 1, kReset, kCount };

constexpr int kButtonHeight = 64;
constexpr int kGap = 12;
constexpr int kDieGap = 24;
constexpr int kTotalHeight = 72;
constexpr int kCountHeight = 40;

// The pips of each face, as (column, row) from -1 to 1, in the standard layout.
struct Pip {
  int8_t x, y;
};
constexpr Pip kPips[dr::kFaces][6] = {
    {{0, 0}},
    {{-1, -1}, {1, 1}},
    {{-1, -1}, {0, 0}, {1, 1}},
    {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}},
    {{-1, -1}, {1, -1}, {0, 0}, {-1, 1}, {1, 1}},
    {{-1, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {1, 1}},
};

const StickyHost* host = nullptr;
dr::Roll roll;
dr::Source source;
// PocketPlay always rolls two dice. With one, we roll both the same way and show the first.
uint8_t shown = dr::kDice;

// After a reset the save is empty, which loads as blank dice.
void save() {
  uint8_t data[1 + dr::SAVE_BYTES];
  data[0] = dr::SAVE_VERSION;
  host->save("roll", data, dr::rolled(roll) ? 1 + dr::pack(roll, data + 1) : 0);
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  source.stir(host->millis());
  uint8_t data[1 + dr::SAVE_BYTES];
  uint32_t length = 0;
  if (host->load("roll", data, sizeof(data), &length) && length > 1) dr::unpack(data[0], data + 1, length - 1, roll);
  uint8_t count = 0;
  if (host->load("dice", &count, 1, &length) && length == 1 && count >= 1 && count <= dr::kDice) shown = count;
}

// Before the first roll the dice are blank.
void drawDie(const int left, const int top, const int size, const int value) {
  host->frame(rect(left, top, size, size));
  host->frame(rect(left + 1, top + 1, size - 2, size - 2));
  const int offset = size * 27 / 100;
  for (int k = 0; k < value; ++k) {
    const Pip& pip = kPips[value - 1][k];
    host->disc(left + size / 2 + pip.x * offset, top + size / 2 + pip.y * offset, size / 10, true);
  }
}

void build() {
  host->header("DICE ROLLER");
  const StickyRect content = host->content();
  const int die = (content.w - kDieGap) / 2;
  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int groupHeight = die + 2 * kGap + kTotalHeight + kGap + kCountHeight;
  const int dieTop = content.y + (buttonsTop - kGap - content.y - groupHeight) / 2;
  const int totalTop = dieTop + die + 2 * kGap;
  const bool rolled = dr::rolled(roll);
  const int diceLeft = content.x + (content.w - shown * die - (shown - 1) * kDieGap) / 2;
  for (int d = 0; d < shown; ++d) drawDie(diceLeft + d * (die + kDieGap), dieTop, die, rolled ? roll.dice[d] : 0);

  char line[24];
  if (rolled)
    put(put(line, "Total "), shown == 1 ? roll.dice[0] : dr::total(roll));
  else
    put(line, "Tap Roll");
  host->frame(rect(content.x, totalTop, content.w, kTotalHeight));
  host->text(rect(content.x, totalTop, content.w, kTotalHeight), line, STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  put(put(line, "Rolls "), static_cast<int>(roll.rolls));
  host->text(rect(content.x, totalTop + kTotalHeight + kGap, content.w, kCountHeight), line, STICKY_FONT_BODY,
             STICKY_ALIGN_CENTER);

  const int third = (content.w - 2 * kGap) / 3;
  host->button(rect(content.x, buttonsTop, third, kButtonHeight), "RESET", kReset, 0, false);
  host->button(rect(content.x + third + kGap, buttonsTop, third, kButtonHeight), shown == 1 ? "1 DIE" : "2 DICE",
               kCount, 0, false);
  host->button(rect(content.x + 2 * (third + kGap), buttonsTop, third, kButtonHeight), "ROLL", kRoll, 0, true);
}

// PocketPlay mixes in the microsecond of the tap. The host only has milliseconds, which still
// depend on a person's timing.
void action(const int id, int, bool) {
  if (id == kRoll) {
    dr::roll(roll, source, host->millis());
  } else if (id == kReset && dr::rolled(roll)) {
    dr::reset(roll);
  } else if (id == kCount) {
    shown = shown == 1 ? dr::kDice : 1;
    host->save("dice", &shown, 1);
  } else {
    return;
  }
  save();
  host->refresh();
}

// The side buttons roll too, for rolling without looking, like PocketPlay's Down button.
void nav(int) { action(kRoll, 0, false); }

const StickyApp kApp = {
    1, "dice-roller", "Dice Roller", STICKY_APP_VERSION("1.1.0"), start, build, action, nav, nullptr, nullptr, nullptr,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's diceroller_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFC0001FFFC0001FFFCFFF9FFFC9FC9FFFC9FC9FFFCFFF9FFF"
    "CFFF9FFFCF9F9FFFCF9F9FFFCFFF9FFFCFF00003CFF00003C9F3FFF3C9F27FF3"
    "CFF27FF3C003FFF3C003FFF3FFF3FFF3FFF3F3F3FFF3F3F3FFF3FFF3FFF3FFF3"
    "FFF3FFF3FFF3FF93FFF3FF93FFF3FFF3FFF00003FFF00003FFFFFFFFFFFFFFFF");
