// Boring Feed for Sticky CrossNext: an endless feed to wear out the habit of swiping. Every post is
// a Game of Life board, grown from a random start for a random number of generations, with a
// caption that says nothing interesting. The same post number always shows the same board.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

constexpr int kCell = 8;
constexpr int kMaxCols = 64;
constexpr int kMaxRows = 80;
constexpr int kMaxGenerations = 120;
// How far a finger has to travel up or down to count as a swipe, in pixels.
constexpr int kSwipe = 60;
constexpr int kCaption = 96;

struct Feed {
  uint32_t post;
  uint32_t swipes;
};

const StickyHost* host = nullptr;
Feed feed{1, 0};
StickyRect board{};
int cols = 0, rows = 0;
bool cells[kMaxRows][kMaxCols];
bool next[kMaxRows][kMaxCols];
int generation = 0;
int alive = 0;
int touchStartY = 0;

uint32_t hash(uint32_t value) {
  value ^= value >> 16;
  value *= 0x7FEB352Du;
  value ^= value >> 15;
  value *= 0x846CA68Bu;
  return value ^ (value >> 16);
}

// The board wraps around its edges, so nothing dies just for reaching one.
void step() {
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < cols; ++x) {
      int neighbors = 0;
      for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
          if ((dx || dy) && cells[(y + dy + rows) % rows][(x + dx + cols) % cols]) ++neighbors;
      next[y][x] = neighbors == 3 || (neighbors == 2 && cells[y][x]);
    }
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < cols; ++x) cells[y][x] = next[y][x];
}

void growPost() {
  kit::Random random;
  random.seed(hash(feed.post));
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < cols; ++x) cells[y][x] = random() % 4 == 0;
  generation = 1 + static_cast<int>(random() % kMaxGenerations);
  for (int i = 0; i < generation; ++i) step();
  alive = 0;
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < cols; ++x) alive += cells[y][x];
}

void save() { host->save("feed", &feed, sizeof(feed)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (!host->load("feed", &feed, sizeof(feed), &length) || length != sizeof(feed) || feed.post == 0) feed = Feed{1, 0};
  const StickyRect content = host->content();
  cols = content.w / kCell < kMaxCols ? content.w / kCell : kMaxCols;
  rows = (content.h - kCaption) / kCell < kMaxRows ? (content.h - kCaption) / kCell : kMaxRows;
  board = rect(content.x + (content.w - cols * kCell) / 2, content.y, cols * kCell, rows * kCell);
  growPost();
}

void build() {
  host->header("BORING FEED");
  host->frame(board);
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < cols; ++x)
      if (cells[y][x]) host->fill(rect(board.x + x * kCell + 1, board.y + y * kCell + 1, kCell - 1, kCell - 1), true);

  const StickyRect content = host->content();
  const int captionY = board.y + board.h + 12;
  char line[96];
  *put(put(put(put(put(line, "Post "), static_cast<int>(feed.post)), ". Generation "), generation), ".") = '\0';
  host->text(rect(content.x, captionY, content.w, 36), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  *put(put(line, alive), alive == 1 ? " cell is alive. That is all." : " cells are alive. That is all.") = '\0';
  host->text(rect(content.x, captionY + 36, content.w, 32), line, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
  *put(put(line, "Swipes so far: "), static_cast<int>(feed.swipes)) = '\0';
  host->text(rect(content.x, captionY + 36, content.w, 32), line, STICKY_FONT_SMALL, STICKY_ALIGN_RIGHT);
}

void scroll(const int amount) {
  if (amount < 0 && feed.post == 1) return;
  feed.post += amount;
  ++feed.swipes;
  save();
  growPost();
  host->refresh();
}

void action(int, int, bool) {}

// Swiping up shows the next post, as in every feed, and swiping down goes back one.
void touch(const int phase, int16_t, const int16_t y) {
  if (phase == STICKY_TOUCH_DOWN) touchStartY = y;
  if (phase != STICKY_TOUCH_UP) return;
  if (touchStartY - y >= kSwipe) scroll(1);
  if (y - touchStartY >= kSwipe) scroll(-1);
}

// The side buttons scroll too.
void nav(const int amount) { scroll(amount > 0 ? 1 : -1); }

const StickyApp kApp = {
    3,       "boring-feed", "Boring Feed", STICKY_APP_VERSION("1.0.0"), start, build, action, nav, nullptr, nullptr,
    nullptr, nullptr,       touch,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");
