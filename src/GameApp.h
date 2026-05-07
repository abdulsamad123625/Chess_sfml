#pragma once

#include "Audio.h"
#include "Input.h"
#include "Renderer.h"
#include "engine/Board.h"
#include "engine/Search.h"

#include <SFML/Graphics.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace chess {

class GameApp {
public:
    GameApp();
    int run();

private:
    struct PromotionState {
        bool active = false;
        std::vector<engine::Move> options;
    };

    void handleEvent(const sf::Event& event);
    void update();
    void render();

    void resetGame();
    void onResize();
    [[nodiscard]] std::filesystem::path resolveAssetsRoot() const;

    [[nodiscard]] int squareFromVirtual(const sf::Vector2f& pos) const;
    [[nodiscard]] std::vector<engine::Move> legalMovesFrom(int from);
    [[nodiscard]] std::optional<engine::Move> findMoveTo(int from, int to, const std::vector<engine::Move>& list) const;

    bool tryApplyMove(const engine::Move& move);
    void finalizeGameState();

    sf::RenderWindow m_window;
    sf::View m_virtualView;

    Renderer m_renderer;
    Input m_input;
    Audio m_audio;

    engine::Board m_board;
    engine::Search m_search;

    std::filesystem::path m_assetsRoot;

    bool m_playVsAI = true;
    bool m_aiIsWhite = false;

    bool m_dragging = false;
    int m_dragFrom = -1;
    int m_dragPiece = engine::Empty;
    int m_hoverSquare = -1;
    sf::Vector2f m_dragPos{};
    std::vector<engine::Move> m_dragMoves;

    PromotionState m_promotion;

    std::optional<engine::Move> m_lastMove;
    std::vector<std::string> m_moveLog;

    bool m_gameOver = false;
    std::string m_statusText;
};

} // namespace chess
