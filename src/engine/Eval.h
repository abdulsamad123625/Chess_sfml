#pragma once

namespace chess::engine {

class Board;

class Eval {
public:
    static int evaluate(Board& board);
};

} // namespace chess::engine
