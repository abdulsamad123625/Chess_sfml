#include "Move.h"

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
            case 2:
            case -2:
                suffix = 'n';
                break;
            case 3:
            case -3:
                suffix = 'b';
                break;
            case 4:
            case -4:
                suffix = 'r';
                break;
            case 5:
            case -5:
            default:
                suffix = 'q';
                break;
        }
        uci.push_back(suffix);
    }
    return uci;
}

} // namespace chess::engine
