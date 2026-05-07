#include "engine/Board.h"
#include "engine/Perft.h"

#include <iostream>
#include <string>

#ifdef CHESS_WITH_GUI
#include "GameApp.h"
#endif

int main(int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "--divide") {
        chess::engine::Board board;
        const std::string fen = argv[2];
        int depth = 1;
        if (argc >= 4) {
            depth = std::stoi(argv[3]);
        }

        if (!board.setFromFEN(fen == "startpos" ? "startpos" : fen)) {
            std::cerr << "Invalid FEN input\n";
            return 1;
        }

        chess::engine::Perft::divide(board, depth);
        return 0;
    }

    if (argc >= 3 && std::string(argv[1]) == "--perft") {
        chess::engine::Board board;
        const std::string fen = argv[2];
        int depth = 1;
        if (argc >= 4) {
            depth = std::stoi(argv[3]);
        }

        if (!board.setFromFEN(fen == "startpos" ? "startpos" : fen)) {
            std::cerr << "Invalid FEN input\n";
            return 1;
        }

        const auto nodes = chess::engine::Perft::run(board, depth);
        std::cout << "perft(" << depth << ") = " << nodes << '\n';
        return 0;
    }

#ifdef CHESS_WITH_GUI
    chess::GameApp app;
    return app.run();
#else
    std::cout << "GUI disabled in this build. Use --perft.\n";
    return 0;
#endif
}
