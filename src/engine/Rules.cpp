#include "Rules.h"

#include "Board.h"
#include "MoveGen.h"

#include <array>

namespace chess::engine {
namespace {

[[nodiscard]] int fileOf(const int sq) { return sq % 8; }
[[nodiscard]] int rankOf(const int sq) { return sq / 8; }

} // namespace

bool Rules::isSquareAttacked(const Board& board, const int square, const bool byWhite) {
    const auto& sq = board.squares();
    const int pawn = byWhite ? WhitePawn : BlackPawn;
    const int knight = byWhite ? WhiteKnight : BlackKnight;
    const int bishop = byWhite ? WhiteBishop : BlackBishop;
    const int rook = byWhite ? WhiteRook : BlackRook;
    const int queen = byWhite ? WhiteQueen : BlackQueen;
    const int king = byWhite ? WhiteKing : BlackKing;

    const int forward = byWhite ? 1 : -1;
    const int pawnLeft = square - (forward * 8) - 1;
    const int pawnRight = square - (forward * 8) + 1;
    if (pawnLeft >= 0 && pawnLeft < 64 && fileOf(pawnLeft) == fileOf(square) - 1 && sq[pawnLeft] == pawn) {
        return true;
    }
    if (pawnRight >= 0 && pawnRight < 64 && fileOf(pawnRight) == fileOf(square) + 1 && sq[pawnRight] == pawn) {
        return true;
    }

    constexpr std::array<int, 8> knightOffsets = {15, 17, 10, 6, -15, -17, -10, -6};
    for (const int o : knightOffsets) {
        const int target = square + o;
        if (target < 0 || target >= 64) {
            continue;
        }
        const int df = std::abs(fileOf(target) - fileOf(square));
        const int dr = std::abs(rankOf(target) - rankOf(square));
        if ((df == 1 && dr == 2) || (df == 2 && dr == 1)) {
            if (sq[target] == knight) {
                return true;
            }
        }
    }

    constexpr std::array<int, 4> bishopDirs = {9, 7, -9, -7};
    for (const int dir : bishopDirs) {
        int cur = square;
        while (true) {
            const int next = cur + dir;
            if (next < 0 || next >= 64) {
                break;
            }
            if (std::abs(fileOf(next) - fileOf(cur)) != 1) {
                break;
            }
            cur = next;
            if (sq[cur] != Empty) {
                if (sq[cur] == bishop || sq[cur] == queen) {
                    return true;
                }
                break;
            }
        }
    }

    constexpr std::array<int, 4> rookDirs = {8, -8, 1, -1};
    for (const int dir : rookDirs) {
        int cur = square;
        while (true) {
            const int next = cur + dir;
            if (next < 0 || next >= 64) {
                break;
            }
            if ((dir == 1 || dir == -1) && rankOf(next) != rankOf(cur)) {
                break;
            }
            cur = next;
            if (sq[cur] != Empty) {
                if (sq[cur] == rook || sq[cur] == queen) {
                    return true;
                }
                break;
            }
        }
    }

    constexpr std::array<int, 8> kingOffsets = {8, -8, 1, -1, 9, -9, 7, -7};
    for (const int o : kingOffsets) {
        const int target = square + o;
        if (target < 0 || target >= 64) {
            continue;
        }
        if (std::abs(fileOf(target) - fileOf(square)) > 1 || std::abs(rankOf(target) - rankOf(square)) > 1) {
            continue;
        }
        if (sq[target] == king) {
            return true;
        }
    }

    return false;
}

bool Rules::isInCheck(const Board& board, const bool whiteKing) {
    const int kingSq = board.kingSquare(whiteKing);
    if (kingSq < 0) {
        return false;
    }
    return isSquareAttacked(board, kingSq, !whiteKing);
}

bool Rules::isCheckmate(Board& board) {
    if (!isInCheck(board, board.whiteToMove())) {
        return false;
    }
    const auto legalMoves = MoveGen::generateLegalMoves(board);
    return legalMoves.empty();
}

bool Rules::isStalemate(Board& board) {
    if (isInCheck(board, board.whiteToMove())) {
        return false;
    }
    const auto legalMoves = MoveGen::generateLegalMoves(board);
    return legalMoves.empty();
}

bool Rules::isInsufficientMaterial(const Board& board) {
    int whiteBishops = 0;
    int blackBishops = 0;
    int whiteKnights = 0;
    int blackKnights = 0;
    int whiteBishopDark = 0;
    int whiteBishopLight = 0;
    int blackBishopDark = 0;
    int blackBishopLight = 0;

    const auto& squares = board.squares();
    for (int sq = 0; sq < 64; ++sq) {
        const int piece = squares[sq];
        switch (piece) {
            case WhitePawn:
            case BlackPawn:
            case WhiteRook:
            case BlackRook:
            case WhiteQueen:
            case BlackQueen:
                return false;
            case WhiteBishop: {
                ++whiteBishops;
                const bool dark = ((sq / 8 + sq % 8) % 2) != 0;
                if (dark) {
                    ++whiteBishopDark;
                } else {
                    ++whiteBishopLight;
                }
                break;
            }
            case BlackBishop: {
                ++blackBishops;
                const bool dark = ((sq / 8 + sq % 8) % 2) != 0;
                if (dark) {
                    ++blackBishopDark;
                } else {
                    ++blackBishopLight;
                }
                break;
            }
            case WhiteKnight:
                ++whiteKnights;
                break;
            case BlackKnight:
                ++blackKnights;
                break;
            default:
                break;
        }
    }

    const int whiteMinor = whiteBishops + whiteKnights;
    const int blackMinor = blackBishops + blackKnights;
    const int totalMinor = whiteMinor + blackMinor;

    if (totalMinor == 0) {
        return true;
    }
    if (totalMinor == 1) {
        return true;
    }

    if (whiteKnights == 0 && blackKnights == 0 && whiteBishops == 1 && blackBishops == 1) {
        const bool whiteDark = whiteBishopDark == 1;
        const bool blackDark = blackBishopDark == 1;
        return whiteDark == blackDark;
    }

    return false;
}

bool Rules::isDrawByFiftyMove(const Board& board) {
    // Threshold reached (or exceeded due to continued play) after 100 half-moves.
    return board.halfmoveClock() >= 100;
}

bool Rules::isDrawByThreefold(const Board& board) {
    return board.isThreefoldRepetition();
}

} // namespace chess::engine
