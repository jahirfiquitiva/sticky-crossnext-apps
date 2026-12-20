// Copyright (c) 2026 Jahir Fiquitiva
// SPDX-License-Identifier: MIT

#pragma once

/*
 * Sticky CrossNext app API.
 *
 * An app is an ELF file in /apps on the SD card. It exports `sticky_app()`, which returns
 * its StickyApp. The firmware hands the app a StickyHost and calls it back: `build` draws the
 * screen through CrossNext's own header, buttons and text, and `action` reports a tap on
 * something `build` drew.
 *
 * The firmware refuses an app built for a newer STICKY_APP_API_VERSION than its own. Anything
 * added later goes at the end of a struct, with the version raised, so older apps keep loading.
 * An app only uses what its own version has, and the firmware only reads what the app's has.
 */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define STICKY_APP_API_VERSION 4

// Use it for StickyApp.version: STICKY_APP_VERSION("1.0.0"). The version is stored after a marker,
// so the apps catalog can read it from the file without loading the app.
#define STICKY_APP_VERSION_MARKER "@sticky-app-version:"
#define STICKY_APP_VERSION(version) (STICKY_APP_VERSION_MARKER version + sizeof(STICKY_APP_VERSION_MARKER) - 1)

// Use it once at file scope to choose the shelf folder: STICKY_APP_TYPE("game") lists the app
// under Games and STICKY_APP_TYPE("app") under Apps. The firmware moves the file to /games or /apps
// to match, and leaves an app without it in the folder it was copied to. We export the text so
// the linker keeps it. It is aligned to 4 bytes so the app's read-only data starts on a word,
// because firmware before 2.1.0-sticky.3 crashes reading a string in the 3 bytes after an
// unaligned end of the code.
#define STICKY_APP_TYPE_MARKER "@sticky-app-type:"
#define STICKY_APP_TYPE(type)                                                                        \
  extern "C" __attribute__((visibility("default"), used, aligned(4))) const char sticky_app_type[] = \
      STICKY_APP_TYPE_MARKER type

// Optional, once at file scope, to name the app on the shelf: STICKY_APP_TITLE("Tower of Hanoi"),
// up to 32 characters. Without it, the shelf names the app after its file, so tower-of-hanoi.elf
// shows as "Tower of hanoi".
#define STICKY_APP_TITLE_MARKER "@sticky-app-title:"
#define STICKY_APP_TITLE(title) \
  extern "C" __attribute__((visibility("default"), used)) const char sticky_app_title[] = STICKY_APP_TITLE_MARKER title

// Optional, once at file scope, to give the app its own shelf icon instead of the folder's: a 32 by
// 32 picture as 256 hex digits, rows from the top, 4 bytes a row, MSB first, 0 = ink, like the
// shelf's own icons. Firmware before 2.1.0-sticky.5 ignores it.
#define STICKY_APP_ICON_MARKER "@sticky-app-icon:"
#define STICKY_APP_ICON(hex) \
  extern "C" __attribute__((visibility("default"), used)) const char sticky_app_icon[] = STICKY_APP_ICON_MARKER hex

typedef struct StickyRect {
  int16_t x, y, w, h;
} StickyRect;

enum StickyFont { STICKY_FONT_SMALL = 0, STICKY_FONT_BODY = 1, STICKY_FONT_TITLE = 2 };
enum StickyAlign { STICKY_ALIGN_LEFT = 0, STICKY_ALIGN_CENTER = 1, STICKY_ALIGN_RIGHT = 2 };
enum StickySound { STICKY_SOUND_CLICK = 0, STICKY_SOUND_ALARM = 1 };
enum StickyTouch { STICKY_TOUCH_DOWN = 0, STICKY_TOUCH_MOVE = 1, STICKY_TOUCH_UP = 2 };
enum StickyIcon { STICKY_ICON_INFO = 0, STICKY_ICON_SETTINGS = 1 };

