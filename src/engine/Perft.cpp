#include "Perft.h"

#include "Board.h"
#include "MoveGen.h"

#include <iostream>

namespace chess::engine {

uint64_t Perft::run(Board& board, const int depth) {
    if (depth == 0) {
        return 1;
    }

    const auto moves = MoveGen::generateLegalMoves(board);
    if (depth == 1) {
        return moves.size();
    }

    uint64_t nodes = 0;
    for (const Move& move : moves) {
        if (!board.makeMove(move)) {
            continue;
        }
        nodes += run(board, depth - 1);
        board.unmakeMove();
    }
    return nodes;
}

uint64_t Perft::divide(Board& board, const int depth) {
    const auto moves = MoveGen::generateLegalMoves(board);
    uint64_t total = 0;
    for (const Move& move : moves) {
        if (!board.makeMove(move)) {
            continue;
        }
        const uint64_t nodes = run(board, depth - 1);
        board.unmakeMove();
        total += nodes;
        std::cout << move.toUci() << ": " << nodes << '\n';
    }
    std::cout << "Total: " << total << '\n';
    return total;
}

} // namespace chess::engine
