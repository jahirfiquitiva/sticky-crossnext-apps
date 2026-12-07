// Geometry Tutor for Sticky CrossNext. The 21 lessons, their pages and the exercise generators,
// with their solvers, clues and worked solutions, are Tutor7 from the Sticky OS contributors'
// sticky-os, compiled unchanged from the pinned checkout in sources/ (sources.txt lists the
// files). This file only draws the lessons and turns taps into answers. It shows the lessons in
// English and leaves out the figures, which Sticky OS draws with its own graphics library.

#include "StickyAppApi.h"
#include "sticky-os/firmware/sticky-os/i18n.h"
#include "sticky-os/firmware/sticky-os/tutor7_lessons.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kLesson = 1, kListPage, kPage, kPractice, kOption, kHint, kNext, kList };
enum class View : uint8_t { List, Pages, Practice, Result };

constexpr int kButtonHeight = 60;
constexpr int kRowHeight = 60;
constexpr int kGap = 12;
constexpr int kMaxSlots = 32;
constexpr int kLang = L_EN;

const StickyHost* host = nullptr;
kit::Random random;
uint8_t best[kMaxSlots];  // each lesson's best practice score, as a percentage
View view = View::List;
int listPage = 0;
int lessonIndex = 0;
int page = 0;  // summary pages first, then the examples
int step = 0;
int score = 0;
int hint = 0;  // 0 none, then the first and second clue
int picked = -1;
t7::Exercise exercise;

// The fonts have no square root sign, so √2 is written sqrt(2) and √(a+b) sqrt(a+b).
const char* readable(const char* text) {
  static char out[1400];
  char* end = out;
  char* const last = out + sizeof(out) - 8;
  while (*text && end < last) {
    if (static_cast<uint8_t>(text[0]) == 0xE2 && static_cast<uint8_t>(text[1]) == 0x88 &&
        static_cast<uint8_t>(text[2]) == 0x9A) {
      text += 3;
      end = put(end, "sqrt");
      if (*text >= '0' && *text <= '9') {
        *end++ = '(';
        while (*text >= '0' && *text <= '9' && end < last) *end++ = *text++;
        *end++ = ')';
      }
      continue;
    }
    *end++ = *text++;
  }
  *end = 0;
  return out;
}

const t7::Lesson& lesson() { return t7::lesson(lessonIndex); }
const t7::LessonText& words() { return t7::lessonText(kLang, lesson().slot); }
int pageCount() { return lesson().nSummary + lesson().nExample; }

void save() { host->save("best", best, sizeof(best)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (!host->load("best", best, sizeof(best), &length) || length != sizeof(best))
    for (uint8_t& value : best) value = 0;
}

// Generators refuse some seeds, as Sticky OS's own screen expects, so a few are tried.
void makeExercise() {
  const t7::Step& s = lesson().steps[step];
  for (int attempt = 0; attempt < 32; ++attempt) {
    t7::Rng rng(random());
    if (t7::generate(s.kind, s.level, rng, exercise, kLang)) break;
  }
  hint = 0;
  picked = -1;
}

/**
 * Draws text with paragraphs split at '\n', each given room in proportion to its length.
 *
 * @param area Where the text goes.
 * @param text The text.
 * @param font Font for every paragraph.
 */
void prose(const StickyRect area, const char* text, const int font) {
  const char* clean = readable(text);
  int total = 0;
  for (const char* c = clean; *c; ++c) total += *c == '\n' ? 40 : 1;
  int y = area.y;
  const char* start = clean;
  char part[700];
  while (*start) {
    const char* stop = start;
    while (*stop && *stop != '\n') ++stop;
    int length = static_cast<int>(stop - start);
    if (length > static_cast<int>(sizeof(part)) - 1) length = sizeof(part) - 1;
    for (int i = 0; i < length; ++i) part[i] = start[i];
    part[length] = 0;
    const int height = area.h * (length + 40) / (total + 40);
    if (length) host->paragraph(rect(area.x, y, area.w, height), part, font, STICKY_ALIGN_LEFT, height / 24);
    y += height;
    start = *stop ? stop + 1 : stop;
  }
}

void buildList(const StickyRect content) {
  host->header("GEOMETRY TUTOR");
  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int perPage = (buttonsTop - kGap - content.y) / kRowHeight;
  const int pages = (t7::LESSON_COUNT + perPage - 1) / perPage;
  char line[96];
  for (int i = listPage * perPage; i < t7::LESSON_COUNT && i < (listPage + 1) * perPage; ++i) {
    const t7::Lesson& item = t7::lesson(i);
    const StickyRect row = rect(content.x, content.y + (i - listPage * perPage) * kRowHeight, content.w, kRowHeight);
    put(put(put(line, t7::lessonNumber(item.slot)), "  "), t7::lessonText(kLang, item.slot).name);
    host->text(rect(row.x + 8, row.y, row.w - 96, row.h), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
    if (item.slot < kMaxSlots && best[item.slot]) {
      put(put(line, best[item.slot]), "%");
      host->text(rect(row.x + row.w - 88, row.y, 80, row.h), line, STICKY_FONT_SMALL, STICKY_ALIGN_RIGHT);
    }
    host->fill(rect(row.x, row.y + row.h - 1, row.w, 1), true);
    host->hit(row, kLesson, i);
  }
  const int third = (content.w - 2 * kGap) / 3;
  if (listPage > 0) host->button(rect(content.x, buttonsTop, third, kButtonHeight), "<", kListPage, -1, false);
  put(put(put(line, listPage + 1), " / "), pages);
  host->text(rect(content.x + third + kGap, buttonsTop, third, kButtonHeight), line, STICKY_FONT_SMALL,
             STICKY_ALIGN_CENTER);
  if (listPage + 1 < pages)
    host->button(rect(content.x + 2 * (third + kGap), buttonsTop, third, kButtonHeight), ">", kListPage, 1, false);
}

void buildPages(const StickyRect content) {
  host->header(t7::lessonNumber(lesson().slot));
  const bool example = page >= lesson().nSummary;
  const t7::PageText& text = example ? words().example[page - lesson().nSummary] : words().summary[page];
  char line[64];
  put(put(put(put(line, example ? "Example  " : "Theory  "), page + 1), " / "), pageCount());
  host->text(rect(content.x, content.y, content.w, 32), line, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
  host->paragraph(rect(content.x, content.y + 32, content.w, 64), readable(text.title ? text.title : words().name),
                  STICKY_FONT_TITLE, STICKY_ALIGN_LEFT, 2);
  const int buttonsTop = content.y + content.h - kButtonHeight;
  prose(rect(content.x, content.y + 104, content.w, buttonsTop - kGap - content.y - 104), text.body, STICKY_FONT_SMALL);
  const int half = (content.w - kGap) / 2;
  if (page > 0) host->button(rect(content.x, buttonsTop, half, kButtonHeight), "BACK", kPage, -1, false);
  if (page + 1 < pageCount())
    host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "NEXT", kPage, 1, true);
  else
    host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "PRACTICE", kPractice, 0, true);
}
