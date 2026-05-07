#include "Board.h"

#include "Rules.h"
#include "Zobrist.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace chess::engine {

char pieceToFenChar(const int piece) {
    switch (piece) {
        case WhitePawn:
            return 'P';
        case WhiteKnight:
            return 'N';
        case WhiteBishop:
            return 'B';
        case WhiteRook:
            return 'R';
        case WhiteQueen:
            return 'Q';
        case WhiteKing:
            return 'K';
        case BlackPawn:
            return 'p';
        case BlackKnight:
            return 'n';
        case BlackBishop:
            return 'b';
        case BlackRook:
            return 'r';
        case BlackQueen:
            return 'q';
        case BlackKing:
            return 'k';
        default:
            return '1';
    }
}

int fenCharToPiece(const char c) {
    switch (c) {
        case 'P':
            return WhitePawn;
        case 'N':
            return WhiteKnight;
        case 'B':
            return WhiteBishop;
        case 'R':
            return WhiteRook;
        case 'Q':
            return WhiteQueen;
        case 'K':
            return WhiteKing;
        case 'p':
            return BlackPawn;
        case 'n':
            return BlackKnight;
        case 'b':
            return BlackBishop;
        case 'r':
            return BlackRook;
        case 'q':
            return BlackQueen;
        case 'k':
            return BlackKing;
        default:
            return Empty;
    }
}

Board::Board() {
    zobrist::initialize();
    setStartPosition();
}

void Board::reset() {
    m_squares.fill(Empty);
    m_whiteToMove = true;
    m_castlingRights = WhiteKingSide | WhiteQueenSide | BlackKingSide | BlackQueenSide;
    m_enPassantSquare = -1;
    m_halfmoveClock = 0;
    m_fullmoveNumber = 1;
    m_history.clear();
    m_repetitionKeys.clear();
    m_zobristKey = 0;
}

void Board::updateZobristFromScratch() {
    m_zobristKey = 0;
    for (int sq = 0; sq < 64; ++sq) {
        if (m_squares[sq] != Empty) {
            m_zobristKey ^= zobrist::pieceKey(m_squares[sq], sq);
        }
    }
    m_zobristKey ^= zobrist::castlingKey(m_castlingRights);
    if (m_enPassantSquare >= 0) {
        m_zobristKey ^= zobrist::enPassantFileKey(m_enPassantSquare % 8);
    }
    if (!m_whiteToMove) {
        m_zobristKey ^= zobrist::sideKey();
    }
}

