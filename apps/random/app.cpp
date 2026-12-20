// Random for Sticky CrossNext, after the Random tool in z4b333's sticky-toybox
// (tool_random.h). The tool keeps its draws inside its screen code, so they are
// written again here: a number from a range, with presets and an optional
// no-repeat mode, and a 52-card deck dealt without replacement.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kMode = 1, kFrom, kTo, kPreset, kUnique, kDrawNumber, kDrawCard, kShuffle };

constexpr int kMaxValue = 9999;
constexpr int kPresets[5] = {10, 20, 50, 100, 1000};
constexpr int kHistory = 7;
// No repeats only covers ranges up to this many numbers, as in Toybox.
constexpr int kSeen = 256;
constexpr int kRow = 56;
constexpr int kGap = 12;

struct Settings {
  int16_t min;
  int16_t max;
  bool unique;
};

const StickyHost* host = nullptr;
kit::Random random;
Settings settings{1, 100, false};
bool cardMode = false;
int value = -1;
int history[kHistory];
int historyCount = 0;
bool seen[kSeen];
int seenCount = 0;
uint8_t deck[52];
int dealt = 0;
const char* notice = nullptr;

int span() { return settings.max - settings.min + 1; }
bool uniqueUsable() { return settings.unique && span() <= kSeen; }

void resetDraws() {
  for (bool& number : seen) number = false;
  seenCount = 0;
  historyCount = 0;
  value = -1;
}

void shuffle() {
  for (int i = 0; i < 52; ++i) deck[i] = static_cast<uint8_t>(i);
  for (int i = 51; i > 0; --i) {
    const int j = static_cast<int>(random() % static_cast<uint32_t>(i + 1));
    const uint8_t card = deck[i];
    deck[i] = deck[j];
    deck[j] = card;
  }
  dealt = 0;
}

