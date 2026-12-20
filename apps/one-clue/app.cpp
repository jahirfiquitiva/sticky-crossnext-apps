// One Clue for Sticky CrossNext. The 110 word cards and the shuffle are Srijith's
// oneclue_cards.h and oneclue_deck.h from PocketPlay, included unchanged from the pinned checkout
// in sources/. This file only shows a card and turns taps into the next one. Clues, guesses and
// the score stay on paper, as in PocketPlay.

#include "StickyAppApi.h"
#include "pocketplay/src/games/oneclue/oneclue_deck.h"
#include "sticky_kit.h"

namespace {

namespace oc = oneclue;
using kit::put;
using kit::rect;

enum Action { kNext = 1, kNew };

constexpr int kButtonHeight = 64;
constexpr int kGap = 12;

const StickyHost* host = nullptr;
oc::Deck deck;

void save() { host->save("deck", &deck, sizeof(deck)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (host->load("deck", &deck, sizeof(deck), &length) && length == sizeof(deck) && deck.drawn >= 1 &&
      deck.drawn <= oc::kCards)
    return;
  oc::shuffle(deck, host->millis());
}

void build() {
  host->header("ONE CLUE");
  const StickyRect content = host->content();

  char line[48];
  put(put(put(put(line, "Card "), deck.drawn), "/"), oc::kCards);
  host->text(rect(content.x, content.y, content.w, 36), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const StickyRect card = rect(content.x, content.y + 48, content.w, buttonsTop - kGap - (content.y + 48));
  host->frame(card);
  const int row = card.h / oc::kWords;
  const char* const* words = oc::CARDS[oc::current(deck)];
  for (int i = 0; i < oc::kWords; ++i) {
    char number[4];
    put(number, i + 1);
    host->text(rect(card.x + 16, card.y + i * row, 48, row), number, STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
    host->text(rect(card.x + 64, card.y + i * row, card.w - 80, row), words[i], STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
    if (i) host->fill(rect(card.x + 16, card.y + i * row, card.w - 32, 1), true);
  }

  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, buttonsTop, half, kButtonHeight), "NEW GAME", kNew, 0, oc::finished(deck));
  if (!oc::finished(deck))
    host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "NEXT CARD", kNext, 0, true);
  else
    host->text(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "All cards shown", STICKY_FONT_SMALL,
               STICKY_ALIGN_CENTER);
}

void action(const int id, int, bool) {
  if (id == kNext) {
    if (!oc::next(deck)) return;
  } else if (id == kNew) {
    oc::shuffle(deck, host->millis());
  } else {
    return;
  }
  save();
  host->refresh();
}

// The side buttons turn over the next card, like PocketPlay's Down button.
void nav(int) { action(kNext, 0, false); }

void stop() { save(); }

const StickyApp kApp = {
    1, "one-clue", "One Clue", STICKY_APP_VERSION("1.0.2"), start, build, action, nav, nullptr,
    nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's oneclue_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFC00003FF800001FF3FFFFCFF3FFFFCFF33FFFCFF33000CFF33000CF"
    "F3FFFFCFF3FFFFCFF33FFFCFF33000CFF33000CFF3FFFFCFF3FFFFCFF33FFFCF"
    "F33000CFF33000CFF3FFFFCFF3FFFFCFF33FFFCFF33000CFF33000CFF3FFFFCF"
    "F3FFFFCFF33FFFCFF33000CFF33000CFF3FFFFCFF800001FFC00003FFFFFFFFF");
