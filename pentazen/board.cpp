/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#include "board.h"

#include <iomanip>

#include "pattern_f.h"
#include "pattern_s.h"

namespace PentaZen {

Board::Board() {
  reset();
}

Board::Board(const Board& other) {
  moveCnt = other.moveCnt;
  sideToMove = other.sideToMove;
  std::memcpy(board, other.board, sizeof(board));
  std::memcpy(moveList, other.moveList, sizeof(moveList));
}

Board& Board::operator=(const Board& other) {
  moveCnt = other.moveCnt;
  sideToMove = other.sideToMove;
  std::memcpy(board, other.board, sizeof(board));
  std::memcpy(moveList, other.moveList, sizeof(moveList));
  return *this;
}

void Board::reset() {
  moveCnt = 0;

  // Set board by square type
  for(auto i = 0; i < BOARD_CAPACITY_2D; ++i) {
    Move m(i);
    board[i] = m.isLegal() ? EMPTY : PIECE_OUT;
  }
}

void Board::doMove(Move m) {
  moveList[moveCnt++] = m;
  board[m.raw()] = sideToMove;
  sideToMove = ~sideToMove;
}

void Board::undoMove() {
  Move m = moveList[--moveCnt];
  board[m.raw()] = EMPTY;
  sideToMove = ~sideToMove;
}

// Print the board for test and debug.
std::ostream& operator<<(std::ostream& os, const Board& bd) {
  // Display Board
  for(auto r = 0; r < BOARD_SIZE; ++r) {
    for(auto f = 0; f < BOARD_SIZE; ++f) {
      Move m(r, f);
      std::cout << bd.board[m.raw()] << " ";
    }
    std::cout << BOARD_SIZE - r << "\n";
  }

  for(auto i = 0; i < BOARD_SIZE; ++i) {
    std::cout << std::left << std::setw(2) << char('A' + i) << std::right;
  }

  // Display move list and side to move
  std::cout << "\n" << bd.moveCnt << (bd.moveCnt < 2 ? " move " : " moves ");
  for(auto i = 0; i < bd.moveCnt; ++i) {
    std::cout << bd.moveList[i] << " ";
  }
  std::cout << "\nside to move " << bd.sideToMove;

  std::cout << std::endl;
  return os;
}

}  // namespace PentaZen
