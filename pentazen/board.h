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

#include <array>
#include <vector>

#include "../pentazen/movelist.h"
#include "../pentazen/type.h"

enum SideType { US, OPP };
enum Operation { INC, DEC };

class PZBoard;

// NArray is a generic N-dimensional array. The first template parameter T is
// the base type of the array, the other template parameters (Size and Sizes)
// encode the dimensions of the array.
template<typename T, int Size, int... Sizes>
struct NArray : public std::array<NArray<T, Sizes...>, Size> {
  // Fill the array with v
  void fill(const T& v) {
    T* p = reinterpret_cast<T*>(this);
    std::fill(p, p + sizeof(*this) / sizeof(T), v);
  }
};

template<typename T, int Size>
struct NArray<T, Size> : public std::array<T, Size> {};

// Interval struct stores a begin and an end index with some basic functions,
// working like iterators
struct Interval {
  void init(int bg, int ed) {
    begin_p = bg;
    end_p = ed;
  }
  int begin() const { return begin_p; }
  int end() const { return end_p; }
  int length() const { return end_p - begin_p; }
  void set_begin(int bg) { begin_p = bg; }
  void set_end(int ed) { end_p = ed; }

 private:
  int begin_p;
  int end_p;
};

// F3Pack class wraps up the necessary information of one F3
struct F3Pack {
  // More than one F3 in a line is not considered
  static constexpr int F4a_SIZE = 2;
  static constexpr int F3d_SIZE = 3;

  PZPiece piece;
  PZMove move;
  PZDirection direction;
  PZMove F4a[F4a_SIZE];
  PZMove F3d[F3d_SIZE];
  int vind;
  int gen;

  F3Pack(PZPiece p, PZMove m, PZDirection d, int ind);
  bool valid() const;
  template<PZRule>
  void update(const PZBoard& bd);
};

typedef std::vector<F3Pack> F3Packs;

inline F3Pack::F3Pack(PZPiece p, PZMove m, PZDirection d, int ind) {
  piece = p;
  move = m;
  direction = d;
  vind = ind;
  gen = 0;
  memset(F4a, 0, sizeof(F4a));
  memset(F3d, 0, sizeof(F3d));
}

inline bool F3Pack::valid() const {
  return F4a[0] == PZ_MOVE_NONE || F3d[0] == PZ_MOVE_NONE ? false : true;
}

inline bool operator==(const F3Pack& lhs, const F3Pack& rhs) {
  return lhs.piece == rhs.piece && lhs.vind == rhs.vind;
}

// PZBoard class is the most important class, storing all necessary information
// for board operations in searching and game playing
class PZBoard {
  friend std::ostream& operator<<(std::ostream& os, PZBoard& bd);
  friend struct F3Pack;
  friend class MoveGen;

 public:
  PZBoard();
  PZBoard(const PZBoard& bd);
  PZBoard& operator=(const PZBoard& bd);

  void reset();

  bool is_empty() const;
  bool is_empty(PZMove m) const;
  PZMove last_move(int n) const;
  PZMove defend_B4() const;
  void switch_side_to_move();

  ZobristKey key_after(PZMove m) const;

  int query(PZPiece p, PZMaterial m) const;
  int query_inc(PZPiece p, PZMaterial m) const;
  int query_vcf(PZPiece p, PZMove m) const;
  template<SideType, Operation>
  int query(PZPiece p, PZMove m, PZMaterial mat) const;
  bool is_quiet() const;
  bool is_quiet(PZMove m) const;

  Score see_of(PZMove m) const;
  Score evaluate() const;

  void do_move(PZMove m);
  void undo_move();

  PZPiece check_wld_already() const;
  PZPiece check_wld(int& offset) const;
  bool is_foul(PZMove m);

 public:
  // Data members
  int pieceCnt;
  PZPiece sideToMove;
  PZPiece oppoToMove;
  ZobristKey key;

 private:
  // Helper tables
  static NArray<int, PZ_MOVE_CAPACITY, PZ_DIRECTION_NUM> indexOfTable;
  static NArray<int, PZ_MOVE_CAPACITY, PZ_DIRECTION_NUM> indexOnTable;
  static NArray<Score, 16384> seeTable;

  // High level helpers
  int index_of(PZMove m, PZDirection d) const;
  int index_on(PZMove m, PZDirection d) const;
  void update_vectorBoard(PZMove m);
  void restore_vectorBoard(PZMove m);
  void update_material_see(PZMove m);
  void restore_see(PZMove m);
  void update_interval(PZMove m);
  void restore_interval(PZMove m);
  void update_movelist(PZMove m);

  // Low level helpers
  int query_vectorBoard(PZPiece p, int vind, const Interval& itv) const;
  bool query_see(PZPiece p, int vind, int sind, uint32_t mask) const;
  template<Operation>
  void line_update(PZPiece p, PZMove m, PZDirection d, const Interval& itv);
  void F3Packs_update();
  void table_init();

