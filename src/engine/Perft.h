#pragma once

#include <cstdint>

namespace chess::engine {

class Board;

class Perft {
public:
    static uint64_t run(Board& board, int depth);
    static uint64_t divide(Board& board, int depth);
};

} // namespace chess::engine
