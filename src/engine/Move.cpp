#include "Move.h"
#include "Board.h"

#include <cctype>

namespace chess::engine {

std::string squareToString(const int sq) {
    if (sq < 0 || sq >= 64) {
        return "??";
    }
    const int file = sq % 8;
    const int rank = sq / 8;
    std::string s;
    s.push_back(static_cast<char>('a' + file));
    s.push_back(static_cast<char>('1' + rank));
    return s;
}

int stringToSquare(const std::string& square) {
    if (square.size() != 2) {
        return -1;
    }
    const char file = static_cast<char>(std::tolower(square[0]));
    const char rank = square[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        return -1;
    }
    return (rank - '1') * 8 + (file - 'a');
}

std::string Move::toUci() const {
    if (!isValid()) {
        return "0000";
    }
    std::string uci = squareToString(from) + squareToString(to);
    if (isPromotion()) {
        char suffix = 'q';
        switch (promotionPiece) {
            case WhiteKnight:
            case BlackKnight:
                suffix = 'n';
                break;
            case WhiteBishop:
            case BlackBishop:
                suffix = 'b';
                break;
            case WhiteRook:
            case BlackRook:
                suffix = 'r';
                break;
            case WhiteQueen:
            case BlackQueen:
            default:
                suffix = 'q';
                break;
        }
        uci.push_back(suffix);
    }
    return uci;
}

} // namespace chess::engine
