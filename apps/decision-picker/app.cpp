// Decision Picker for Sticky CrossNext, after the Decision Picker tool in z4b333's sticky-toybox
// (tool_picker.h). The tool's list code needs Arduino's String and its own file helpers, so the
// list and the pick are written again here. Choices are typed with the firmware's keyboard, which
// came in app interface version 2.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kAdd = 1, kPick, kItem, kPage };

// The same limits as sticky-toybox's picker_list.h: 50 choices of up to 20 characters.
constexpr int kMaxItems = 50;
constexpr int kMaxChars = 20;
constexpr int kButtonHeight = 64;
constexpr int kRowHeight = 52;
constexpr int kGap = 12;

struct List {
  uint8_t count;
  char items[kMaxItems][kMaxChars * 3 + 1];
};

const StickyHost* host = nullptr;
kit::Random random;
List list;
int picked = -1;
int page = 0;

void save() { host->save("list", &list, sizeof(list)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (!host->load("list", &list, sizeof(list), &length) || length != sizeof(list) || list.count > kMaxItems)
    list = List{};
}

int rowsPerPage(const StickyRect& area) { return area.h / kRowHeight; }

void build() {
  host->header("DECISION PICKER");
  const StickyRect content = host->content();
  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int resultTop = content.y;
  const int resultHeight = 96;
  const StickyRect result = rect(content.x, resultTop, content.w, resultHeight);
  host->frame(result);
  if (picked >= 0 && picked < list.count)
    host->paragraph(result, list.items[picked], STICKY_FONT_TITLE, STICKY_ALIGN_CENTER, 2);
  else
    host->paragraph(result, list.count < 2 ? "Add at least two choices" : "Tap Pick", STICKY_FONT_BODY,
                    STICKY_ALIGN_CENTER, 2);

  const StickyRect rows = rect(content.x, resultTop + resultHeight + kGap, content.w,
                               buttonsTop - kGap - (resultTop + resultHeight + kGap) - kButtonHeight);
  const int perPage = rowsPerPage(rows);
  const int pages = list.count ? (list.count + perPage - 1) / perPage : 1;
  if (page >= pages) page = pages - 1;
  for (int i = page * perPage; i < list.count && i < (page + 1) * perPage; ++i) {
    const StickyRect row = rect(rows.x, rows.y + (i - page * perPage) * kRowHeight, rows.w, kRowHeight);
    host->text(rect(row.x + 8, row.y, row.w - 16, row.h), list.items[i], STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
    host->fill(rect(row.x, row.y + row.h - 1, row.w, 1), true);
    host->hit(row, kItem, i);
  }
  if (!list.count)
    host->paragraph(rows, "Your choices show here. Hold a choice to delete it.", STICKY_FONT_SMALL,
                    STICKY_ALIGN_CENTER, 3);

  char label[24];
  const int third = (content.w - 2 * kGap) / 3;
  const int pagerTop = rows.y + rows.h;
  if (pages > 1) {
    host->button(rect(content.x, pagerTop, third, kButtonHeight - kGap), "<", kPage, -1, false);
    put(put(put(label, page + 1), " / "), pages);
    host->text(rect(content.x + third + kGap, pagerTop, third, kButtonHeight - kGap), label, STICKY_FONT_SMALL,
               STICKY_ALIGN_CENTER);
    host->button(rect(content.x + 2 * (third + kGap), pagerTop, third, kButtonHeight - kGap), ">", kPage, 1, false);
  }
  const int half = (content.w - kGap) / 2;
  if (list.count < kMaxItems)
    host->button(rect(content.x, buttonsTop, half, kButtonHeight), "ADD CHOICE", kAdd, 0, false);
  host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "PICK", kPick, 0, list.count >= 2);
}

void action(const int id, const int value, const bool longPress) {
  switch (id) {
    case kAdd:
      host->ask_text("Add a choice", "", kMaxChars, kAdd);
      return;
    case kPick:
      if (list.count < 2) return;
      picked = static_cast<int>(random() % list.count);
      break;
    case kItem:
      // A long press deletes the choice. A plain tap does nothing, so a list cannot be emptied by accident.
      if (!longPress || value >= list.count) return;
      for (int i = value; i < list.count - 1; ++i)
        for (int c = 0; c <= kMaxChars * 3; ++c) list.items[i][c] = list.items[i + 1][c];
      --list.count;
      picked = -1;
      save();
      break;
    case kPage:
      page += value;
      if (page < 0) page = 0;
      break;
    default:
      return;
  }
  host->refresh();
}

void textEntered(const int id, const char* text) {
  if (id != kAdd || list.count >= kMaxItems) return;
  while (*text == ' ') ++text;
  if (!*text) return;
  char* out = list.items[list.count];
  int bytes = 0;
  while (*text && bytes < kMaxChars * 3) out[bytes++] = *text++;
  out[bytes] = 0;
  ++list.count;
  picked = -1;
  save();
  host->refresh();
}

// The side buttons pick, as the original's side button does.
void nav(int) { action(kPick, 0, false); }

const StickyApp kApp = {
    2, "decision-picker", "Decision Picker", STICKY_APP_VERSION("1.0.1"), start, build, action,
    nav, nullptr, nullptr, nullptr, textEntered,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// The icon sticky-toybox draws for its Picker tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF80007"
    "FFF80007FFFFFFFFFFFFFFFFFFFFFFFFF7FFFFFFF3FFFFFFF0FFFFFFF0780007"
    "F0180007F03FFFFFF0FFFFFFF1FFFFFFF7FFFFFFFFFFFFFFFFFFFFFFFFF80007"
    "FFF80007FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
