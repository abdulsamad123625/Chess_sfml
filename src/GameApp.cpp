#include "GameApp.h"

#include "engine/MoveGen.h"
#include "engine/Rules.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace chess {
namespace {
// Balanced defaults for responsive casual play on typical desktop hardware.
constexpr int kDefaultAiDepth = 5;
constexpr int kDefaultAiTimeMs = 750;
}

GameApp::GameApp()
    : m_window(sf::VideoMode({1280u, 720u}), "Chess SFML", sf::Style::Default),
      m_virtualView(sf::FloatRect({0.f, 0.f}, {1280.f, 720.f})) {
    m_window.setFramerateLimit(120);
    m_window.setView(m_virtualView);

    m_assetsRoot = resolveAssetsRoot();
    m_renderer.initialize(m_assetsRoot);
    m_audio.initialize(m_assetsRoot);
    m_renderer.updateViewport(m_window, m_virtualView);

    resetGame();
}

int GameApp::run() {
    while (m_window.isOpen()) {
        while (const auto event = m_window.pollEvent()) {
            handleEvent(*event);
        }

        update();
        render();
    }

    return 0;
}

void GameApp::resetGame() {
    m_board.setStartPosition();
    m_lastMove.reset();
    m_moveLog.clear();
    m_gameOver = false;
    m_statusText = "In Progress";

    m_dragging = false;
    m_dragFrom = -1;
    m_dragPiece = engine::Empty;
    m_dragMoves.clear();
    m_promotion = {};
}

std::filesystem::path GameApp::resolveAssetsRoot() const {
    const std::array<std::filesystem::path, 5> candidates = {
        std::filesystem::current_path() / "assets",
        std::filesystem::current_path() / ".." / "assets",
        std::filesystem::current_path() / ".." / ".." / "assets",
        std::filesystem::path("assets"),
        std::filesystem::path("../assets")
    };
    for (const auto& c : candidates) {
        if (std::filesystem::exists(c)) {
            return std::filesystem::canonical(c);
        }
    }
    return std::filesystem::current_path() / "assets";
}

int GameApp::squareFromVirtual(const sf::Vector2f& pos) const {
    const auto& boardRect = m_renderer.layout().boardRect;
    if (!boardRect.contains(pos)) {
        return -1;
    }
    constexpr float square = 80.f;
    const int file = static_cast<int>((pos.x - boardRect.position.x) / square);
    const int rankFromTop = static_cast<int>((pos.y - boardRect.position.y) / square);
    if (file < 0 || file > 7 || rankFromTop < 0 || rankFromTop > 7) {
        return -1;
    }
    return (7 - rankFromTop) * 8 + file;
}

std::vector<engine::Move> GameApp::legalMovesFrom(const int from) {
    auto moves = engine::MoveGen::generateLegalMoves(m_board);
    moves.erase(std::remove_if(moves.begin(), moves.end(), [from](const engine::Move& m) { return m.from != from; }), moves.end());
    return moves;
}

std::optional<engine::Move> GameApp::findMoveTo(const int from, const int to, const std::vector<engine::Move>& list) const {
    for (const auto& m : list) {
        if (m.from == from && m.to == to) {
            return m;
        }
    }
    return std::nullopt;
}

bool GameApp::tryApplyMove(const engine::Move& move) {
    if (!m_board.makeMove(move)) {
        return false;
    }

    m_lastMove = move;
    m_moveLog.push_back(move.toUci());

    if (move.isCapture()) {
        m_audio.playCapture();
    } else {
        m_audio.playMove();
    }

    if (engine::Rules::isInCheck(m_board, m_board.whiteToMove())) {
        m_audio.playCheck();
    }

    finalizeGameState();
    return true;
}

void GameApp::finalizeGameState() {
    m_gameOver = false;
    m_statusText = "In Progress";

    if (engine::Rules::isCheckmate(m_board)) {
        m_gameOver = true;
        m_statusText = m_board.whiteToMove() ? "Checkmate - Black wins" : "Checkmate - White wins";
        m_audio.playGameEnd();
    } else if (engine::Rules::isStalemate(m_board)) {
        m_gameOver = true;
        m_statusText = "Draw - Stalemate";
        m_audio.playGameEnd();
    } else if (engine::Rules::isInsufficientMaterial(m_board)) {
        m_gameOver = true;
        m_statusText = "Draw - Insufficient material";
        m_audio.playGameEnd();
    } else if (engine::Rules::isDrawByFiftyMove(m_board)) {
        m_gameOver = true;
        m_statusText = "Draw - 50 move rule";
        m_audio.playGameEnd();
    } else if (engine::Rules::isDrawByThreefold(m_board)) {
        m_gameOver = true;
        m_statusText = "Draw - Threefold repetition";
        m_audio.playGameEnd();
    }
}

void GameApp::onResize() {
    m_renderer.updateViewport(m_window, m_virtualView);
}