void save() { host->save("settings", &settings, sizeof(settings)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  random.seed(host->millis());
  uint32_t length = 0;
  if (!host->load("settings", &settings, sizeof(settings), &length) || length != sizeof(settings) || settings.min < 0 ||
      settings.max <= settings.min || settings.max > kMaxValue)
    settings = Settings{1, 100, false};
  resetDraws();
  shuffle();
}

void drawNumber() {
  if (uniqueUsable()) {
    // Once every number came up, the next draw starts a new round.
    if (seenCount >= span()) resetDraws();
    int next;
    do next = settings.min + static_cast<int>(random() % static_cast<uint32_t>(span()));
    while (seen[next - settings.min]);
    seen[next - settings.min] = true;
    ++seenCount;
    value = next;
  } else {
    value = settings.min + static_cast<int>(random() % static_cast<uint32_t>(span()));
  }
  for (int i = kHistory - 1; i > 0; --i) history[i] = history[i - 1];
  history[0] = value;
  if (historyCount < kHistory) ++historyCount;
}

void buildNumbers(const StickyRect content, int y) {
  char line[64];
  const int half = (content.w - kGap) / 2;
  *put(put(line, "From "), settings.min) = '\0';
  host->button(rect(content.x, y, half, kRow), line, kFrom, 0, false);
  *put(put(line, "To "), settings.max) = '\0';
  host->button(rect(content.x + half + kGap, y, half, kRow), line, kTo, 0, false);
  y += kRow + kGap;

  const int presetW = (content.w - 4 * 6) / 5;
  for (int i = 0; i < 5; ++i) {
    *put(put(line, "1-"), kPresets[i]) = '\0';
    const bool on = settings.min == 1 && settings.max == kPresets[i];
    host->button(rect(content.x + i * (presetW + 6), y, presetW, 48), line, kPreset, kPresets[i], on);
  }
  y += 48 + kGap;

  const int bottom = content.y + content.h - kRow - kGap;
  const StickyRect box = rect(content.x, y, content.w, bottom - y - 3 * 40 - kGap);
  host->frame(box);
  if (value >= 0) {
    char text[8];
    *put(text, value) = '\0';
    kit::segments(host, box, text);
  } else {
    host->text(box, "Tap to draw", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  }
  host->hit(box, kDrawNumber, 0);
  y = box.y + box.h + kGap;

  host->button(rect(content.x, y, content.w, 40), settings.unique ? "No repeats: On" : "No repeats: Off", kUnique, 0,
               settings.unique);
  y += 40;
  char* end = line;
  if (notice)
    end = put(end, notice);
  else if (settings.unique && !uniqueUsable())
    end = put(put(put(end, "No repeats works for ranges up to "), kSeen), " numbers");
  else if (settings.unique && seenCount >= span())
    end = put(end, "All drawn, the next one starts again");
  else if (settings.unique)
    end = put(put(put(put(end, span() - seenCount), " of "), span()), " left");
  *end = '\0';
  host->text(rect(content.x, y, content.w, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);
  y += 40;
  if (historyCount > 1) {
    char* end = put(line, "Before:");
    for (int i = 1; i < historyCount; ++i) end = put(put(end, " "), history[i]);
    *end = '\0';
    host->text(rect(content.x, y, content.w, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);
  }
  host->button(rect(content.x, bottom + kGap, content.w, kRow), "DRAW", kDrawNumber, 0, true);
}

void buildCards(const StickyRect content, const int y) {
  const int bottom = content.y + content.h - kRow;
  const int cardH = (bottom - y) * 3 / 5, cardW = cardH * 5 / 7;
  const StickyRect area = rect(content.x + (content.w - cardW) / 2, y, cardW, cardH);
  if (dealt == 0) {
    host->frame(area);
    host->text(area, "?", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  } else {
    kit::card(host, area, deck[dealt - 1]);
  }
  if (dealt < 52) host->hit(area, kDrawCard, 0);

  char line[32];
  const int infoY = area.y + area.h + kGap;
  const int half = content.w / 2;
  *put(put(line, "Cards left: "), 52 - dealt) = '\0';
  host->text(rect(content.x, infoY, half, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
  // The last five cards out, smallest on the right, drawn as cards so their
  // suits read.
  if (dealt > 1) {
    host->text(rect(content.x + half, infoY, half, 40), "Before that", STICKY_FONT_BODY, STICKY_ALIGN_LEFT);
    const int smallW = 52, smallH = 72;
    int x = content.x + half;
    for (int i = dealt - 2; i >= 0 && i > dealt - 7; --i, x += smallW + 4)
      if (x + smallW <= content.x + content.w) kit::card(host, rect(x, infoY + 44, smallW, smallH), deck[i]);
  }
  const int buttonW = (content.w - kGap) / 2;
  host->button(rect(content.x, bottom, buttonW, kRow), dealt < 52 ? "DRAW" : "DECK EMPTY", kDrawCard, 0, dealt < 52);
  host->button(rect(content.x + buttonW + kGap, bottom, buttonW, kRow), "SHUFFLE", kShuffle, 0, false);
}

void build() {
  host->header("RANDOM");
  const StickyRect content = host->content();
  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, content.y, half, kRow), "NUMBER", kMode, 0, !cardMode);
  host->button(rect(content.x + half + kGap, content.y, half, kRow), "CARD", kMode, 1, cardMode);
  const int y = content.y + kRow + kGap;
  if (cardMode)
    buildCards(content, y);
  else
    buildNumbers(content, y);
}

void action(const int id, const int number, bool) {
  notice = nullptr;
  switch (id) {
    case kMode:
      cardMode = number == 1;
      break;
    case kFrom:
    case kTo: {
      char initial[8];
      *put(initial, id == kFrom ? settings.min : settings.max) = '\0';
      host->ask_text(id == kFrom ? "From" : "To", initial, 4, id);
      return;
    }
    case kPreset:
      settings.min = 1;
      settings.max = static_cast<int16_t>(number);
      save();
      resetDraws();
      break;
    case kUnique:
      settings.unique = !settings.unique;
      save();
      resetDraws();
      break;
    case kDrawNumber:
      drawNumber();
      break;
    case kDrawCard:
      if (dealt < 52) ++dealt;
      break;
    case kShuffle:
      shuffle();
      break;
    default:
      return;
  }
  host->refresh();
}

void textEntered(const int id, const char* text) {
  int number = 0, count = 0;
  for (; text[count]; ++count) {
    if (text[count] < '0' || text[count] > '9' || count >= 4) {
      notice = "Type a whole number from 0 to 9999";
      host->refresh();
      return;
    }
    number = number * 10 + (text[count] - '0');
  }
  if (count == 0) return;
  if (id == kFrom ? number >= settings.max : number <= settings.min) {
    notice = id == kFrom ? "From has to be below To" : "To has to be above From";
  } else {
    (id == kFrom ? settings.min : settings.max) = static_cast<int16_t>(number);
    save();
    resetDraws();
  }
  host->refresh();
}

// The side buttons draw a number or a card.
void nav(int) { action(cardMode ? kDrawCard : kDrawNumber, 0, false); }

const StickyApp kApp = {
    2,       "random", "Random",    STICKY_APP_VERSION("1.0.0"), start, build, action, nav, nullptr,
    nullptr, nullptr,  textEntered,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// The icon sticky-toybox draws for its Random tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFDFFFFFFFCFFFFFFFC7F"
    "FFFFFE3FFC0FF81FFC07F01FFFE3E21FFFF1C43FFFF8C47FFFF88DFFFFFC1FFF"
    "FFFE3FFFFFFC1FFFFFF88DFFFFF8C4FFFFF1C43FFC03E01FFC07F01FFFFFFF1F"
    "FFFFFE3FFFFFFC7FFFFFFCFFFFFFFDFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
