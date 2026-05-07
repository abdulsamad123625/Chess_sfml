#include "Search.h"

#include "Board.h"
#include "Eval.h"
#include "MoveGen.h"
#include "Rules.h"

#include <algorithm>
#include <array>
#include <limits>

namespace chess::engine {
namespace {

constexpr int kMateScore = 200000;
constexpr int kInfinity = 1000000;

int pieceValue(const int pieceAbs) {
    constexpr std::array<int, 7> values = {0, 100, 320, 330, 500, 900, 20000};
    return values[pieceAbs];
}

} // namespace

SearchResult Search::findBestMove(Board& board, const int maxDepth, const int timeMs) {
    SearchResult result;
    result.bestMove = Move{};
    result.score = -kInfinity;

    m_nodes = 0;
    m_stop = false;
    m_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(std::max(1, timeMs));

    Move bestOverall;
    int bestScore = -kInfinity;

    for (int depth = 1; depth <= maxDepth; ++depth) {
        if (outOfTime()) {
            break;
        }

        auto moves = MoveGen::generateLegalMoves(board);
        if (moves.empty()) {
            result.completed = true;
            result.depthReached = depth - 1;
            result.nodes = m_nodes;
            result.score = Rules::isInCheck(board, board.whiteToMove()) ? -kMateScore : 0;
            return result;
        }

        std::ranges::sort(moves, [&](const Move& a, const Move& b) {
            return scoreMove(board, a) > scoreMove(board, b);
        });

        int alpha = -kInfinity;
        int beta = kInfinity;
        Move bestAtDepth = moves.front();
        int bestAtDepthScore = -kInfinity;

        for (const Move& move : moves) {
            if (outOfTime()) {
                break;
            }
            if (!board.makeMove(move)) {
                continue;
            }
            const int score = -alphaBeta(board, depth - 1, -beta, -alpha, 1);
            board.unmakeMove();

            if (m_stop) {
                break;
            }
            if (score > bestAtDepthScore) {
                bestAtDepthScore = score;
                bestAtDepth = move;
            }
            if (score > alpha) {
                alpha = score;
            }
        }

        if (!m_stop) {
            bestOverall = bestAtDepth;
            bestScore = bestAtDepthScore;
            result.depthReached = depth;
            result.completed = true;
        }
    }

    result.bestMove = bestOverall;
    result.score = bestScore;
    result.nodes = m_nodes;
    return result;
}

int Search::alphaBeta(Board& board, const int depth, int alpha, const int beta, const int ply) {
    if (outOfTime()) {
        m_stop = true;
        return 0;
    }

    ++m_nodes;

    if (Rules::isDrawByFiftyMove(board) || Rules::isDrawByThreefold(board) || Rules::isInsufficientMaterial(board)) {
        return 0;
    }

    if (depth == 0) {
        return quiescence(board, alpha, beta);
    }

    auto moves = MoveGen::generateLegalMoves(board);
    if (moves.empty()) {
        if (Rules::isInCheck(board, board.whiteToMove())) {
            return -kMateScore + ply;
        }
        return 0;
    }

    std::ranges::sort(moves, [&](const Move& a, const Move& b) {
        return scoreMove(board, a) > scoreMove(board, b);
    });

    int best = -kInfinity;
    for (const Move& move : moves) {
        if (!board.makeMove(move)) {
            continue;
        }
        const int score = -alphaBeta(board, depth - 1, -beta, -alpha, ply + 1);
        board.unmakeMove();

        if (m_stop) {
            return 0;
        }

        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) {
            break;
        }
    }

    return best;
}

int Search::quiescence(Board& board, int alpha, const int beta) {
    if (outOfTime()) {
        m_stop = true;
        return 0;
    }

    ++m_nodes;

    int standPat = Eval::evaluate(board);
    if (standPat >= beta) {
        return beta;
    }
    alpha = std::max(alpha, standPat);

    auto captures = MoveGen::generateLegalMoves(board, true);
    std::ranges::sort(captures, [&](const Move& a, const Move& b) {
        return scoreMove(board, a) > scoreMove(board, b);
    });

    for (const Move& move : captures) {
        if (!board.makeMove(move)) {
            continue;
        }
        const int score = -quiescence(board, -beta, -alpha);
        board.unmakeMove();

        if (m_stop) {
            return alpha;
        }

        if (score >= beta) {
            return beta;
        }
        alpha = std::max(alpha, score);
    }

    return alpha;
}

int Search::scoreMove(const Board& board, const Move& move) const {
    int score = 0;

    if (move.isCapture()) {
        int captured = board.pieceAt(move.to);
        if (hasFlag(move.flags, MoveFlag::EnPassant)) {
            captured = board.whiteToMove() ? BlackPawn : WhitePawn;
        }
        const int mover = board.pieceAt(move.from);
        score += 10 * pieceValue(std::abs(captured)) - pieceValue(std::abs(mover));
    }

    if (move.isPromotion()) {
        score += pieceValue(std::abs(move.promotionPiece));
    }

    if (hasFlag(move.flags, MoveFlag::Castling)) {
        score += 50;
    }

    return score;
}

bool Search::outOfTime() const {
    return std::chrono::steady_clock::now() >= m_deadline;
}

} // namespace chess::engine
