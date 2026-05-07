#pragma once

#include "Move.h"

#include <chrono>

namespace chess::engine {

class Board;

struct SearchResult {
    Move bestMove;
    int score = 0;
    int depthReached = 0;
    int nodes = 0;
    bool completed = false;
};

class Search {
public:
    Search() = default;

    SearchResult findBestMove(Board& board, int maxDepth, int timeMs);

private:
    int alphaBeta(Board& board, int depth, int alpha, int beta, int ply);
    int quiescence(Board& board, int alpha, int beta);
    int scoreMove(const Board& board, const Move& move) const;
    bool outOfTime() const;

    std::chrono::steady_clock::time_point m_deadline;
    int m_nodes = 0;
    bool m_stop = false;
};

} // namespace chess::engine
