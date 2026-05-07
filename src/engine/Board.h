#pragma once

#include "Move.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace chess::engine {

class MoveGen;

enum Piece : int {
    Empty = 0,
    WhitePawn = 1,
    WhiteKnight = 2,
    WhiteBishop = 3,
    WhiteRook = 4,
    WhiteQueen = 5,
    WhiteKing = 6,
    BlackPawn = -1,
    BlackKnight = -2,
    BlackBishop = -3,
    BlackRook = -4,
    BlackQueen = -5,
    BlackKing = -6,
};

enum CastlingRight : int {
    WhiteKingSide = 1 << 0,
    WhiteQueenSide = 1 << 1,
    BlackKingSide = 1 << 2,
    BlackQueenSide = 1 << 3
};

struct UndoState {
    Move move;
    int capturedPiece = Empty;
    int castlingRights = 0;
    int enPassantSquare = -1;
    int halfmoveClock = 0;
    uint64_t zobristKey = 0;
};

class Board {
public:
    Board();

    void setStartPosition();
    bool setFromFEN(const std::string& fen);
    [[nodiscard]] std::string toFEN() const;

    [[nodiscard]] const std::array<int, 64>& squares() const { return m_squares; }
    [[nodiscard]] int pieceAt(int sq) const { return m_squares[sq]; }
    [[nodiscard]] bool whiteToMove() const { return m_whiteToMove; }
    [[nodiscard]] int castlingRights() const { return m_castlingRights; }
    [[nodiscard]] int enPassantSquare() const { return m_enPassantSquare; }
    [[nodiscard]] int halfmoveClock() const { return m_halfmoveClock; }
    [[nodiscard]] int fullmoveNumber() const { return m_fullmoveNumber; }
    [[nodiscard]] uint64_t zobristKey() const { return m_zobristKey; }

    [[nodiscard]] int kingSquare(bool whiteKing) const;

    bool makeMove(const Move& move);
    void unmakeMove();

    [[nodiscard]] bool isSquareOnBoard(int sq) const { return sq >= 0 && sq < 64; }
    [[nodiscard]] bool isWhitePiece(int p) const { return p > 0; }
    [[nodiscard]] bool isBlackPiece(int p) const { return p < 0; }

    [[nodiscard]] const std::vector<UndoState>& history() const { return m_history; }
    [[nodiscard]] const std::vector<uint64_t>& repetitionKeys() const { return m_repetitionKeys; }

    [[nodiscard]] bool isThreefoldRepetition() const;

private:
    void reset();
    void updateZobristFromScratch();
    void updateCastlingRightsForMove(int from, int to, int movedPiece, int capturedPiece);

    std::array<int, 64> m_squares{};
    bool m_whiteToMove = true;
    int m_castlingRights = WhiteKingSide | WhiteQueenSide | BlackKingSide | BlackQueenSide;
    int m_enPassantSquare = -1;
    int m_halfmoveClock = 0;
    int m_fullmoveNumber = 1;
    uint64_t m_zobristKey = 0;

    std::vector<UndoState> m_history;
    std::vector<uint64_t> m_repetitionKeys;
};

char pieceToFenChar(int piece);
int fenCharToPiece(char c);

} // namespace chess::engine
