// Blackjack for Sticky CrossNext. The table, dealer and payouts are z4b333's blackjack_rules.h
// from sticky-toybox, included unchanged from the pinned checkout in sources/. This file only
// draws the table and turns taps into bets and moves.

#include "StickyAppApi.h"
#include "sticky-toybox/toybox-core/src/tools/blackjack_rules.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kBet = 1, kHit, kStand, kDouble, kRefill };

constexpr int kButtonHeight = 64;
constexpr int kLabelHeight = 36;
constexpr int kGap = 12;

const StickyHost* host = nullptr;
bj::Table table;
kit::Random random;

uint32_t next() { return random(); }

void save() { host->save("table", &table, sizeof(table)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (host->load("table", &table, sizeof(table), &length) && length == sizeof(table) && table.phase <= bj::DEALER &&
      table.you.n <= bj::MAX_CARDS && table.dealer.n <= bj::MAX_CARDS)
    return;
  bj::reset(table, next);
}

/**
 * @param hand Cards to draw, overlapping when they do not fit side by side.
 * @param top Top edge of the row.
 * @param area Content area, for the row's width.
 * @param height Card height.
 * @param hideSecond Whether the dealer's second card stays face down.
 */
void drawHand(const bj::Hand& hand, const int top, const StickyRect area, const int height, const bool hideSecond) {
  const int width = height * 3 / 4;
  const int step = hand.n > 1 && (hand.n - 1) * (width + kGap) + width > area.w
                       ? (area.w - width) / (hand.n - 1)
                       : width + kGap;
  for (int i = 0; i < hand.n; ++i) {
    const StickyRect card = rect(area.x + i * step, top, width, height);
    if (hideSecond && i == 1)
      kit::cardBack(host, card);
    else
      kit::card(host, card, hand.c[i]);
  }
}

const char* outcome() {
  switch (table.outcome) {
    case bj::BLACKJACK:
      return "Blackjack!";
    case bj::WIN:
      return "You win";
    case bj::PUSH:
      return "Push";
    default:
      return bj::bust(table.you) ? "Bust" : "Dealer wins";
  }
}

void build() {
  host->header("BLACKJACK");
  const StickyRect content = host->content();
  const bool playing = table.phase == bj::PLAYING;
  const bool dealt = table.you.n > 0;

  char line[64];
  char* end = put(put(line, "Chips "), table.chips);
  if (dealt) put(put(end, "  ·  Bet "), table.bet);
  host->text(rect(content.x, content.y, content.w, kLabelHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int messageTop = buttonsTop - kGap - kLabelHeight;
  const int handsTop = content.y + kLabelHeight + kGap;
  const int cardHeight = (messageTop - kGap - handsTop - 2 * kLabelHeight - kGap) / 2;
  if (dealt) {
    end = put(line, "DEALER");
    if (!playing) put(put(end, "  "), bj::value(table.dealer));
    host->text(rect(content.x, handsTop, content.w, kLabelHeight), line, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
    drawHand(table.dealer, handsTop + kLabelHeight, content, cardHeight, playing);
    const int youTop = handsTop + kLabelHeight + cardHeight + kGap;
    put(put(line, "YOU  "), bj::value(table.you));
    host->text(rect(content.x, youTop, content.w, kLabelHeight), line, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
    drawHand(table.you, youTop + kLabelHeight, content, cardHeight, false);
  }
  const char* message = playing ? "Hit, stand or double"
                        : table.phase == bj::DONE ? outcome()
                        : table.chips < bj::BETS[0] ? "Out of chips"
                                                    : "Place a bet to deal";
  host->text(rect(content.x, messageTop, content.w, kLabelHeight), message, STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);

  const int third = (content.w - 2 * kGap) / 3;
  auto button = [&](const int column, const char* label, const int id, const int value, const bool filled) {
    host->button(rect(content.x + column * (third + kGap), buttonsTop, third, kButtonHeight), label, id, value, filled);
  };
  if (playing) {
    button(0, "HIT", kHit, 0, false);
    button(1, "STAND", kStand, 0, false);
    if (bj::canDouble(table)) button(2, "DOUBLE", kDouble, 0, false);
    return;
  }
  if (table.chips < bj::BETS[0]) {
    host->button(rect(content.x, buttonsTop, content.w, kButtonHeight), "NEW 100 CHIPS", kRefill, 0, true);
    return;
  }
  for (int i = 0; i < 3; ++i) {
    char label[16];
    put(put(label, "BET "), bj::BETS[i]);
    if (table.chips >= bj::BETS[i]) button(i, label, kBet, bj::BETS[i], false);
  }
}

void action(const int id, const int value, bool) {
  switch (id) {
    case kBet:
      if (!bj::deal(table, value, next)) return;
      break;
    case kHit:
      bj::hit(table);
      break;
    case kStand:
      bj::stand(table);
      break;
    case kDouble:
      bj::doubleDown(table);
      break;
    case kRefill:
      bj::reset(table, next);
      break;
    default:
      return;
  }
  // The dealer plays out right away once it is their turn.
  bj::finishDealer(table);
  save();
  host->refresh();
}

void stop() { save(); }

const StickyApp kApp = {
    1, "blackjack", "Blackjack", STICKY_APP_VERSION("1.0.0"), start, build, action, nullptr, nullptr,
    nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon sticky-toybox draws for its Blackjack tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF007FFFFC001FFE00FF8F"
    "F801FFCFF1F9FFCFF3F9F7CFF3F9E3CFF3F9C1CFF3F9C0CFF3F98C4FF3F91E4F"
    "F3F98C4FF3F988CFF3F9C1CFF3F9E3CFF3F9F7CFF3F9FFCFF3F8FF8FF3FC001F"
    "F1FF007FF8007FFFFE01FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
