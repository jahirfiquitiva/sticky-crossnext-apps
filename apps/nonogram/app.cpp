// Nonogram for Sticky CrossNext. The rules, the 600 puzzles, the moves and the saves are
// nonogram_rules.h, nonogram_flow.h and nonogram_save.cpp from Srijith's PocketPlay, which
// builds on Omer Faruk Inel's touch-licorice-apps, included unchanged from the pinned checkout
// in sources/. This file only draws the board and turns taps into moves.

#include "StickyAppApi.h"
#include "pocketplay/src/games/nonogram/nonogram_save.h"
#include "sticky_kit.h"
#include "sticky_new.h"

namespace {

using kit::put;
using kit::rect;

namespace ng = nonogram;

enum Action { kCell = 1, kMode, kUndo, kClear, kNext, kSizes, kSize, kKeep, kConfirm };

constexpr int kStatusHeight = 40;
constexpr int kMessageHeight = 32;
constexpr int kButtonHeight = 56;
constexpr int kGap = 8;
constexpr int kCluePad = 6;
constexpr int kThick = 3;
// The largest grids save, 40 kept puzzles of each size at 2 bits a cell.
constexpr uint32_t kGridsCapacity = 1 + ng::kSizes * (1 + ng::kKeepGrids * (1 + (12 * 12 + 3) / 4));

const StickyHost* host = nullptr;
// Created in start, because its vectors need the allocation functions in sticky_new.h.
ng::State* state = nullptr;

void save() {
  uint8_t data[1 + ng::SAVE_BYTES];
  data[0] = ng::SAVE_VERSION;
  host->save("state", data, 1 + ng::packState(*state, data + 1));
  const std::vector<uint8_t> grids = ng::packGrids(*state);
  host->save("grids", grids.data(), grids.size());
}

void load() {
  uint8_t data[1 + ng::SAVE_BYTES];
  uint32_t length = 0;
  if (host->load("state", data, sizeof(data), &length) && length > 1)
    ng::unpackState(data[0], data + 1, length - 1, *state);
  std::vector<uint8_t> grids(kGridsCapacity);
  if (host->load("grids", grids.data(), kGridsCapacity, &length)) ng::unpackGrids(grids.data(), length, *state);
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  state = new ng::State();
  load();
  ng::loadPuzzle(*state);
}

char* putSize(char* out, const int n) { return put(put(put(out, n), "x"), n); }

const char* message() {
  switch (state->message) {
    case ng::Message::FillMode:
      return "Taps fill cells.";
    case ng::Message::CrossMode:
      return "Taps mark cells empty with an X.";
    case ng::Message::Solved:
      return "Solved! Next for another.";
    default:
      return state->cross ? "Tap: X or clear. Hold: X." : "Tap: fill or clear. Hold: X.";
  }
}

// Row clues get one slot per number, so the room beside the grid only depends on the size.
void drawBoard(const StickyRect area) {
  const ng::Board& board = state->board;
  const int n = board.puzzle.n;
  const bool small = n >= 10;
  const int font = small ? STICKY_FONT_SMALL : STICKY_FONT_BODY;
  const int step = small ? 22 : 30;
  const int clueWidth = ng::kCap[state->size] * step + kCluePad;
  const int clueHeight = ng::kCap[state->size] * step + kCluePad;
  const int byWidth = (area.w - clueWidth) / n;
  const int byHeight = (area.h - clueHeight) / n;
  const int cell = byWidth < byHeight ? byWidth : byHeight;
  const int side = n * cell;
  const int left = area.x + (area.w - clueWidth - side) / 2 + clueWidth;
  const int top = area.y + (area.h - clueHeight - side) / 2 + clueHeight;
  const int lastRow = board.last >= 0 ? board.last / n : -1;
  const int lastCol = board.last >= 0 ? board.last % n : -1;

  char number[4];
  for (int r = 0; r < n; ++r) {
    const ng::Clue& clue = board.puzzle.rows[r];
    const int y = top + r * cell;
    const int count = static_cast<int>(clue.size());
    for (int k = 0; k < count; ++k) {
      put(number, clue[k]);
      host->text(rect(left - kCluePad - (count - k) * step, y, step, cell), number, font, STICKY_ALIGN_CENTER);
    }
    if (ng::rowDone(board, r))
      host->fill(rect(left - kCluePad - count * step, y + cell / 2 - 1, count * step, 2), true);
    if (r == lastRow) host->frame(rect(left - clueWidth, y + 1, clueWidth - 3, cell - 2));
  }
  for (int c = 0; c < n; ++c) {
    const ng::Clue& clue = board.puzzle.cols[c];
    const int x = left + c * cell;
    const int count = static_cast<int>(clue.size());
    for (int k = 0; k < count; ++k) {
      put(number, clue[k]);
      host->text(rect(x, top - kCluePad - (count - k) * step, cell, step), number, font, STICKY_ALIGN_CENTER);
    }
    if (ng::colDone(board, c)) host->fill(rect(x + cell / 2 - 1, top - kCluePad - count * step, 2, count * step), true);
    if (c == lastCol) host->frame(rect(x + 1, top - clueHeight, cell - 2, clueHeight - 3));
  }

  // Every fifth line and the outside are thicker, to help counting.
  for (int k = 0; k <= n; ++k) {
    const int width = k % 5 == 0 || k == n ? kThick : 1;
    const int offset = width == kThick ? 1 : 0;
    host->fill(rect(left + k * cell - offset, top - 1, width, side + 2), true);
    host->fill(rect(left - 1, top + k * cell - offset, side + 2, width), true);
  }

  // Filled cells are squares a little inside the cell, because less black ghosts less.
  const int inset = cell / 6 > 3 ? cell / 6 : 3;
  for (int i = 0; i < n * n; ++i) {
    const int x = left + (i % n) * cell;
    const int y = top + (i / n) * cell;
    if (board.cells[i] == ng::Filled) {
      host->fill(rect(x + inset, y + inset, cell - 2 * inset + 1, cell - 2 * inset + 1), true);
    } else if (board.cells[i] == ng::Crossed) {
      const int a = inset + 2;
      host->line(x + a, y + a, x + cell - a, y + cell - a, 2);
      host->line(x + cell - a, y + a, x + a, y + cell - a, 2);
    }
    host->hit(rect(x, y, cell, cell), kCell, i);
  }
}

void buildBoard(const StickyRect content) {
  const int n = ng::sizeN(*state);
  const int place = state->place[state->size];
  char line[64];
  char* end = put(put(put(putSize(line, n), "  ·  "), place + 1), "/");
  end = put(end, ng::kBankPuzzles);
  if (ng::solved(state->board))
    put(end, "  ·  Solved!");
  else if (ng::isDone(*state, state->size, place))
    put(end, "  ·  Solved before");
  else
    put(put(end, "  ·  Solved "), ng::doneCount(*state, state->size));
  host->text(rect(content.x, content.y, content.w, kStatusHeight), line, STICKY_FONT_BODY, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - kButtonHeight;
  const int messageTop = buttonsTop - kGap - kMessageHeight;
  const int boardTop = content.y + kStatusHeight + kGap;
  drawBoard(rect(content.x, boardTop, content.w, messageTop - kGap - boardTop));
  host->text(rect(content.x, messageTop, content.w, kMessageHeight), message(), STICKY_FONT_SMALL, STICKY_ALIGN_CENTER);

  char size[8];
  putSize(size, n);
  const char* labels[] = {state->cross ? "X" : "FILL", "UNDO", "CLEAR", "NEXT", size};
  const int actions[] = {kMode, kUndo, kClear, kNext, kSizes};
  const int width = (content.w - 4 * kGap) / 5;
  for (int b = 0; b < 5; ++b)
    host->button(rect(content.x + b * (width + kGap), buttonsTop, width, kButtonHeight), labels[b], actions[b], 0,
                 false);
}

void buildConfirm(const StickyRect content) {
  const int n = ng::sizeN(*state);
  char line[80];
  put(put(put(put(putSize(put(line, "Clear every cell of "), n), " puzzle "), state->place[state->size] + 1), "? "),
      "It can't be undone.");
  const int buttonsTop = content.y + content.h - kButtonHeight;
  host->text(rect(content.x, content.y, content.w, buttonsTop - kGap - content.y), line, STICKY_FONT_BODY,
             STICKY_ALIGN_CENTER);
  const int half = (content.w - kGap) / 2;
  host->button(rect(content.x, buttonsTop, half, kButtonHeight), "KEEP", kKeep, 0, false);
  host->button(rect(content.x + half + kGap, buttonsTop, half, kButtonHeight), "CLEAR", kConfirm, 0, true);
}

// Each size with how many of its puzzles are solved, the one you're on filled.
void buildSizes(const StickyRect content) {
  for (int s = 0; s < ng::kSizes; ++s) {
    char label[32];
    put(put(put(put(putSize(label, ng::kSizeList[s]), "  ·  Solved "), ng::doneCount(*state, s)), "/"),
        ng::kBankPuzzles);
    host->button(rect(content.x, content.y + s * (kButtonHeight + kGap), content.w, kButtonHeight), label, kSize, s,
                 s == state->size);
  }
}

void build() {
  const StickyRect content = host->content();
  switch (state->view) {
    case ng::View::ConfirmClear:
      host->header("CLEAR");
      buildConfirm(content);
      return;
    case ng::View::Sizes:
      host->header("BOARD SIZE");
      buildSizes(content);
      return;
    default:
      host->header("NONOGRAM");
      buildBoard(content);
  }
}

void apply(const ng::Change change) {
  if (change == ng::Change::None) return;
  if (change != ng::Change::View) save();
  host->refresh();
}

// A hold always marks an X, whatever FILL or X says, as in PocketPlay.
void action(const int id, const int value, const bool longPress) {
  switch (id) {
    case kCell:
      return apply(ng::tapAt(*state, value, longPress));
    case kMode:
      return apply(ng::toggleMode(*state));
    case kUndo:
      return apply(ng::undoTap(*state));
    case kClear:
      return apply(ng::askClear(*state));
    case kNext:
      return apply(ng::stepPuzzle(*state, 1));
    case kSizes:
      return apply(ng::openSizes(*state));
    case kSize:
      return apply(ng::chooseSize(*state, value));
    case kKeep:
      return apply(ng::closePage(*state));
    case kConfirm:
      return apply(ng::confirmClear(*state));
    default:
      return;
  }
}

// The side buttons go to the previous and next puzzle, as PocketPlay's Up and Down buttons do.
void nav(const int amount) { apply(ng::stepPuzzle(*state, amount)); }

// Back closes the clear check or the size page before it leaves the app.
bool back() {
  const ng::Change change = ng::closePage(*state);
  apply(change);
  return change != ng::Change::None;
}

void stop() {
  save();
  delete state;
  state = nullptr;
}

// Version 2, because comparing clues compiles to memcmp, which older firmware does not export.
const StickyApp kApp = {
    2,
    "nonogram",
    "Nonogram",
    STICKY_APP_VERSION("1.0.1"),
    start,
    build,
    action,
    nav,
    nullptr,
    back,
    stop,
    nullptr,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");

// The icon from PocketPlay's nonogram_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFFFFFFFFFFFFFFFFFFF77777FFF77777FFF77777FFF77777FFF77777"
    "FFFFFFFFFFFFFFFFFFC00001FFDC001DE0DC001DFFDC001DFFC00001FFC01C01"
    "E0C01C01FFC01C01FFC00001FFC00001E0C00001FFC00001FFC00001FFDC1C1D"
    "E0DC1C1DFFDC1C1DFFC00001FFDC1C1DE0DC1C1DFFDC1C1DFFC00001FFFFFFFF");