void Board::setStartPosition() {
    setFromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

bool Board::setFromFEN(const std::string& fen) {
    reset();

    std::istringstream iss(fen == "startpos" ? "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" : fen);
    std::string boardPart;
    std::string sidePart;
    std::string castlingPart;
    std::string epPart;
    if (!(iss >> boardPart >> sidePart >> castlingPart >> epPart >> m_halfmoveClock >> m_fullmoveNumber)) {
        return false;
    }

    int sq = 56;
    for (const char c : boardPart) {
        if (c == '/') {
            sq -= 16;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            sq += (c - '0');
            continue;
        }
        const int p = fenCharToPiece(c);
        if (p == Empty || sq < 0 || sq >= 64) {
            return false;
        }
        m_squares[sq++] = p;
    }

    m_whiteToMove = (sidePart == "w");

    m_castlingRights = 0;
    if (castlingPart.find('K') != std::string::npos) m_castlingRights |= WhiteKingSide;
    if (castlingPart.find('Q') != std::string::npos) m_castlingRights |= WhiteQueenSide;
    if (castlingPart.find('k') != std::string::npos) m_castlingRights |= BlackKingSide;
    if (castlingPart.find('q') != std::string::npos) m_castlingRights |= BlackQueenSide;

    m_enPassantSquare = (epPart == "-") ? -1 : stringToSquare(epPart);

    updateZobristFromScratch();
    m_repetitionKeys.push_back(m_zobristKey);

    return true;
}

std::string Board::toFEN() const {
    std::ostringstream oss;
    for (int rank = 7; rank >= 0; --rank) {
        int emptyCount = 0;
        for (int file = 0; file < 8; ++file) {
            const int sq = rank * 8 + file;
            const int piece = m_squares[sq];
            if (piece == Empty) {
                ++emptyCount;
            } else {
                if (emptyCount > 0) {
                    oss << emptyCount;
                    emptyCount = 0;
                }
                oss << pieceToFenChar(piece);
            }
        }
        if (emptyCount > 0) {
            oss << emptyCount;
        }
        if (rank > 0) {
            oss << '/';
        }
    }

    oss << ' ' << (m_whiteToMove ? 'w' : 'b') << ' ';

    if (m_castlingRights == 0) {
        oss << '-';
    } else {
        if (m_castlingRights & WhiteKingSide) oss << 'K';
        if (m_castlingRights & WhiteQueenSide) oss << 'Q';
        if (m_castlingRights & BlackKingSide) oss << 'k';
        if (m_castlingRights & BlackQueenSide) oss << 'q';
    }

    oss << ' ';
    if (m_enPassantSquare >= 0) {
        oss << squareToString(m_enPassantSquare);
    } else {
        oss << '-';
    }

    oss << ' ' << m_halfmoveClock << ' ' << m_fullmoveNumber;
    return oss.str();
}

int Board::kingSquare(const bool whiteKing) const {
    const int kingPiece = whiteKing ? WhiteKing : BlackKing;
    for (int sq = 0; sq < 64; ++sq) {
        if (m_squares[sq] == kingPiece) {
            return sq;
        }
    }
    return -1;
}

void Board::updateCastlingRightsForMove(const int from, const int to, const int movedPiece, const int capturedPiece) {
    switch (movedPiece) {
        case WhiteKing:
            m_castlingRights &= ~(WhiteKingSide | WhiteQueenSide);
            break;
        case BlackKing:
            m_castlingRights &= ~(BlackKingSide | BlackQueenSide);
            break;
        case WhiteRook:
            if (from == 0) m_castlingRights &= ~WhiteQueenSide;
            if (from == 7) m_castlingRights &= ~WhiteKingSide;
            break;
        case BlackRook:
            if (from == 56) m_castlingRights &= ~BlackQueenSide;
            if (from == 63) m_castlingRights &= ~BlackKingSide;
            break;
        default:
            break;
    }

    switch (capturedPiece) {
        case WhiteRook:
            if (to == 0) m_castlingRights &= ~WhiteQueenSide;
            if (to == 7) m_castlingRights &= ~WhiteKingSide;
            break;
        case BlackRook:
            if (to == 56) m_castlingRights &= ~BlackQueenSide;
            if (to == 63) m_castlingRights &= ~BlackKingSide;
            break;
        default:
            break;
    }
}

bool Board::makeMove(const Move& move) {
    if (!move.isValid()) {
        return false;
    }

    UndoState undo;
    undo.move = move;
    undo.castlingRights = m_castlingRights;
    undo.enPassantSquare = m_enPassantSquare;
    undo.halfmoveClock = m_halfmoveClock;
    undo.zobristKey = m_zobristKey;

    const int movedPiece = m_squares[move.from];
    if (movedPiece == Empty) {
        return false;
    }

    undo.capturedPiece = m_squares[move.to];

    if (m_enPassantSquare >= 0) {
        m_zobristKey ^= zobrist::enPassantFileKey(m_enPassantSquare % 8);
    }
    m_enPassantSquare = -1;

    m_zobristKey ^= zobrist::pieceKey(movedPiece, move.from);
    if (undo.capturedPiece != Empty) {
        m_zobristKey ^= zobrist::pieceKey(undo.capturedPiece, move.to);
    }

    int capturedSquare = move.to;
    if (hasFlag(move.flags, MoveFlag::EnPassant)) {
        capturedSquare = move.to + (movedPiece > 0 ? -8 : 8);
        undo.capturedPiece = m_squares[capturedSquare];
        if (undo.capturedPiece == Empty) {
            return false;
        }
        m_zobristKey ^= zobrist::pieceKey(undo.capturedPiece, capturedSquare);
        m_squares[capturedSquare] = Empty;
    }

    m_squares[move.from] = Empty;
    int placedPiece = movedPiece;
    if (hasFlag(move.flags, MoveFlag::Promotion)) {
        placedPiece = move.promotionPiece;
    }
    m_squares[move.to] = placedPiece;

    if (hasFlag(move.flags, MoveFlag::Castling)) {
        if (move.to == 6) {
            m_squares[5] = WhiteRook;
            m_squares[7] = Empty;
            m_zobristKey ^= zobrist::pieceKey(WhiteRook, 7);
            m_zobristKey ^= zobrist::pieceKey(WhiteRook, 5);
        } else if (move.to == 2) {
            m_squares[3] = WhiteRook;
            m_squares[0] = Empty;
            m_zobristKey ^= zobrist::pieceKey(WhiteRook, 0);
            m_zobristKey ^= zobrist::pieceKey(WhiteRook, 3);
        } else if (move.to == 62) {
            m_squares[61] = BlackRook;
            m_squares[63] = Empty;
            m_zobristKey ^= zobrist::pieceKey(BlackRook, 63);
            m_zobristKey ^= zobrist::pieceKey(BlackRook, 61);
        } else if (move.to == 58) {
            m_squares[59] = BlackRook;
            m_squares[56] = Empty;
            m_zobristKey ^= zobrist::pieceKey(BlackRook, 56);
            m_zobristKey ^= zobrist::pieceKey(BlackRook, 59);
        }
    }

    m_zobristKey ^= zobrist::pieceKey(placedPiece, move.to);

    m_zobristKey ^= zobrist::castlingKey(m_castlingRights);
    updateCastlingRightsForMove(move.from, move.to, movedPiece, undo.capturedPiece);
    m_zobristKey ^= zobrist::castlingKey(m_castlingRights);

    if (hasFlag(move.flags, MoveFlag::DoublePawnPush)) {
        m_enPassantSquare = move.to + (movedPiece > 0 ? -8 : 8);
        m_zobristKey ^= zobrist::enPassantFileKey(m_enPassantSquare % 8);
    }

    const bool resetHalfMove = (std::abs(movedPiece) == WhitePawn) || (undo.capturedPiece != Empty);
    m_halfmoveClock = resetHalfMove ? 0 : (m_halfmoveClock + 1);

    if (!m_whiteToMove) {
        ++m_fullmoveNumber;
    }
    m_whiteToMove = !m_whiteToMove;
    m_zobristKey ^= zobrist::sideKey();

    m_history.push_back(undo);
    m_repetitionKeys.push_back(m_zobristKey);

    const bool kingInCheck = Rules::isInCheck(*this, !m_whiteToMove);
    if (kingInCheck) {
        unmakeMove();
        return false;
    }

    return true;
}

void Board::unmakeMove() {
    if (m_history.empty()) {
        return;
    }

    const UndoState undo = m_history.back();
    m_history.pop_back();
    if (!m_repetitionKeys.empty()) {
        m_repetitionKeys.pop_back();
    }

    m_whiteToMove = !m_whiteToMove;
    if (!m_whiteToMove) {
        --m_fullmoveNumber;
    }

    m_castlingRights = undo.castlingRights;
    m_enPassantSquare = undo.enPassantSquare;
    m_halfmoveClock = undo.halfmoveClock;

    const Move& move = undo.move;
    int movedPiece = m_squares[move.to];

    if (hasFlag(move.flags, MoveFlag::Promotion)) {
        movedPiece = m_whiteToMove ? WhitePawn : BlackPawn;
    }

    m_squares[move.from] = movedPiece;
    m_squares[move.to] = undo.capturedPiece;

    if (hasFlag(move.flags, MoveFlag::EnPassant)) {
        m_squares[move.to] = Empty;
        const int capturedSquare = move.to + (m_whiteToMove ? -8 : 8);
        m_squares[capturedSquare] = undo.capturedPiece;
    }

    if (hasFlag(move.flags, MoveFlag::Castling)) {
        if (move.to == 6) {
            m_squares[7] = WhiteRook;
            m_squares[5] = Empty;
        } else if (move.to == 2) {
            m_squares[0] = WhiteRook;
            m_squares[3] = Empty;
        } else if (move.to == 62) {
            m_squares[63] = BlackRook;
            m_squares[61] = Empty;
        } else if (move.to == 58) {
            m_squares[56] = BlackRook;
            m_squares[59] = Empty;
        }
    }

    m_zobristKey = undo.zobristKey;
}

bool Board::isThreefoldRepetition() const {
    int count = 0;
    for (const auto key : m_repetitionKeys) {
        if (key == m_zobristKey) {
            ++count;
        }
    }
    return count >= 3;
}

} // namespace chess::engine