typedef struct StickyHost {
  uint32_t api_version;

  // The area below the header, already inset from the screen's edges.
  StickyRect (*content)(void);

  // Drawing. Only valid inside StickyApp.build.
  void (*header)(const char* title);
  void (*text)(StickyRect rect, const char* text, int font, int align);
  // A tap on a button or a hit area calls StickyApp.action with its action and value.
  // Actions start at 1.
  void (*button)(StickyRect rect, const char* label, int action, int value, bool filled);
  void (*hit)(StickyRect rect, int action, int value);
  void (*fill)(StickyRect rect, bool black);
  void (*frame)(StickyRect rect);
  void (*line)(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t width);
  void (*disc)(int16_t cx, int16_t cy, int16_t radius, bool black);

  // Asks for StickyApp.build to run again.
  void (*refresh)(void);
  uint32_t (*millis)(void);
  // Leaves the app, back to the folder it was opened from.
  void (*close)(void);

  // Files in the app's own folder, /apps/<id>/. Names cannot contain '/'.
  bool (*load)(const char* name, void* buffer, uint32_t capacity, uint32_t* length);
  bool (*save)(const char* name, const void* buffer, uint32_t length);

  void (*log)(const char* message);

  // Added in version 2.
  // Like text, on up to max_lines lines. Text that does not fit shrinks, then ends with "...".
  void (*paragraph)(StickyRect rect, const char* text, int font, int align, int max_lines);
  // Opens the keyboard. What was typed comes back through StickyApp.text_entered with this
  // action, unless the user leaves the keyboard with Back.
  void (*ask_text)(const char* title, const char* initial, uint32_t max_length, int action);

  // Added in version 3.
  // While on, the Sticky does not go to sleep by itself, such as while a timer runs. It turns off
  // when the app closes.
  void (*keep_awake)(bool on);
  // A click plays at the Key Sound volume. An alarm plays even when key sounds are off, and
  // neither plays during quiet hours.
  void (*sound)(int sound);
  // Draws a black and white image the size of rect, such as a drawing the app keeps. Each row is
  // (rect.w + 7) / 8 bytes, the first pixel is the highest bit, and a set bit is black.
  void (*bitmap)(StickyRect rect, const uint8_t* bits);
  // Like header, with a StickyIcon at its right that calls StickyApp.action with this action.
  void (*header_icon)(const char* title, int icon, int action);

  // Added in version 4.
  // Downloads url into the file `name` in the app's folder, joining the saved Wi-Fi or opening
  // the Wi-Fi picker first. StickyApp.fetched reports the result with this action. A failed
  // download leaves no file.
  void (*fetch)(const char* url, const char* name, int action);
} StickyHost;

typedef struct StickyApp {
  uint32_t api_version;
  // Lowercase, no spaces: names the app's folder for its files.
  const char* id;
  const char* title;
  // MAJOR.MINOR.PATCH, set with STICKY_APP_VERSION.
  const char* version;

  void (*start)(const StickyHost* host);
  void (*build)(void);
  void (*action)(int action, int value, bool long_press);
  // Optional. Side buttons and page keys: -1 for previous, +1 for next.
  void (*nav)(int amount);
  // Optional. Called on every pass of the firmware's loop.
  void (*tick)(uint32_t now_ms);
  // Optional. Return true when the app handled Back itself, such as closing a dialog.
  bool (*back)(void);
  // Optional. Called before the app is unloaded, to save its state.
  void (*stop)(void);

  // Added in version 2. Optional. Receives the text typed after ask_text.
  void (*text_entered)(int action, const char* text);

  // Added in version 3. Optional. Follows a finger on the screen, for drawing: STICKY_TOUCH_DOWN,
  // STICKY_TOUCH_MOVE each time it moves, then STICKY_TOUCH_UP. Taps still reach buttons and hits.
  void (*touch)(int phase, int16_t x, int16_t y);

  // Added in version 4. Optional. Receives the result of fetch, false when the Wi-Fi picker was
  // closed or the download failed.
  void (*fetched)(int action, bool ok);
} StickyApp;

typedef const StickyApp* (*StickyAppEntry)(void);

#ifdef __cplusplus
}
#endif
