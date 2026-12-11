// Gym for Sticky CrossNext: a workout plan read from /apps/gym/plan.json on the card, with each
// day's exercises, their sets, notes and pictures, and a rest timer per day. The plan and the
// pictures are written by the plan's owner, so nothing personal is part of the app.
//
// plan.json: {"rest": 90, "sections": [{"title": "Día 1", "subtitle": "Empuje", "items":
// [{"id": "0043", "name": "Sentadilla", "sets": "4 × 6-8", "note": "Baja controlado."}]}]}
// The pictures are img-<id>.bin (96 x 96) and big-<id>.bin (180 x 180), 1 bit per pixel, as
// host->bitmap draws them.

#include <cstdlib>
#include <cstring>

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kSection = 1, kItem, kPage, kRestLess, kRestMore, kRest };

constexpr int kMaxSections = 8;
constexpr int kMaxItems = 16;
constexpr uint32_t kPlanCapacity = 32 * 1024;
constexpr int kThumb = 96;
constexpr int kBig = 180;
constexpr int kThumbBytes = (kThumb + 7) / 8 * kThumb;
constexpr int kBigBytes = (kBig + 7) / 8 * kBig;
constexpr int kRow = kThumb + 8;
constexpr int kBar = 64;
constexpr int kGap = 8;
constexpr int kRestStep = 15;
constexpr uint32_t kAlarmEveryMs = 5000;
constexpr int kAlarms = 3;

struct Item {
  const char* id;
  const char* name;
  const char* sets;
  const char* note;
};

struct Section {
  const char* title;
  const char* subtitle;
  Item items[kMaxItems];
  int count;
};

const StickyHost* host = nullptr;
char* planText = nullptr;
Section sections[kMaxSections];
int sectionCount = 0;
int16_t rest[kMaxSections];

// Where the user is: the home list, a section, or one item of it.
int section = -1;
int item = -1;
int page = 0;
uint8_t* thumbs = nullptr;
bool thumbLoaded[kMaxItems];
uint8_t big[kBigBytes];
bool bigLoaded = false;

// The rest timer of the open section.
bool resting = false;
uint32_t restEndsAt = 0;
int alarmsLeft = 0;
uint32_t alarmedAt = 0;
int shownSecond = -1;

// --- A small JSON reader for plan.json. Strings are decoded in place in the file's text, so the
// plan needs no other memory.

const char* cursor = nullptr;

void skipSpace() {
  while (*cursor == ' ' || *cursor == '\n' || *cursor == '\r' || *cursor == '\t' || *cursor == ',' || *cursor == ':')
    ++cursor;
}

char* readString() {
  skipSpace();
  if (*cursor != '"') return nullptr;
  char* out = const_cast<char*>(++cursor);
  char* start = out;
  while (*cursor && *cursor != '"') {
    if (*cursor == '\\' && cursor[1]) {
      ++cursor;
      *out++ = *cursor == 'n' ? '\n' : *cursor == 't' ? '\t' : *cursor;
    } else {
      *out++ = *cursor;
    }
    ++cursor;
  }
  if (*cursor == '"') ++cursor;
  *out = '\0';
  return start;
}

// Skips a value this reader does not use, such as a key from a newer plan.
void skipValue() {
  skipSpace();
  if (*cursor == '"') {
    readString();
    return;
  }
  if (*cursor == '{' || *cursor == '[') {
    int depth = 0;
    do {
      if (*cursor == '"') {
        readString();
        continue;
      }
      if (*cursor == '{' || *cursor == '[') ++depth;
      if (*cursor == '}' || *cursor == ']') --depth;
      ++cursor;
    } while (*cursor && depth > 0);
    return;
  }
  while (*cursor && *cursor != ',' && *cursor != '}' && *cursor != ']') ++cursor;
}

int readNumber() {
  skipSpace();
  int value = 0;
  while (*cursor >= '0' && *cursor <= '9') value = value * 10 + (*cursor++ - '0');
  return value;
}

// Calls `field` for each key of the object at the cursor.
template <typename Field>
void readObject(Field field) {
  skipSpace();
  if (*cursor != '{') return;
  ++cursor;
  for (skipSpace(); *cursor && *cursor != '}'; skipSpace()) {
    const char* key = readString();
    if (!key) return;
    field(key);
  }
  if (*cursor == '}') ++cursor;
}

template <typename Element>
void readArray(Element element) {
  skipSpace();
  if (*cursor != '[') return;
  ++cursor;
  for (skipSpace(); *cursor && *cursor != ']'; skipSpace()) element();
  if (*cursor == ']') ++cursor;
}
