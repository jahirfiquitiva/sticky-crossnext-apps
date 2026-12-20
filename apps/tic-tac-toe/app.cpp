// Tic-Tac-Toe for Sticky CrossNext. The rules and the computer player are Srijith's
// tictactoe_rules.h and tictactoe_brain.h from PocketPlay, included unchanged from the pinned
// checkout in sources/. This file only draws the board and turns taps into moves.

#include "StickyAppApi.h"
#include "sticky_kit.h"
#include "pocketplay/src/games/tictactoe/tictactoe_brain.h"
#include "pocketplay/src/games/tictactoe/tictactoe_rules.h"

namespace {

using kit::rect;

namespace ttt = tictactoe;

enum Action { kCell = 1, kMode, kNewGame };
// Against the computer, you play X and move first.
enum Mode : uint8_t { kTwoPlayers, kEasy, kHard, kModeCount };
constexpr const char* kModeLabels[kModeCount] = {"2 PLAYERS", "EASY", "HARD"};

constexpr int kButtonHeight = 56;
constexpr int kStatusHeight = 48;
constexpr int kGap = 12;
constexpr int kGrid = 4;

struct Saved {
  ttt::Game game;
  uint8_t mode;
};

const StickyHost* host = nullptr;
Saved saved;
ttt::Rng rng;

void save() { host->save("state", &saved, sizeof(saved)); }

void newGame() { ttt::start(saved.game); }

const char* status() {
  const bool computer = saved.mode != kTwoPlayers;
  switch (saved.game.outcome) {
    case ttt::Outcome::XWins:
      return computer ? "YOU WIN" : "X WINS";
    case ttt::Outcome::OWins:
      return computer ? "THE COMPUTER WINS" : "O WINS";
    case ttt::Outcome::Draw:
      return "A DRAW";
    case ttt::Outcome::Running:
      break;
  }
  if (computer) return "YOUR TURN";
  return saved.game.turn == ttt::kX ? "X TO PLAY" : "O TO PLAY";
}

void start(const StickyHost* stickyHost) {
  host = stickyHost;
  rng.state ^= host->millis();
  uint32_t length = 0;
  if (host->load("state", &saved, sizeof(saved), &length) && length == sizeof(saved) && saved.mode < kModeCount)
    return;
  saved.mode = kEasy;
  newGame();
}

void drawMark(const int cell, const int left, const int top, const int size) {
  const int cx = left + size / 2;
  const int cy = top + size / 2;
  const int reach = size * 3 / 10;
  const int weight = size / 11;
  if (saved.game.cell[cell] == ttt::kX) {
    host->line(cx - reach, cy - reach, cx + reach, cy + reach, weight);
    host->line(cx - reach, cy + reach, cx + reach, cy - reach, weight);
  } else if (saved.game.cell[cell] == ttt::kO) {
    host->disc(cx, cy, reach + weight / 2, true);
    host->disc(cx, cy, reach - weight / 2, false);
  }
}

void build() {
  host->header("TIC-TAC-TOE");
  const StickyRect content = host->content();
  host->text(rect(content.x, content.y, content.w, kStatusHeight), status(), STICKY_FONT_TITLE, STICKY_ALIGN_CENTER);

  const int buttonsTop = content.y + content.h - 2 * kButtonHeight - kGap;
  const int room = buttonsTop - kGap - (content.y + kStatusHeight + kGap);
  const int cellSize = (room < content.w ? room : content.w) / ttt::kSize;
  const int boardSize = cellSize * ttt::kSize;
  const int boardLeft = content.x + (content.w - boardSize) / 2;
  const int boardTop = content.y + kStatusHeight + kGap;
  for (int i = 1; i < ttt::kSize; ++i) {
    host->fill(rect(boardLeft + i * cellSize - kGrid / 2, boardTop, kGrid, boardSize), true);
    host->fill(rect(boardLeft, boardTop + i * cellSize - kGrid / 2, boardSize, kGrid), true);
  }
  int line[ttt::kLine] = {-1, -1, -1};
  if (saved.game.outcome == ttt::Outcome::XWins || saved.game.outcome == ttt::Outcome::OWins)
    ttt::winningLine(saved.game, saved.game.turn, line);
  for (int cell = 0; cell < ttt::kCells; ++cell) {
    const int left = boardLeft + (cell % ttt::kSize) * cellSize;
    const int top = boardTop + (cell / ttt::kSize) * cellSize;
    drawMark(cell, left, top, cellSize);
    // The winning line is framed, because marks can only be drawn in black.
    for (const int won : line)
      if (won == cell) host->frame(rect(left + 10, top + 10, cellSize - 20, cellSize - 20));
    host->hit(rect(left, top, cellSize, cellSize), kCell, cell);
  }

  const int modeWidth = (content.w - (kModeCount - 1) * kGap) / kModeCount;
  for (int mode = 0; mode < kModeCount; ++mode)
    host->button(rect(content.x + mode * (modeWidth + kGap), buttonsTop, modeWidth, kButtonHeight),
                 kModeLabels[mode], kMode, mode, mode == saved.mode);
  host->button(rect(content.x, buttonsTop + kButtonHeight + kGap, content.w, kButtonHeight), "NEW GAME", kNewGame,
               0, false);
}

void action(const int id, const int value, bool) {
  switch (id) {
    case kCell:
      if (!ttt::place(saved.game, value)) return;
      if (saved.mode != kTwoPlayers && !ttt::over(saved.game))
        ttt::place(saved.game, ttt::chooseCell(saved.game, saved.mode == kHard ? ttt::Level::Hard : ttt::Level::Easy, rng));
      break;
    case kMode:
      if (value == saved.mode) return;
      saved.mode = static_cast<uint8_t>(value);
      newGame();
      break;
    case kNewGame:
      newGame();
      break;
    default:
      return;
  }
  save();
  host->refresh();
}

void stop() { save(); }

const StickyApp kApp = {
    1, "tic-tac-toe", "Tic-Tac-Toe", STICKY_APP_VERSION("1.0.0"), start, build, action, nullptr,
    nullptr, nullptr, stop,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) const StickyApp* sticky_app(void) { return &kApp; }

STICKY_APP_TYPE("game");
STICKY_APP_TITLE("Tic-Tac-Toe");

// The icon from PocketPlay's tictactoe_icon.h.
STICKY_APP_ICON(
    "FFFFFFFFFFFE7FFFFFC003FFFF8001FFFE07E07FFC3FFC3FF87FFE1FF1FFFF8F"
    "F1FFFF8FE3FFFFC7C7FFFFE7C7E7E7E3CFE3C7E3CFF18FF3CFF81FF38FFC3FF1"
    "8FFC3FF1CFF81FF3CFF18FF3C7E3C7E3C7E7E7E3C7FFFFE7E3FFFFC7F1FFFF8F"
    "F1FFFF0FF87FFE1FFC3FFC3FFE07E07FFF8001FFFFE007FFFFFE7FFFFFFFFFFF");
