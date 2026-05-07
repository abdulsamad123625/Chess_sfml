#pragma once

#include <cstdint>
#include <string>

namespace chess::engine {

enum class MoveFlag : uint16_t {
    Quiet = 0,
    Capture = 1 << 0,
    DoublePawnPush = 1 << 1,
    EnPassant = 1 << 2,
    Castling = 1 << 3,
    Promotion = 1 << 4
};

inline MoveFlag operator|(MoveFlag a, MoveFlag b) {
    return static_cast<MoveFlag>(static_cast<uint16_t>(a) | static_cast<uint16_t>(b));
}

inline bool hasFlag(MoveFlag flags, MoveFlag flag) {
    return (static_cast<uint16_t>(flags) & static_cast<uint16_t>(flag)) != 0;
}

struct Move {
    int from = -1;
    int to = -1;
    int promotionPiece = 0;
    MoveFlag flags = MoveFlag::Quiet;

    [[nodiscard]] bool isValid() const { return from >= 0 && to >= 0; }
    [[nodiscard]] bool isCapture() const { return hasFlag(flags, MoveFlag::Capture) || hasFlag(flags, MoveFlag::EnPassant); }
    [[nodiscard]] bool isPromotion() const { return hasFlag(flags, MoveFlag::Promotion); }
    [[nodiscard]] std::string toUci() const;

    bool operator==(const Move& other) const {
        return from == other.from && to == other.to && promotionPiece == other.promotionPiece && flags == other.flags;
    }
};

std::string squareToString(int sq);
int stringToSquare(const std::string& square);

} // namespace chess::engine
