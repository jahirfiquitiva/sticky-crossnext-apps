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

int readPlan() {
  int defaultRest = 90;
  readObject([&](const char* key) {
    if (!std::strcmp(key, "rest")) {
      defaultRest = readNumber();
    } else if (!std::strcmp(key, "sections")) {
      readArray([&] {
        Section* target = sectionCount < kMaxSections ? &sections[sectionCount++] : nullptr;
        if (!target) return skipValue();
        *target = Section{"", "", {}, 0};
        readObject([&](const char* sectionKey) {
          if (!std::strcmp(sectionKey, "title")) {
            target->title = readString();
          } else if (!std::strcmp(sectionKey, "subtitle")) {
            target->subtitle = readString();
          } else if (!std::strcmp(sectionKey, "items")) {
            readArray([&] {
              Item* entry = target->count < kMaxItems ? &target->items[target->count++] : nullptr;
              if (!entry) return skipValue();
              *entry = Item{"", "", "", ""};
              readObject([&](const char* itemKey) {
                const char** field = !std::strcmp(itemKey, "id")     ? &entry->id
                                     : !std::strcmp(itemKey, "name") ? &entry->name
                                     : !std::strcmp(itemKey, "sets") ? &entry->sets
                                     : !std::strcmp(itemKey, "note") ? &entry->note
                                                                     : nullptr;
                if (field)
                  *field = readString();
                else
                  skipValue();
              });
            });
          } else {
            skipValue();
          }
        });
      });
    } else {
      skipValue();
    }
  });
  return defaultRest;
}

// --- Files

void pictureName(char* out, const char* prefix, const char* id) { *put(put(put(out, prefix), id), ".bin") = '\0'; }

void loadThumbs() {
  for (bool& loaded : thumbLoaded) loaded = false;
  if (!thumbs) return;
  char name[32];
  uint32_t length = 0;
  for (int i = 0; i < sections[section].count; ++i) {
    pictureName(name, "img-", sections[section].items[i].id);
    thumbLoaded[i] = host->load(name, thumbs + i * kThumbBytes, kThumbBytes, &length) && length == kThumbBytes;
  }
}

void saveRest() { host->save("rest", rest, sizeof(rest)); }

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  planText = static_cast<char*>(std::malloc(kPlanCapacity + 1));
  thumbs = static_cast<uint8_t*>(std::malloc(kMaxItems * kThumbBytes));
  uint32_t length = 0;
  if (!planText || !host->load("plan.json", planText, kPlanCapacity, &length)) return;
  planText[length] = '\0';
  cursor = planText;
  const int defaultRest = readPlan();
  if (!host->load("rest", rest, sizeof(rest), &length) || length != sizeof(rest))
    for (int16_t& seconds : rest) seconds = static_cast<int16_t>(defaultRest);
}

void stop() {
  std::free(planText);
  std::free(thumbs);
  planText = nullptr;
  thumbs = nullptr;
}

// --- Rest timer

char* restClock(char* out, const int seconds) {
  return put(put(put(out, seconds / 60), seconds % 60 < 10 ? ":0" : ":"), seconds % 60);
}

int secondsLeft() {
  const int32_t ms = static_cast<int32_t>(restEndsAt - host->millis());
  return ms > 0 ? (ms + 999) / 1000 : 0;
}

void stopRest() {
  resting = false;
  alarmsLeft = 0;
  host->keep_awake(false);
}

void buildRestBar(const StickyRect content) {
  const int y = content.y + content.h - kBar;
  const int side = 72;
  char label[24];
  if (alarmsLeft > 0)
    *put(label, "LISTO") = '\0';
  else if (resting)
    *restClock(put(label, "DESCANSO "), secondsLeft()) = '\0';
  else
    *restClock(put(label, "DESCANSO "), rest[section]) = '\0';
  host->button(rect(content.x, y, side, kBar), "-", kRestLess, 0, false);
  host->button(rect(content.x + side + kGap, y, content.w - 2 * (side + kGap), kBar), label, kRest, 0,
               resting || alarmsLeft > 0);
  host->button(rect(content.x + content.w - side, y, side, kBar), "+", kRestMore, 0, false);
}

// --- Screens

void buildHome(const StickyRect content) {
  host->header("GYM");
  if (!sectionCount) {
    host->paragraph(content, "Copia plan.json y sus imágenes a /apps/gym/ en la tarjeta.", STICKY_FONT_BODY,
                    STICKY_ALIGN_CENTER, 4);
    return;
  }
  const int height = 88;
  for (int i = 0; i < sectionCount; ++i) {
    const StickyRect row = rect(content.x, content.y + i * (height + kGap), content.w, height);
    host->frame(row);
    host->text(rect(row.x + 16, row.y + 8, row.w - 32, 40), sections[i].title, STICKY_FONT_TITLE, STICKY_ALIGN_LEFT);
    char line[96];
    *put(put(put(put(line, sections[i].count), " ejercicios"), *sections[i].subtitle ? " · " : ""),
         sections[i].subtitle) = '\0';
    host->text(rect(row.x + 16, row.y + 48, row.w - 32, 32), line, STICKY_FONT_SMALL, STICKY_ALIGN_LEFT);
    host->hit(row, kSection, i);
  }
}

int rowsPerPage(const StickyRect content) { return (content.h - kBar - kGap - 48) / kRow; }

void buildSection(const StickyRect content) {
  const Section& current = sections[section];
  host->header(current.title);
  const int perPage = rowsPerPage(content);
  const int pages = (current.count + perPage - 1) / perPage;
  for (int i = page * perPage; i < current.count && i < (page + 1) * perPage; ++i) {
    const StickyRect row = rect(content.x, content.y + (i - page * perPage) * kRow, content.w, kRow - kGap);
    if (thumbLoaded[i])
      host->bitmap(rect(row.x, row.y, kThumb, kThumb), thumbs + i * kThumbBytes);
    else
      host->frame(rect(row.x, row.y, kThumb, kThumb));
    const int textX = row.x + kThumb + 16;
    host->paragraph(rect(textX, row.y + 4, row.x + row.w - textX, 56), current.items[i].name, STICKY_FONT_BODY,
                    STICKY_ALIGN_LEFT, 2);
    host->text(rect(textX, row.y + 60, row.x + row.w - textX, 32), current.items[i].sets, STICKY_FONT_SMALL,
               STICKY_ALIGN_LEFT);
    host->hit(row, kItem, i);
  }
  if (pages > 1) {
    const int y = content.y + content.h - kBar - kGap - 48;
    char label[16];
    *put(put(put(label, page + 1), " / "), pages) = '\0';
    host->button(rect(content.x, y, 72, 48), "<", kPage, -1, false);
    host->text(rect(content.x + 72, y, content.w - 144, 48), label, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);
    host->button(rect(content.x + content.w - 72, y, 72, 48), ">", kPage, 1, false);
  }
  buildRestBar(content);
}
