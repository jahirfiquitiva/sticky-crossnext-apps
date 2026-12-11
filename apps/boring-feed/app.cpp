// Boring Feed for Sticky CrossNext: an endless feed to wear out the habit of swiping. Every post
// looks like one in a photo feed, and its photo is a Game of Life board, grown from a random start
// for a random number of generations. The same post number always shows the same post.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kStats = 1, kCloseStats };

constexpr int kCell = 8;
constexpr int kMaxSide = 64;
constexpr int kMaxGenerations = 120;
// How far a finger has to travel up or down to count as a swipe, in pixels.
constexpr int kSwipe = 60;
constexpr int kTopRow = 64;
constexpr int kActionRow = 60;
constexpr int kLine = 34;

constexpr const char* kAccounts[] = {"grid.daily",    "still.life", "cell.watcher", "blinker.fan",
                                     "beige.squares", "slow.grid",  "plain.dots",   "conway.notes"};
constexpr const char* kCaptions[] = {
    "Some cells are alive. Most are not.",
    "Another grid. It looks like the last one.",
    "Nothing moved much today.",
    "These squares were here yesterday too.",
    "A few cells turned black, then some turned white.",
    "No caption needed. There is nothing to say.",
};

struct Feed {
  uint32_t post;
  uint32_t swipes;
};

const StickyHost* host = nullptr;
Feed feed{1, 0};
int side = 0;
bool cells[kMaxSide][kMaxSide];
bool next[kMaxSide][kMaxSide];
int generation = 0;
int alive = 0;
uint32_t traits = 0;
bool showStats = false;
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
  for (int y = 0; y < side; ++y)
    for (int x = 0; x < side; ++x) {
      int neighbors = 0;
      for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
          if ((dx || dy) && cells[(y + dy + side) % side][(x + dx + side) % side]) ++neighbors;
      next[y][x] = neighbors == 3 || (neighbors == 2 && cells[y][x]);
    }
  for (int y = 0; y < side; ++y)
    for (int x = 0; x < side; ++x) cells[y][x] = next[y][x];
}

void growPost() {
  kit::Random random;
  random.seed(hash(feed.post));
  for (int y = 0; y < side; ++y)
    for (int x = 0; x < side; ++x) cells[y][x] = random() % 4 == 0;
  generation = 1 + static_cast<int>(random() % kMaxGenerations);
  for (int i = 0; i < generation; ++i) step();
  alive = 0;
  for (int y = 0; y < side; ++y)
    for (int x = 0; x < side; ++x) alive += cells[y][x];
  traits = random();
}

