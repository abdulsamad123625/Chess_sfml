#pragma once

#include <array>
#include <cstdint>

namespace chess::engine::zobrist {

void initialize();

uint64_t pieceKey(int piece, int square);
uint64_t castlingKey(int castlingRights);
uint64_t enPassantFileKey(int file);
uint64_t sideKey();

} // namespace chess::engine::zobrist
