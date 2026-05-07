#include "Eval.h"

#include "Board.h"

#include <array>
#include <cstdlib>

namespace chess::engine {
namespace {

constexpr std::array<int, 7> pieceValues = {0, 100, 320, 330, 500, 900, 20000};

constexpr std::array<int, 64> pawnPst = {
    0, 0, 0, 0, 0, 0, 0, 0,
    5, 10, 10, -20, -20, 10, 10, 5,
    5, -5, -10, 0, 0, -10, -5, 5,
    0, 0, 0, 20, 20, 0, 0, 0,
    5, 5, 10, 25, 25, 10, 5, 5,
    10, 10, 20, 30, 30, 20, 10, 10,
    50, 50, 50, 50, 50, 50, 50, 50,
    0, 0, 0, 0, 0, 0, 0, 0
};

constexpr std::array<int, 64> knightPst = {
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20, 0, 5, 5, 0, -20, -40,
    -30, 5, 10, 15, 15, 10, 5, -30,
    -30, 0, 15, 20, 20, 15, 0, -30,
    -30, 5, 15, 20, 20, 15, 5, -30,
    -30, 0, 10, 15, 15, 10, 0, -30,
    -40, -20, 0, 0, 0, 0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50
};

constexpr std::array<int, 64> bishopPst = {
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 10, 10, 5, 0, -10,
    -10, 5, 5, 10, 10, 5, 5, -10,
    -10, 0, 10, 10, 10, 10, 0, -10,
    -10, 10, 10, 10, 10, 10, 10, -10,
    -10, 5, 0, 0, 0, 0, 5, -10,
    -20, -10, -10, -10, -10, -10, -10, -20
};

constexpr std::array<int, 64> rookPst = {
    0, 0, 0, 5, 5, 0, 0, 0,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    5, 10, 10, 10, 10, 10, 10, 5,
    0, 0, 0, 0, 0, 0, 0, 0
};

constexpr std::array<int, 64> queenPst = {
    -20, -10, -10, -5, -5, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 5, 5, 5, 0, -10,
    -5, 0, 5, 5, 5, 5, 0, -5,
    0, 0, 5, 5, 5, 5, 0, -5,
    -10, 5, 5, 5, 5, 5, 0, -10,
    -10, 0, 5, 0, 0, 0, 0, -10,
    -20, -10, -10, -5, -5, -10, -10, -20
};

constexpr std::array<int, 64> kingPst = {
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
    20, 20, 0, 0, 0, 0, 20, 20,
    20, 30, 10, 0, 0, 10, 30, 20
};

int mirror(const int sq) {
    const int file = sq % 8;
    const int rank = sq / 8;
    return (7 - rank) * 8 + file;
}

int pstValue(const int piece, const int sq) {
    const bool white = piece > 0;
    const int absP = std::abs(piece);
    const int idx = white ? sq : mirror(sq);
    switch (absP) {
        case WhitePawn: return pawnPst[idx];
        case WhiteKnight: return knightPst[idx];
        case WhiteBishop: return bishopPst[idx];
        case WhiteRook: return rookPst[idx];
        case WhiteQueen: return queenPst[idx];
        case WhiteKing: return kingPst[idx];
        default: return 0;
    }
}

int kingSafety(const Board& board, const bool white) {
    const int kingSq = board.kingSquare(white);
    if (kingSq < 0) return 0;

    const int rank = kingSq / 8;
    const int file = kingSq % 8;
    const int pawn = white ? WhitePawn : BlackPawn;
    const int dir = white ? -1 : 1;

    int shield = 0;
    for (int df = -1; df <= 1; ++df) {
        const int f = file + df;
        const int r = rank + dir;
        if (f < 0 || f > 7 || r < 0 || r > 7) continue;
        const int sq = r * 8 + f;
        if (board.pieceAt(sq) == pawn) {
            shield += 6;
        }
    }
    return shield;
}

} // namespace

int Eval::evaluate(Board& board) {
    int score = 0;

    for (int sq = 0; sq < 64; ++sq) {
        const int piece = board.pieceAt(sq);
        if (piece == Empty) continue;
        const int absP = std::abs(piece);
        const int pieceScore = pieceValues[absP] + pstValue(piece, sq);
        score += (piece > 0 ? pieceScore : -pieceScore);
    }

    score += kingSafety(board, true);
    score -= kingSafety(board, false);

    return board.whiteToMove() ? score : -score;
}

} // namespace chess::engine
