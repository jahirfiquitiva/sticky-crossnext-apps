// Think Alike for Sticky CrossNext. The questions, the file parser, the shuffle and the save
// are thinkalike_questions.cpp, thinkalike_deck.h and thinkalike_save.cpp from Srijith's
// PocketPlay, included unchanged from the pinned checkout in sources/. This file only shows a
// question and turns taps into the next one. Answers and points stay on paper, as in
// PocketPlay.

// libstdc++ keeps std::string's functions in its own library, which apps cannot link, unless
// assertions are on. We include PocketPlay's files here so they are built with them too.
#define _GLIBCXX_ASSERTIONS

#include "StickyAppApi.h"
#include "pocketplay/src/games/thinkalike/thinkalike_questions.cpp"
#include "pocketplay/src/games/thinkalike/thinkalike_save.cpp"
#include "sticky_kit.h"
#include "sticky_new.h"

// PocketPlay's starter questions, built into the app because apps can only read files in their
// own folder. The path is from the repository root, where the build runs.
extern "C" const uint8_t kStarter[];
extern "C" const uint8_t kStarterEnd[];
asm(R"(
  .section .rodata.thinkalike_starter,"a"
  .globl kStarter
  .hidden kStarter
kStarter:
  .incbin "sources/pocketplay/src/games/thinkalike/questions.txt"
  .globl kStarterEnd
  .hidden kStarterEnd
kStarterEnd:
  .previous
)");

namespace {

using kit::put;
using kit::rect;

namespace ta = thinkalike;

enum Action { kNext = 1, kNew };

constexpr int kStatusHeight = 36;
constexpr int kButtonHeight = 64;
constexpr int kGap = 12;
constexpr int kPadding = 24;
constexpr int kQuestionLines = 10;

const StickyHost* host = nullptr;
// Created in start, because they need the allocation functions in sticky_new.h.
ta::Questions* questions = nullptr;
std::vector<uint16_t>* order = nullptr;
ta::Saved saved;
bool custom = false;

void save() {
  uint8_t data[1 + ta::SAVE_BYTES];
  data[0] = ta::SAVE_VERSION;
  host->save("deck", data, 1 + ta::pack(saved, data + 1));
}

void shuffle() {
  saved.deck = ta::shuffled(host->millis(), static_cast<uint16_t>(questions->list.size()));
  *order = ta::order(saved.deck);
}

// A questions.txt in the app's folder replaces the starter questions, like the file PocketPlay
// reads from the card. The deck carries on unless the questions changed.
void start(const StickyHost* stickyHost) {
  host = stickyHost;
  questions = new ta::Questions();
  order = new std::vector<uint16_t>();
  std::vector<uint8_t> file(ta::MAX_FILE_BYTES);
  uint32_t length = 0;
  if (host->load("questions.txt", file.data(), ta::MAX_FILE_BYTES, &length)) {
    *questions = ta::parse(file.data(), length);
    custom = !questions->list.empty();
  }
  const uint8_t* data = custom ? file.data() : kStarter;
  const size_t size = custom ? length : static_cast<size_t>(kStarterEnd - kStarter);
  if (!custom) *questions = ta::parse(data, size);
  const uint32_t sum = ta::checksum(data, size);

  uint8_t bytes[1 + ta::SAVE_BYTES];
  if (host->load("deck", bytes, sizeof(bytes), &length) && length > 1 &&
      ta::unpack(bytes[0], bytes + 1, length - 1, saved) && saved.deck.count == questions->list.size() &&
      saved.fileSum == sum) {
    *order = ta::order(saved.deck);
    return;
  }
  saved.fileSum = sum;
  shuffle();
}

void build() {
  host->header("THINK ALIKE");
  const StickyRect content = host->content();

  char line[48];
  char* end = put(put(put(line, saved.deck.drawn), "/"), saved.deck.count);
  if (custom) put(end, "  ·  Your questions");
  host->text(rect(content.x, content.y, content.w, kStatusHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int cardTop = content.y + kStatusHeight + kGap;
  const StickyRect card = rect(content.x, cardTop, content.w, buttonsTop - kGap - cardTop);
  host->frame(card);
  const std::string& question = questions->list[(*order)[saved.deck.drawn - 1]];
  host->paragraph(rect(card.x + kPadding, card.y + kPadding, card.w - 2 * kPadding, card.h - 2 * kPadding),
                  question.c_str(), STICKY_FONT_TITLE, STICKY_ALIGN_CENTER, kQuestionLines);

  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, buttonsTop, half, kButtonHeight), "NEW GAME", kNew, 0, ta::finished(saved.deck));
  if (!ta::finished(saved.deck))
    host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "NEXT QUESTION", kNext, 0, true);
  else
    host->text(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "All questions asked", STICKY_FONT_SMALL,
               STICKY_ALIGN_CENTER);
}

void action(const int id, int, bool) {
  if (id == kNext) {
    if (!ta::next(saved.deck)) return;
  } else if (id == kNew) {
    shuffle();
  } else {
    return;
  }
  save();
  host->refresh();
}

// The side buttons show the next question, like PocketPlay's Down button.
void nav(int) { action(kNext, 0, false); }

void stop() {
  save();
  delete questions;
  delete order;
  questions = nullptr;
  order = nullptr;
}

// Version 2 for paragraph, which fits a long question on more than two lines.
const StickyApp kApp = {
    2,
    "think-alike",
    "Think Alike",
    STICKY_APP_VERSION("1.0.2"),
    start,
    build,
    action,
    nav,
    nullptr,
    nullptr,
    stop,
    nullptr,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's thinkalike_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFE0001FFFC0001FFFCFFF8FFFCFFFCFFFCFFFCFFFCFFFCFFF"
    "CFFFCFFFCFFFCFFFCFFFCFFFCFFFCE07CFFF8E03CFFF0FF3CE001FF3CC003FF3"
    "C8FFFFF3C1FFFFF3C3FFFFF3C7F3FFF3CFF3FFF3FFF1FFF3FFF1FFF3FFF80073"
    "FFFC0033FFFFFF13FFFFFF83FFFFFFC3FFFFFFE3FFFFFFF3FFFFFFFFFFFFFFFF");
