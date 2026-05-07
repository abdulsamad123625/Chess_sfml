#pragma once

#include "Move.h"

#include <vector>

namespace chess::engine {

class Board;

class MoveGen {
public:
    static std::vector<Move> generatePseudoLegalMoves(const Board& board, bool capturesOnly = false);
    static std::vector<Move> generateLegalMoves(Board& board, bool capturesOnly = false);
};

} // namespace chess::engine