void save() { host->save("feed", &feed, sizeof(feed)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (!host->load("feed", &feed, sizeof(feed), &length) || length != sizeof(feed) || feed.post == 0) feed = Feed{1, 0};
  const StickyRect content = host->content();
  const int room = content.h - kTopRow - kActionRow - 3 * kLine;
  side = (content.w < room ? content.w : room) / kCell;
  if (side > kMaxSide) side = kMaxSide;
  growPost();
}

// An outlined heart: two discs and a triangle filled black, then hollowed out in white.
void heart(const int cx, const int cy) {
  host->disc(cx - 7, cy - 5, 9, true);
  host->disc(cx + 7, cy - 5, 9, true);
  kit::triangle(host, cx - 15, cy - 2, cx + 15, cy - 2, cx, cy + 14);
  host->disc(cx - 7, cy - 5, 6, false);
  host->disc(cx + 7, cy - 5, 6, false);
  host->fill(rect(cx - 11, cy - 5, 22, 5), false);
  host->fill(rect(cx - 8, cy, 16, 4), false);
  host->fill(rect(cx - 4, cy + 4, 8, 4), false);
}

void comment(const int cx, const int cy) {
  host->disc(cx, cy, 14, true);
  host->disc(cx, cy, 11, false);
  kit::triangle(host, cx - 12, cy + 6, cx - 4, cy + 12, cx - 15, cy + 16);
}

void send(const int cx, const int cy) {
  host->line(cx - 14, cy - 12, cx + 14, cy - 12, 3);
  host->line(cx + 14, cy - 12, cx + 2, cy + 14, 3);
  host->line(cx + 2, cy + 14, cx - 2, cy - 2, 3);
  host->line(cx - 2, cy - 2, cx - 14, cy - 12, 3);
  host->line(cx - 2, cy - 2, cx + 14, cy - 12, 3);
}

void bookmark(const int cx, const int cy) {
  host->line(cx - 10, cy - 14, cx + 10, cy - 14, 3);
  host->line(cx - 10, cy - 14, cx - 10, cy + 14, 3);
  host->line(cx + 10, cy - 14, cx + 10, cy + 14, 3);
  host->line(cx - 10, cy + 14, cx, cy + 5, 3);
  host->line(cx + 10, cy + 14, cx, cy + 5, 3);
}

void buildStats(const StickyRect content) {
  const StickyRect panel = rect(content.x + 24, content.y + content.h / 4, content.w - 48, 4 * kLine + 100);
  host->fill(panel, false);
  host->frame(panel);
  char line[48];
  int y = panel.y + 16;
  *put(put(line, "Post "), static_cast<int>(feed.post)) = '\0';
  host->text(rect(panel.x + 16, y, panel.w - 32, kLine), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  y += kLine;
  *put(put(line, "Generation "), generation) = '\0';
  host->text(rect(panel.x + 16, y, panel.w - 32, kLine), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  y += kLine;
  *put(put(line, "Cells alive: "), alive) = '\0';
  host->text(rect(panel.x + 16, y, panel.w - 32, kLine), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  y += kLine;
  *put(put(line, "Swipes so far: "), static_cast<int>(feed.swipes)) = '\0';
  host->text(rect(panel.x + 16, y, panel.w - 32, kLine), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  host->button(rect(panel.x + 16, panel.y + panel.h - 72, panel.w - 32, 56), "CLOSE", kCloseStats, 0, true);
}

void build() {
  host->header_icon("BORING FEED", STICKY_ICON_INFO, kStats);
  const StickyRect content = host->content();
  const int x = content.x;
  const char* account = kAccounts[traits % (sizeof(kAccounts) / sizeof(kAccounts[0]))];

  // Who posted it and when, as at the top of a post.
  host->disc(x + 24, content.y + kTopRow / 2, 22, true);
  host->disc(x + 24, content.y + kTopRow / 2, 19, false);
  host->fill(rect(x + 18, content.y + kTopRow / 2 - 6, 4, 4), true);
  host->fill(rect(x + 24, content.y + kTopRow / 2, 4, 4), true);
  host->fill(rect(x + 30, content.y + kTopRow / 2 - 6, 4, 4), true);
  char line[96];
  char* end = put(put(line, account), "  ·  ");
  static constexpr const char* kUnits[] = {"m", "h", "d"};
  *put(put(end, 1 + static_cast<int>(traits / 7 % 23)), kUnits[traits / 3 % 3]) = '\0';
  host->text(rect(x + 56, content.y, content.w - 112, kTopRow), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  host->text(rect(x + content.w - 48, content.y, 48, kTopRow), "...", STICKY_FONT_TITLE, STICKY_ALIGN_RIGHT);

  // The photo: the board, centered.
  const StickyRect photo = rect(x + (content.w - side * kCell) / 2, content.y + kTopRow, side * kCell, side * kCell);
  host->frame(photo);
  for (int cy = 0; cy < side; ++cy)
    for (int cx = 0; cx < side; ++cx)
      if (cells[cy][cx])
        host->fill(rect(photo.x + cx * kCell + 1, photo.y + cy * kCell + 1, kCell - 1, kCell - 1), true);

  // The buttons under a post. They are only drawn, because nothing here is worth a like.
  const int actionsY = photo.y + photo.h + kActionRow / 2;
  heart(x + 22, actionsY);
  comment(x + 82, actionsY);
  *put(line, static_cast<int>(traits % 140)) = '\0';
  host->text(rect(x + 102, actionsY - 20, 60, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  send(x + 178, actionsY);
  bookmark(x + content.w - 18, actionsY);

  int y = photo.y + photo.h + kActionRow;
  host->text(rect(x, y, content.w, kLine), "Liked by nobody in particular and others", STICKY_FONT_BODY,
             STICKY_ALIGN_LEFT);
  y += kLine;
  *put(put(put(line, account), "  "), kCaptions[traits / 11 % (sizeof(kCaptions) / sizeof(kCaptions[0]))]) = '\0';
  host->paragraph(rect(x, y, content.w, 2 * kLine), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT, 2);

  if (showStats) buildStats(content);
}

void scroll(const int amount) {
  if (showStats || (amount < 0 && feed.post == 1)) return;
  feed.post += amount;
  ++feed.swipes;
  save();
  growPost();
  host->refresh();
}

void action(const int id, int, bool) {
  if (id != kStats && id != kCloseStats) return;
  showStats = id == kStats;
  host->refresh();
}

// Swiping up shows the next post, as in every feed, and swiping down goes back one.
void touch(const int phase, int16_t, const int16_t y) {
  if (phase == STICKY_TOUCH_DOWN) touchStartY = y;
  if (phase != STICKY_TOUCH_UP) return;
  if (touchStartY - y >= kSwipe) scroll(1);
  if (y - touchStartY >= kSwipe) scroll(-1);
}

bool back() {
  if (!showStats) return false;
  action(kCloseStats, 0, false);
  return true;
}

// The side buttons scroll too.
void nav(const int amount) { scroll(amount > 0 ? 1 : -1); }

const StickyApp kApp = {
    3,       "boring-feed", "Boring Feed", STICKY_APP_VERSION("1.0.0"), start, build, action, nav, nullptr, back,
    nullptr, nullptr,       touch,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");
