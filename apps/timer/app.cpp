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

void buildStopwatch(const StickyRect content, int y) {
  char line[32];
  for (int i = 0; i < lapCount; ++i, y += 40) {
    const uint32_t lap = laps[i] - (i + 1 < lapCount ? laps[i + 1] : 0);
    char* end = put(put(line, "Lap "), lapCount - i);
    end = clockText(put(end, "   "), lap, false);
    *clockText(put(end, "   total "), laps[i], false) = '\0';
    host->text(rect(content.x, y, content.w, 40), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);
  }
  const int bottom = content.y + content.h - kRow;
  const int third = (content.w - 2 * kGap) / 3;
  host->button(rect(content.x, bottom, third, kRow), timing ? "PAUSE" : "START", kStartPause, 0, true);
  host->button(rect(content.x + third + kGap, bottom, third, kRow), "LAP", kLap, 0, false);
  host->button(rect(content.x + 2 * (third + kGap), bottom, third, kRow), "RESET", kReset, 0, false);
}

void build() {
  host->header(stopwatch ? "STOPWATCH" : "TIMER");
  const StickyRect content = host->content();
  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, content.y, half, kRow), "COUNTDOWN", kMode, 0, !stopwatch);
  host->button(rect(content.x + half + kGap, content.y, half, kRow), "STOPWATCH", kMode, 1, stopwatch);
  int y = content.y + kRow + kGap;

  const uint32_t now = host->millis();
  const StickyRect face = rect(content.x, y, content.w, 180);
  if (finished) {
    host->frame(face);
    host->text(face, "Time is up", STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);
  } else {
    char text[12];
    *(stopwatch ? clockText(text, elapsed(now), false) : clockText(text, remaining(now), true)) = '\0';
    kit::segments(host, face, text);
  }
  if (!stopwatch && !counting && !finished) host->hit(face, kSetTime, 0);
  y += face.h + kGap;
  if (stopwatch)
    buildStopwatch(content, y);
  else
    buildCountdown(content, y);
}

void action(const int id, const int value, bool) {
  const uint32_t now = host->millis();
  switch (id) {
    case kMode:
      stopwatch = value == 1;
      break;
    case kSetTime: {
      char initial[12];
      *clockText(initial, static_cast<uint32_t>(setSeconds) * 1000, false) = '\0';
      host->ask_text("Minutes, or minutes:seconds", initial, 5, kSetTime);
      return;
    }
    case kPreset:
      if (counting) return;
      setTime(value * 60);
      break;
    case kStartPause:
      if (stopwatch) {
        if (timing) elapsedMs += now - startedAt;
        startedAt = now;
        timing = !timing;
      } else if (counting) {
        remainingMs = remaining(now);
        counting = false;
      } else if (remainingMs > 0) {
        endsAt = now + remainingMs;
        counting = true;
      }
      break;
    case kReset:
      if (stopwatch) {
        timing = false;
        elapsedMs = 0;
        lapCount = 0;
      } else {
        resetCountdown();
      }
      break;
    case kLap:
      if (!timing) return;
      for (int i = kMaxLaps - 1; i > 0; --i) laps[i] = laps[i - 1];
      laps[0] = elapsed(now);
      if (lapCount < kMaxLaps) ++lapCount;
      break;
    case kDismiss:
      resetCountdown();
      break;
    default:
      return;
  }
  shownSecond = -1;
  stayAwake();
  host->refresh();
}

void textEntered(int, const char* text) {
  int minutes = 0, seconds = 0, digits = 0;
  bool colon = false;
  for (const char* c = text; *c; ++c) {
    if (*c == ':' && !colon) {
      colon = true;
    } else if (*c >= '0' && *c <= '9' && ++digits <= 4) {
      int& part = colon ? seconds : minutes;
      part = part * 10 + (*c - '0');
    } else {
      return;
    }
  }
  const int total = minutes * 60 + seconds;
  if (digits == 0 || seconds > 59 || total < kMinSeconds || total > kMaxSeconds) return;
  setTime(total);
  host->refresh();
}

void tick(const uint32_t now) {
  if (finished) {
    if (now - finishedAt >= kAlarmForMs) {
      host->keep_awake(false);
    } else if (now - alarmedAt >= kAlarmEveryMs) {
      alarmedAt = now;
      host->sound(STICKY_SOUND_ALARM);
    }
    return;
  }
  if (!counting && !timing) return;
  if (counting) {
    const uint32_t left = remaining(now);
    const int seconds = static_cast<int>((left + 999) / 1000);
    if (left > 0 && seconds <= 3 && seconds != warned) {
      warned = seconds;
      host->sound(STICKY_SOUND_CLICK);
    }
    if (left == 0) {
      counting = false;
      finished = true;
      finishedAt = alarmedAt = now;
      host->sound(STICKY_SOUND_ALARM);
      host->refresh();
      return;
    }
  }
  // Every second for the last or first minute, and every 10 seconds otherwise, so the screen does
  // not refresh every second for a long timer. Toybox does the same.
  const uint32_t ms = counting ? remaining(now) : elapsed(now);
  const int second = static_cast<int>(counting ? (ms + 999) / 1000 : ms / 1000);
  if (second == shownSecond || (second > 60 && second % 10 != 0)) return;
  shownSecond = second;
  host->refresh();
}

bool back() {
  if (!finished) return false;
  action(kDismiss, 0, false);
  return true;
}

// The side buttons start and pause.
void nav(int) { action(finished ? kDismiss : kStartPause, 0, false); }

const StickyApp kApp = {
    3, "timer", "Timer", STICKY_APP_VERSION("1.0.0"), start, build, action, nav, tick, back, nullptr, textEntered,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("app");

// The icon sticky-toybox draws for its Timer tool in tool_icons.h, at 28 pixels in the 32
// pixel icon, so it keeps a margin.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF80FFFFFF80FFFFFFF7FFFFFE003FF"
    "FFC001FFFF07F07FFF1FFC7FFE3FFE3FFC3E7E1FFC7E7F1FF87E7F0FF8FE7F8F"
    "F8FE7F8FF8FE1F8FF8FF8F8FF8FFEF8FF87FFF0FFC7FFF1FFC3FFE1FFE3FFE3F"
    "FF1FFC7FFF07F07FFFC001FFFFE003FFFFFF7FFFFFFFFFFFFFFFFFFFFFFFFFFF");
