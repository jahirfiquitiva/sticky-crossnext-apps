// Book of Answers for Sticky CrossNext. The answers are limengdu's book_of_answers_answers.cpp from
// reTerminal_Sticky_Bunny, included unchanged from the pinned checkout in sources/. Its English
// answers come from DBinK's The-Book-of-Answers-Interpreter, under the Apache License 2.0. This
// file only draws the screen and picks an answer when asked.

#include "StickyAppApi.h"
#include "reTerminal_Sticky_Bunny/src/apps/book_of_answers/book_of_answers_answers.cpp"
#include "sticky_kit.h"

namespace {

using kit::rect;

enum Action { kBook = 1, kCrystal };

constexpr int kButtonHeight = 72;
constexpr int kGap = 12;
// A short pause before the answer, as the original's thinking frames give one.
constexpr uint32_t kThinkMs = 1200;

const StickyHost* host = nullptr;
kit::Random random;
const char* answer = nullptr;
bool crystal = false;
uint32_t revealAt = 0;

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
}

void build() {
  host->header("BOOK OF ANSWERS");
  const StickyRect content = host->content();
  const int buttonsTop = content.y + content.h - 2 * kButtonHeight - kGap;
  const StickyRect page = rect(content.x, content.y, content.w, buttonsTop - kGap - content.y);
  host->frame(page);
  const StickyRect inside = rect(page.x + 24, page.y + 24, page.w - 48, page.h - 48);
  if (revealAt) {
    host->text(inside, "Thinking...", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  } else if (answer) {
    if (crystal) host->disc(page.x + page.w / 2, page.y + page.h / 2, page.w / 3, false);
    host->text(inside, answer, STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  } else {
    host->text(inside, "Think of a question, then ask the book or the crystal ball.", STICKY_FONT_BODY,
               STICKY_ALIGN_CENTER);
  }
  host->button(rect(content.x, buttonsTop, content.w, kButtonHeight), "ASK THE BOOK", kBook, 0, true);
  host->button(rect(content.x, buttonsTop + kButtonHeight + kGap, content.w, kButtonHeight),
               "ASK THE CRYSTAL BALL  (YES / NO)", kCrystal, 0, false);
}

void action(const int id, int, bool) {
  if (revealAt || (id != kBook && id != kCrystal)) return;
  crystal = id == kCrystal;
  answer = crystal ? book_crystal_answer(random() % book_crystal_answer_count())
                   : book_message_answer(random() % book_message_answer_count()).text;
  revealAt = host->millis() + kThinkMs;
  if (!revealAt) revealAt = 1;
  host->refresh();
}

void tick(const uint32_t now) {
  if (!revealAt || static_cast<int32_t>(now - revealAt) < 0) return;
  revealAt = 0;
  host->refresh();
}

const StickyApp kApp = {
    1, "book-of-answers", "Book of Answers", STICKY_APP_VERSION("1.0.1"), start, build, action,
    nullptr, tick, nullptr, nullptr,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// Lucide's book-open icon (ISC license), from icon.svg through scripts/app-icon.py.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFE003C007C0000003C7F00FE38FFC3FF18FFE7FF1"
    "8FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF1"
    "8FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF18FFE7FF1"
    "C0066003E0000007F000000FFFFC3FFFFFFE7FFFFFFFFFFFFFFFFFFFFFFFFFFF");
