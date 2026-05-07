#pragma once

namespace chess::engine {

class Board;

class Rules {
public:
    static bool isSquareAttacked(const Board& board, int square, bool byWhite);
    static bool isInCheck(const Board& board, bool whiteKing);
    static bool isCheckmate(Board& board);
    static bool isStalemate(Board& board);
    static bool isInsufficientMaterial(const Board& board);
    static bool isDrawByFiftyMove(const Board& board);
    static bool isDrawByThreefold(const Board& board);
};

} // namespace chess::engine
