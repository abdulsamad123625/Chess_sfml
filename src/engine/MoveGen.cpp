#include "MoveGen.h"

#include "Board.h"
#include "Rules.h"

#include <array>
#include <cstdlib>

namespace chess::engine {
namespace {

[[nodiscard]] int fileOf(const int sq) { return sq % 8; }
[[nodiscard]] int rankOf(const int sq) { return sq / 8; }

void addPromotionMoves(std::vector<Move>& out, const int from, const int to, const bool white, MoveFlag extraFlags) {
    const int sign = white ? 1 : -1;
    for (const int basePiece : {WhiteQueen, WhiteRook, WhiteBishop, WhiteKnight}) {
        Move m;
        m.from = from;
        m.to = to;
        m.promotionPiece = sign * basePiece;
        m.flags = extraFlags | MoveFlag::Promotion;
        out.push_back(m);
    }
}

} // namespace

std::vector<Move> MoveGen::generatePseudoLegalMoves(const Board& board, const bool capturesOnly) {
    std::vector<Move> moves;
    const bool white = board.whiteToMove();
    const auto& sq = board.squares();

    for (int from = 0; from < 64; ++from) {
        const int p = sq[from];
        if (p == Empty) continue;
        if (white && p < 0) continue;
        if (!white && p > 0) continue;

        const int absP = std::abs(p);
        const int f = fileOf(from);
        const int r = rankOf(from);

        if (absP == WhitePawn) {
            const int forward = white ? 8 : -8;
            const int startRank = white ? 1 : 6;
            const int promoRank = white ? 6 : 1;
            const int enPassant = board.enPassantSquare();

            const int one = from + forward;
            if (!capturesOnly && one >= 0 && one < 64 && sq[one] == Empty) {
                if (r == promoRank) {
                    addPromotionMoves(moves, from, one, white, MoveFlag::Quiet);
                } else {
                    moves.push_back(Move{from, one, 0, MoveFlag::Quiet});
                }
                const int two = from + 2 * forward;
                if (r == startRank && sq[two] == Empty) {
                    moves.push_back(Move{from, two, 0, MoveFlag::DoublePawnPush});
                }
            }

            for (const int side : {-1, 1}) {
                const int tf = f + side;
                if (tf < 0 || tf > 7) continue;
                const int to = from + forward + side;
                if (to < 0 || to >= 64) continue;

                if (sq[to] != Empty && ((white && sq[to] < 0) || (!white && sq[to] > 0))) {
                    if (r == promoRank) {
                        addPromotionMoves(moves, from, to, white, MoveFlag::Capture);
                    } else {
                        moves.push_back(Move{from, to, 0, MoveFlag::Capture});
                    }
                }

                if (to == enPassant) {
                    moves.push_back(Move{from, to, 0, MoveFlag::Capture | MoveFlag::EnPassant});
                }
            }
            continue;
        }

        if (absP == WhiteKnight) {
            constexpr std::array<int, 8> offsets = {15, 17, 10, 6, -15, -17, -10, -6};
            for (const int o : offsets) {
                const int to = from + o;
                if (to < 0 || to >= 64) continue;
                const int df = std::abs(fileOf(to) - f);
                const int dr = std::abs(rankOf(to) - r);
                if (!((df == 1 && dr == 2) || (df == 2 && dr == 1))) continue;

                if (sq[to] == Empty) {
                    if (!capturesOnly) moves.push_back(Move{from, to, 0, MoveFlag::Quiet});
                } else if ((white && sq[to] < 0) || (!white && sq[to] > 0)) {
                    moves.push_back(Move{from, to, 0, MoveFlag::Capture});
                }
            }
            continue;
        }

        if (absP == WhiteKing) {
            constexpr std::array<int, 8> offsets = {8, -8, 1, -1, 9, -9, 7, -7};
            for (const int o : offsets) {
                const int to = from + o;
                if (to < 0 || to >= 64) continue;
                if (std::abs(fileOf(to) - f) > 1 || std::abs(rankOf(to) - r) > 1) continue;

                if (sq[to] == Empty) {
                    if (!capturesOnly) moves.push_back(Move{from, to, 0, MoveFlag::Quiet});
                } else if ((white && sq[to] < 0) || (!white && sq[to] > 0)) {
                    moves.push_back(Move{from, to, 0, MoveFlag::Capture});
                }
            }

            if (!capturesOnly) {
                if (white && from == 4) {
                    if ((board.castlingRights() & WhiteKingSide) && sq[5] == Empty && sq[6] == Empty &&
                        !Rules::isSquareAttacked(board, 4, false) &&
                        !Rules::isSquareAttacked(board, 5, false) &&
                        !Rules::isSquareAttacked(board, 6, false)) {
                        moves.push_back(Move{4, 6, 0, MoveFlag::Castling});
                    }
                    if ((board.castlingRights() & WhiteQueenSide) && sq[3] == Empty && sq[2] == Empty && sq[1] == Empty &&
                        !Rules::isSquareAttacked(board, 4, false) &&
                        !Rules::isSquareAttacked(board, 3, false) &&
                        !Rules::isSquareAttacked(board, 2, false)) {
                        moves.push_back(Move{4, 2, 0, MoveFlag::Castling});
                    }
                }
                if (!white && from == 60) {
                    if ((board.castlingRights() & BlackKingSide) && sq[61] == Empty && sq[62] == Empty &&
                        !Rules::isSquareAttacked(board, 60, true) &&
                        !Rules::isSquareAttacked(board, 61, true) &&
                        !Rules::isSquareAttacked(board, 62, true)) {
                        moves.push_back(Move{60, 62, 0, MoveFlag::Castling});
                    }
                    if ((board.castlingRights() & BlackQueenSide) && sq[59] == Empty && sq[58] == Empty && sq[57] == Empty &&
                        !Rules::isSquareAttacked(board, 60, true) &&
                        !Rules::isSquareAttacked(board, 59, true) &&
                        !Rules::isSquareAttacked(board, 58, true)) {
                        moves.push_back(Move{60, 58, 0, MoveFlag::Castling});
                    }
                }
            }
            continue;
        }

        constexpr std::array<int, 4> bishopDirs = {9, 7, -9, -7};
        constexpr std::array<int, 4> rookDirs = {8, -8, 1, -1};

        auto slide = [&](const int dir) {
            int cur = from;
            while (true) {
                const int to = cur + dir;
                if (to < 0 || to >= 64) break;
                if ((dir == 1 || dir == -1) && rankOf(to) != rankOf(cur)) break;
                if ((dir == 9 || dir == -9 || dir == 7 || dir == -7) && std::abs(fileOf(to) - fileOf(cur)) != 1) break;
                cur = to;

                if (sq[cur] == Empty) {
                    if (!capturesOnly) moves.push_back(Move{from, cur, 0, MoveFlag::Quiet});
                    continue;
                }
                if ((white && sq[cur] < 0) || (!white && sq[cur] > 0)) {
                    moves.push_back(Move{from, cur, 0, MoveFlag::Capture});
                }
                break;
            }
        };

        if (absP == WhiteBishop || absP == WhiteQueen) {
            for (const int dir : bishopDirs) {
                slide(dir);
            }
        }
        if (absP == WhiteRook || absP == WhiteQueen) {
            for (const int dir : rookDirs) {
                slide(dir);
            }
        }
    }

    return moves;
}

std::vector<Move> MoveGen::generateLegalMoves(Board& board, const bool capturesOnly) {
    const auto pseudo = generatePseudoLegalMoves(board, capturesOnly);
    std::vector<Move> legal;
    legal.reserve(pseudo.size());

    for (const Move& move : pseudo) {
        if (board.makeMove(move)) {
            legal.push_back(move);
            board.unmakeMove();
        }
    }

    return legal;
}

} // namespace chess::engine
