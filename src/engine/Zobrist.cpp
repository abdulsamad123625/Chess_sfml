#include "Zobrist.h"

#include <array>
#include <random>

namespace chess::engine::zobrist {
namespace {

std::array<std::array<uint64_t, 64>, 12> g_piece{};
std::array<uint64_t, 16> g_castling{};
std::array<uint64_t, 8> g_enPassantFile{};
uint64_t g_side = 0;
bool g_initialized = false;

int pieceToIndex(const int piece) {
    if (piece > 0) {
        return piece - 1;
    }
    return 6 + ((-piece) - 1);
}

} // namespace

void initialize() {
    if (g_initialized) {
        return;
    }

    std::mt19937_64 rng(0xC0FFEE123456789ULL);
    std::uniform_int_distribution<uint64_t> dist;

    for (auto& row : g_piece) {
        for (auto& cell : row) {
            cell = dist(rng);
        }
    }
    for (auto& c : g_castling) {
        c = dist(rng);
    }
    for (auto& ep : g_enPassantFile) {
        ep = dist(rng);
    }
    g_side = dist(rng);

    g_initialized = true;
}

uint64_t pieceKey(const int piece, const int square) {
    return g_piece[pieceToIndex(piece)][square];
}

uint64_t castlingKey(const int castlingRights) {
    return g_castling[castlingRights & 0xF];
}

uint64_t enPassantFileKey(const int file) {
    return g_enPassantFile[file & 7];
}

uint64_t sideKey() {
    return g_side;
}

} // namespace chess::engine::zobrist