  // Multi-dimensional array members
  NArray<PZMove, PZ_MOVE_SIZE> pieceList;
  NArray<PZPiece, PZ_MOVE_CAPACITY> board;
  NArray<int16_t, PZ_PIECE_NUM, PZ_MATERIAL_NUM> materialInc;
  NArray<int16_t, STACK_SIZE, PZ_PIECE_NUM, PZ_MATERIAL_NUM> material;
  NArray<Score, STACK_SIZE, PZ_PIECE_NUM> score;
  NArray<uint32_t, STACK_SIZE, PZ_PIECE_NUM, PZ_DIRECTION_NUM, BOARD_SIDE> seeStack;
  NArray<uint32_t, PZ_PIECE_NUM, VECTOR_SIZE, BOARD_SIDE> see;
  NArray<uint32_t, PZ_PIECE_NUM, VECTOR_SIZE> vectorBoard;
  NArray<Interval, PZ_PIECE_NUM, VECTOR_SIZE, BOARD_SIDE> interval;
  NArray<MoveList<PZMove>, STACK_SIZE> mListStack;
  NArray<F3Packs, STACK_SIZE> F3Stack;
  NArray<PZMove, STACK_SIZE> B4dStack;
  NArray<bool, STACK_SIZE> updatedInterval;
  NArray<bool, STACK_SIZE> updatedMoveList;
  NArray<int, PZ_PIECE_NUM> F3FormedCnt;

  bool tableGenerated = false;
  std::mutex mutex;
};

std::ostream& operator<<(std::ostream& os, const PZBoard& bd);

inline bool PZBoard::is_empty() const {
  return pieceCnt == 0;
}

inline bool PZBoard::is_empty(PZMove m) const {
  return board[m] == PZ_EMPTY;
}

inline PZMove PZBoard::last_move(int n) const {
  assert(pieceCnt >= n);

  return pieceList[pieceCnt - n];
}

inline PZMove PZBoard::defend_B4() const {
  return B4dStack[pieceCnt];
}

inline void PZBoard::switch_side_to_move() {
  sideToMove = ~sideToMove;
  oppoToMove = ~oppoToMove;
}

inline int PZBoard::query(PZPiece p, PZMaterial m) const {
  return material[pieceCnt][p][m];
}

inline int PZBoard::query_inc(PZPiece p, PZMaterial m) const {
  return materialInc[p][m];
}

inline int PZBoard::query_vcf(PZPiece p, PZMove m) const {
  assert(is_ok(m));

  int ret = 0;

  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    ret += query_see(p, index_of(m, d), index_on(m, d), 1u << 31);

  return ret;
}

template<>
inline int PZBoard::query<US, INC>(PZPiece p, PZMove m, PZMaterial mat) const {
  assert(is_ok(m));
  assert(PZ_C6 <= mat && mat <= PZ_B1);

  int ret = 0;

  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    ret += query_see(p, index_of(m, d), index_on(m, d), 1u << mat);

  return ret;
}

template<>
inline int PZBoard::query<OPP, DEC>(PZPiece p, PZMove m, PZMaterial mat) const {
  assert(is_ok(m));
  assert(PZ_B4 <= mat && mat <= PZ_B1);

  int ret = 0;

  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    ret += query_see(~p, index_of(m, d), index_on(m, d), 1u << (mat + 21));

  return ret;
}

inline bool PZBoard::is_quiet() const {
  return query(PZ_BLACK, PZ_B4) || query(PZ_BLACK, PZ_F3) || query(PZ_WHITE, PZ_B4) || query(PZ_WHITE, PZ_F3) ? false
                                                                                                              : true;
}

inline bool PZBoard::is_quiet(PZMove m) const {
  return query<US, INC>(sideToMove, m, PZ_B4) || query<US, INC>(sideToMove, m, PZ_F3) ? false : true;
}

// Return see value of the move.
inline Score PZBoard::see_of(PZMove m) const {
  Score ret = SCORE_ZERO;

  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    ret += seeTable[get_bits<uint32_t>(see[sideToMove][index_of(m, d)][index_on(m, d)], 3, 17)] -
           seeTable[get_bits<uint32_t>(see[oppoToMove][index_of(m, d)][index_on(m, d)], 17, 31)];

  return ret;
}

// Return static evaluation for side to move
inline Score PZBoard::evaluate() const {
  return pieceCnt > 0 ? (score[pieceCnt][sideToMove] - score[pieceCnt][oppoToMove] + score[pieceCnt - 1][sideToMove] -
                         score[pieceCnt - 1][oppoToMove]) /
                          2
                      : SCORE_ZERO;
}

inline int PZBoard::index_of(PZMove m, PZDirection d) const {
  return indexOfTable[m][d];
}

inline int PZBoard::index_on(PZMove m, PZDirection d) const {
  return indexOnTable[m][d];
}

inline void PZBoard::update_vectorBoard(PZMove m) {
  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    set_bit<uint32_t>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline void PZBoard::restore_vectorBoard(PZMove m) {
  for(auto d = PZDirection(0); d != PZ_DIRECTION_NUM; ++d)
    reset_bit<uint32_t>(vectorBoard[sideToMove][index_of(m, d)], index_on(m, d));
}

inline int PZBoard::query_vectorBoard(PZPiece p, int vind, const Interval& itv) const {
  return get_bits<uint32_t>(vectorBoard[p][vind], itv.begin(), itv.end());
}

inline bool PZBoard::query_see(PZPiece p, int vind, int sind, uint32_t mask) const {
  return see[p][vind][sind] & mask;
}
