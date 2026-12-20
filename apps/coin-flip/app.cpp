// Coin Flip for Sticky CrossNext, after the Coin tool in z4b333's sticky-toybox (tool_coin.h). The
// tool keeps its flips inside its screen code, so the flip and the tally are written again here,
// with the same 1, 5 and 10 coin flips and the same heads and tails tally.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kFlip = 1, kReset };

constexpr int kMaxBatch = 10;
constexpr int kButtonHeight = 64;
constexpr int kGap = 12;

struct Tally {
  uint32_t heads;
  uint32_t tails;
};

const StickyHost* host = nullptr;
kit::Random random;
Tally tally;
bool last[kMaxBatch];
int lastCount = 0;
// Reset asks for a second tap, so one stray tap does not clear the tally.
bool resetArmed = false;

void save() { host->save("tally", &tally, sizeof(tally)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (!host->load("tally", &tally, sizeof(tally), &length) || length != sizeof(tally)) tally = Tally{};
}

void coin(const int cx, const int cy, const int radius, const bool heads) {
  host->disc(cx, cy, radius, true);
  // Heads is solid and tails is a ring with a T, so a row of coins reads at a glance.
  if (heads) return;
  host->disc(cx, cy, radius - radius / 6 - 2, false);
  host->text(rect(cx - radius, cy - radius / 2, 2 * radius, radius), "T", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
}

void build() {
  host->header("COIN FLIP");
  const StickyRect content = host->content();
  const int buttonsTop = content.y + content.h - 2 * kButtonHeight - kGap;
  const int tallyTop = buttonsTop - kGap - 48;
  const StickyRect stage = rect(content.x, content.y, content.w, tallyTop - kGap - content.y);

  if (lastCount == 1) {
    const int radius = (stage.w < stage.h ? stage.w : stage.h) / 2 - 16;
    coin(stage.x + stage.w / 2, stage.y + stage.h / 2 - 20, radius, last[0]);
    host->text(rect(stage.x, stage.y + stage.h - 40, stage.w, 40), last[0] ? "HEADS" : "TAILS", STICKY_FONT_TITLE,
               STICKY_ALIGN_CENTER);
  } else if (lastCount > 1) {
    const int perRow = 5;
    const int step = stage.w / perRow;
    const int rows = (lastCount + perRow - 1) / perRow;
    for (int i = 0; i < lastCount; ++i)
      coin(stage.x + (i % perRow) * step + step / 2,
           stage.y + stage.h / 2 - (rows - 1) * step / 2 + (i / perRow) * step, step / 2 - 8, last[i]);
  } else {
    host->text(stage, "Tap Flip", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  }
  host->hit(stage, kFlip, 1);

  char line[64];
  const uint32_t total = tally.heads + tally.tails;
  char* end = put(put(put(put(line, "Heads "), static_cast<int>(tally.heads)), "  ·  Tails "),
                  static_cast<int>(tally.tails));
  if (total) put(put(put(end, "  ·  "), static_cast<int>(tally.heads * 100 / total)), "% heads");
  host->text(rect(content.x, tallyTop, content.w, 48), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int third = (content.w - 2 * kGap) / 3;
  host->button(rect(content.x, buttonsTop, third, kButtonHeight), "FLIP", kFlip, 1, true);
  host->button(rect(content.x + third + kGap, buttonsTop, third, kButtonHeight), "FLIP 5", kFlip, 5, false);
  host->button(rect(content.x + 2 * (third + kGap), buttonsTop, third, kButtonHeight), "FLIP 10", kFlip, 10, false);
  host->button(rect(content.x, buttonsTop + kButtonHeight + kGap, content.w, kButtonHeight),
               resetArmed ? "TAP AGAIN TO RESET" : "RESET THE TALLY", kReset, 0, resetArmed);
}

void action(const int id, const int value, bool) {
  if (id == kFlip) {
    resetArmed = false;
    lastCount = value < 1 ? 1 : value > kMaxBatch ? kMaxBatch : value;
    for (int i = 0; i < lastCount; ++i) {
      last[i] = random() & 1u;
      ++(last[i] ? tally.heads : tally.tails);
    }
    save();
  } else if (id == kReset) {
    if (!resetArmed) {
      resetArmed = true;
      host->refresh();
      return;
    }
    resetArmed = false;
    tally = Tally{};
    lastCount = 0;
    save();
  } else {
    return;
  }
  host->refresh();
}

// The side buttons flip one coin.
void nav(int) { action(kFlip, 1, false); }

const StickyApp kApp = {
    1, "coin-flip", "Coin Flip", STICKY_APP_VERSION("1.0.2"), start, build, action, nav, nullptr, nullptr, nullptr,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// The icon sticky-toybox draws for its Coin tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF7FFFFFE003FFFFC001FF"
    "FF07F07FFF1FFC7FFE3F7E3FFC380E1FFC70071FF863E30FF8C3E18FF8C7F18F"
    "F8C7F18FF8C7F18FF8C3E18FF863E30FFC70071FFC380E1FFE3F7E3FFF1FFC7F"
    "FF07F07FFFC001FFFFE003FFFFFF7FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
