// Higher or Lower for Sticky CrossNext. The deck, dealing and judging are z4b333's deck.h from
// sticky-toybox, included unchanged from the pinned checkout in sources/. The run itself follows
// sticky-toybox's tool_hilo.h, which keeps it inside its screen code, so it is written again here.

#include "StickyAppApi.h"
#include "sticky-toybox/toybox-core/src/tools/deck.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kHigher = 1, kLower, kAgain };

constexpr int kButtonHeight = 96;
constexpr int kStatusHeight = 40;
constexpr int kGap = 16;
constexpr uint8_t kNone = 0xFF;

struct Saved {
  cards::Deck deck;
  uint8_t shown;  // the card face up now
  uint8_t prev;   // the one before it, kNone at the start of a run
  int16_t streak;
  int16_t best;
  int8_t last;    // +1 right, -1 wrong, 0 a push or nothing yet
  uint8_t over;
};

const StickyHost* host = nullptr;
Saved saved;
kit::Random random;

void save() { host->save("state", &saved, sizeof(saved)); }

uint32_t next() { return random(); }

void restartRun() {
  saved.prev = kNone;
  saved.streak = 0;
  saved.last = 0;
  saved.over = 0;
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (host->load("state", &saved, sizeof(saved), &length) && length == sizeof(saved) && saved.deck.pos >= 1 &&
      saved.deck.pos <= cards::DECK && saved.shown < cards::DECK)
    return;
  saved = Saved{};
  cards::shuffle(saved.deck, next);
  saved.shown = static_cast<uint8_t>(cards::deal(saved.deck));
  restartRun();
}

void guess(const bool higher) {
  if (cards::left(saved.deck) == 0) cards::shuffle(saved.deck, next);
  const int card = cards::deal(saved.deck);
  saved.last = static_cast<int8_t>(cards::judge(saved.shown, card, higher));
  saved.prev = saved.shown;
  saved.shown = static_cast<uint8_t>(card);
  if (saved.last > 0 && ++saved.streak > saved.best) saved.best = saved.streak;
  if (saved.last < 0) saved.over = 1;
}

void build() {
  host->header("HIGHER OR LOWER");
  const StickyRect content = host->content();

  char line[64];
  put(put(put(put(put(put(line, "Streak "), saved.streak), "  ·  Best "), saved.best), "  ·  Cards left "),
      cards::left(saved.deck));
  host->text(rect(content.x, content.y, content.w, kStatusHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int messageTop = buttonsTop - kGap - 40;
  const int cardsTop = content.y + kStatusHeight + kGap;
  const int cardHeight = messageTop - kGap - cardsTop;
  const int cardWidth = cardHeight * 3 / 4 < content.w * 3 / 5 ? cardHeight * 3 / 4 : content.w * 3 / 5;
  kit::card(host, rect(content.x + content.w - cardWidth, cardsTop, cardWidth, cardHeight), saved.shown);
  if (saved.prev != kNone) {
    const int smallWidth = content.w - cardWidth - kGap;
    host->text(rect(content.x, cardsTop + cardHeight / 4 - 36, smallWidth, 32), "WAS", STICKY_FONT_SMALL,
               STICKY_ALIGN_LEFT);
    kit::card(host, rect(content.x, cardsTop + cardHeight / 4, smallWidth, smallWidth * 4 / 3), saved.prev);
  }

  const char* message = saved.last > 0 ? "Right!"
                        : saved.last < 0 ? "Wrong, the run is over"
                        : saved.prev != kNone ? "Same rank, a push"
                                              : "Higher or lower?";
  host->text(rect(content.x, messageTop, content.w, 40), message, STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);

  if (saved.over) {
    host->button(rect(content.x, buttonsTop, content.w, kButtonHeight), "PLAY AGAIN", kAgain, 0, true);
    return;
  }
  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, buttonsTop, half, kButtonHeight), "HIGHER", kHigher, 0, false);
  host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "LOWER", kLower, 0, false);
}

void action(const int id, int, bool) {
  if (id == kAgain && saved.over)
    restartRun();
  else if ((id == kHigher || id == kLower) && !saved.over)
    guess(id == kHigher);
  else
    return;
  save();
  host->refresh();
}

// The side buttons guess too: previous for higher, next for lower.
void nav(const int amount) {
  if (saved.over) return;
  guess(amount < 0);
  save();
  host->refresh();
}

void stop() { save(); }

const StickyApp kApp = {
    1, "higher-or-lower", "Higher or Lower", STICKY_APP_VERSION("1.0.1"), start, build, action,
    nav, nullptr, nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon sticky-toybox draws for its Higher Lower tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFE00FFFFF8003FFFF1FF1FFF"
    "F3FF9FFFF3FF9E3FF3FF9C1FF3FF9C0FF3FF988FF3FF91C7F3FF9FFFF3FF9FFF"
    "F3FF9FFFF3FF9FFFF3FF9FFFF3FF91C7F3FF988FF3FF9C0FF3FF9C1FF3FF9E3F"
    "F1FF1FFFF8003FFFFE00FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