void GameApp::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        m_window.close();
        return;
    }

    if (event.is<sf::Event::Resized>()) {
        onResize();
        return;
    }

    const sf::Vector2f mouseVirtual = m_input.mapPixelToVirtual(m_window, m_virtualView, sf::Mouse::getPosition(m_window));

    if (m_promotion.active) {
        if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (mouseReleased->button == sf::Mouse::Button::Left) {
                for (std::size_t i = 0; i < m_renderer.layout().promotionButtons.size(); ++i) {
                    if (!m_input.contains(m_renderer.layout().promotionButtons[i], mouseVirtual)) {
                        continue;
                    }

                    static constexpr std::array<int, 4> promotionChoice = {engine::WhiteQueen, engine::WhiteRook, engine::WhiteBishop, engine::WhiteKnight};
                    const int wantedAbs = promotionChoice[i];
                    for (const auto& move : m_promotion.options) {
                        if (std::abs(move.promotionPiece) == wantedAbs) {
                            tryApplyMove(move);
                            break;
                        }
                    }
                    m_promotion = {};
                    break;
                }
            }
        }
        return;
    }

    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePressed->button == sf::Mouse::Button::Left) {
            if (m_input.contains(m_renderer.layout().newGameButton, mouseVirtual)) {
                resetGame();
                return;
            }
            if (m_input.contains(m_renderer.layout().aiToggleButton, mouseVirtual)) {
                m_playVsAI = !m_playVsAI;
                return;
            }

            if (m_gameOver) {
                return;
            }

            const bool userTurn = !m_playVsAI || (m_board.whiteToMove() != m_aiIsWhite);
            if (!userTurn) {
                return;
            }

            const int sq = squareFromVirtual(mouseVirtual);
            if (sq < 0) {
                return;
            }

            const int piece = m_board.pieceAt(sq);
            if (piece == engine::Empty) {
                return;
            }
            if ((m_board.whiteToMove() && piece < 0) || (!m_board.whiteToMove() && piece > 0)) {
                return;
            }

            m_dragMoves = legalMovesFrom(sq);
            if (m_dragMoves.empty()) {
                return;
            }

            m_dragging = true;
            m_dragFrom = sq;
            m_dragPiece = piece;
            m_dragPos = mouseVirtual;
        }
    }

    if (const auto* mouseMoved = event.getIf<sf::Event::MouseMoved>()) {
        if (m_dragging) {
            m_dragPos = mouseVirtual;
            m_hoverSquare = squareFromVirtual(mouseVirtual);
        }
    }

    if (const auto* mouseReleased = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (mouseReleased->button == sf::Mouse::Button::Left && m_dragging) {
            const int target = squareFromVirtual(mouseVirtual);
            auto selectedMove = findMoveTo(m_dragFrom, target, m_dragMoves);

            if (selectedMove.has_value()) {
                if (selectedMove->isPromotion()) {
                    m_promotion.active = true;
                    m_promotion.options.clear();
                    for (const auto& m : m_dragMoves) {
                        if (m.from == m_dragFrom && m.to == target && m.isPromotion()) {
                            m_promotion.options.push_back(m);
                        }
                    }
                } else {
                    tryApplyMove(*selectedMove);
                }
            }

            m_dragging = false;
            m_dragFrom = -1;
            m_dragPiece = engine::Empty;
            m_hoverSquare = -1;
            m_dragMoves.clear();
        }
    }
}

void GameApp::update() {
    if (m_gameOver || m_promotion.active) {
        return;
    }

    const bool aiTurn = m_playVsAI && (m_board.whiteToMove() == m_aiIsWhite);
    if (!aiTurn) {
        return;
    }

    const auto result = m_search.findBestMove(m_board, kDefaultAiDepth, kDefaultAiTimeMs);
    if (result.bestMove.isValid()) {
        tryApplyMove(result.bestMove);
    }
}

void GameApp::render() {
    m_window.clear(sf::Color(30, 30, 30));
    m_window.setView(m_virtualView);

    RenderState state;
    state.dragging = m_dragging;
    state.dragFrom = m_dragFrom;
    state.dragPiece = m_dragPiece;
    state.dragPosition = m_dragPos;
    state.hoverSquare = m_hoverSquare;
    state.promotionModal = m_promotion.active;
    state.whiteToMove = m_board.whiteToMove();
    state.playVsAI = m_playVsAI;
    state.lastMove = m_lastMove;
    state.gameOver = m_gameOver;
    state.statusText = m_statusText;
    state.moveLog = m_moveLog;
    state.whiteInCheck = engine::Rules::isInCheck(m_board, true);
    state.blackInCheck = engine::Rules::isInCheck(m_board, false);

    state.legalTargets.clear();
    state.legalTargets.reserve(m_dragMoves.size());
    for (const auto& move : m_dragMoves) {
        state.legalTargets.push_back(move.to);
    }

    m_renderer.draw(m_window, m_board, state);

    m_window.display();
}

} // namespace chess
