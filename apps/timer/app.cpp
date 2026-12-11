// Timer for Sticky CrossNext, after the Timer tool in z4b333's sticky-toybox (tool_timer.h). The
// tool keeps its timing inside its screen code, so it is written again here: a countdown with the
// same presets, a beep on each of its last 3 seconds and an alarm, and a stopwatch with laps.

#include "StickyAppApi.h"
#include "sticky_kit.h"

namespace {

using kit::put;
using kit::rect;

enum Action { kMode = 1, kSetTime, kPreset, kStartPause, kReset, kLap, kDismiss };

constexpr int kPresetMinutes[8] = {1, 3, 5, 10, 15, 25, 30, 60};
constexpr int kMinSeconds = 5;
constexpr int kMaxSeconds = 99 * 60 + 59;
constexpr int kMaxLaps = 5;
constexpr uint32_t kAlarmEveryMs = 5000;
// The alarm repeats for this long, then the Sticky can go back to sleep.
constexpr uint32_t kAlarmForMs = 60000;
constexpr int kRow = 56;
constexpr int kGap = 12;

const StickyHost* host = nullptr;
bool stopwatch = false;
int32_t setSeconds = 5 * 60;

// Countdown.
bool counting = false;
bool finished = false;
uint32_t endsAt = 0;
uint32_t remainingMs = 0;
uint32_t finishedAt = 0;
uint32_t alarmedAt = 0;
int warned = 0;

// Stopwatch.
bool timing = false;
uint32_t startedAt = 0;
uint32_t elapsedMs = 0;
uint32_t laps[kMaxLaps];
int lapCount = 0;

int shownSecond = -1;

uint32_t remaining(const uint32_t now) {
  if (!counting) return remainingMs;
  return static_cast<int32_t>(endsAt - now) > 0 ? endsAt - now : 0;
}

uint32_t elapsed(const uint32_t now) { return timing ? elapsedMs + (now - startedAt) : elapsedMs; }

bool running() { return counting || timing || finished; }

void stayAwake() { host->keep_awake(running()); }

// "MM:SS", or "H:MM:SS" from an hour on, rounding a countdown up so it ends on 00:00.
char* clockText(char* out, const uint32_t ms, const bool roundUp) {
  const uint32_t seconds = roundUp ? (ms + 999) / 1000 : ms / 1000;
  const int hours = static_cast<int>(seconds / 3600), minutes = static_cast<int>(seconds / 60 % 60),
            secs = static_cast<int>(seconds % 60);
  if (hours) out = put(put(out, hours), ":");
  out = put(put(out, minutes < 10 ? "0" : ""), minutes);
  return put(put(put(out, ":"), secs < 10 ? "0" : ""), secs);
}

void resetCountdown() {
  counting = false;
  finished = false;
  remainingMs = static_cast<uint32_t>(setSeconds) * 1000;
  warned = 0;
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  uint32_t length = 0;
  if (!host->load("set", &setSeconds, sizeof(setSeconds), &length) || length != sizeof(setSeconds) ||
      setSeconds < kMinSeconds || setSeconds > kMaxSeconds)
    setSeconds = 5 * 60;
  resetCountdown();
}

void setTime(const int seconds) {
  setSeconds = seconds;
  host->save("set", &setSeconds, sizeof(setSeconds));
  resetCountdown();
}

void buildCountdown(const StickyRect content, int y) {
  const uint32_t now = host->millis();
  const uint32_t total = static_cast<uint32_t>(setSeconds) * 1000;
  const StickyRect bar = rect(content.x, y, content.w, 16);
  host->frame(bar);
  const uint32_t left = remaining(now);
  host->fill(rect(bar.x, bar.y, static_cast<int>(bar.w * (total ? left * 100 / total : 0) / 100), bar.h), true);
  y += 16 + kGap;
  host->text(rect(content.x, y, content.w, 32), counting ? "" : "Tap the time to type one", STICKY_FONT_SMALL,
             STICKY_ALIGN_CENTER);
  y += 32 + kGap;

  const int columnW = (content.w - 3 * 8) / 4;
  char label[12];
  for (int i = 0; i < 8; ++i) {
    *put(put(label, kPresetMinutes[i]), " min") = '\0';
    host->button(rect(content.x + i % 4 * (columnW + 8), y + i / 4 * (48 + 8), columnW, 48), label, kPreset,
                 kPresetMinutes[i], kPresetMinutes[i] * 60 == setSeconds);
  }

  const int bottom = content.y + content.h - kRow;
  const int half = (content.w - kGap) / 2;
  if (finished) {
    host->button(rect(content.x, bottom, content.w, kRow), "DISMISS", kDismiss, 0, true);
    return;
  }
  host->button(rect(content.x, bottom, half, kRow), counting ? "PAUSE" : "START", kStartPause, 0, true);
  host->button(rect(content.x + half + kGap, bottom, half, kRow), "RESET", kReset, 0, false);
}

