/*      _____                __    ______
 *     / ___ \              / /   /___  /
 *    / /__/ /___  ____  __/ /_______/ /    ____  ____
 *   / _____/ __ \/ __ \/_   _/ __  / /    / __ \/ __ \
 *  / /    /  ___/ / / / / /_/ /_/ / /____/  ___/ / / /
 * /_/     \____/_/ /_/ /___/\__,_/______/\____/_/ /_/
 *
 * PentaZen, a Gomoku/Renju playing engine developed by Sun Yuliang.
 */

#pragma once

#include <iostream>

#include "type.h"

namespace PentaZen {

// Board holds data for board operations in game playing and searching
class Board {
  friend std::ostream& operator<<(std::ostream& os, const Board& bd);

 public:
  Board();
  Board(const Board& bd);
  Board& operator=(const Board& bd);

  void reset();
  void doMove(Move m);
  void undoMove();

 private:
  int moveCnt;
  Piece sideToMove;

  Piece board[BOARD_CAPACITY_2D];
  Move moveList[BOARD_SIZE_2D + 1];  // Plus one for null move
};

std::ostream& operator<<(std::ostream& os, const Board& bd);

}  // namespace PentaZen
