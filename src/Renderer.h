#pragma once

#include "engine/Board.h"
#include "engine/Move.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace chess {

struct RenderState {
    bool dragging = false;
    int dragFrom = -1;
    int dragPiece = 0;
    sf::Vector2f dragPosition{};
    std::vector<int> legalTargets;
    int hoverSquare = -1;
    std::optional<engine::Move> lastMove;
    bool whiteInCheck = false;
    bool blackInCheck = false;
    bool promotionModal = false;
    bool whiteToMove = true;
    bool playVsAI = true;
    bool gameOver = false;
    std::string statusText;
    std::vector<std::string> moveLog;
};

struct UiLayout {
    sf::FloatRect boardRect{{40.f, 40.f}, {640.f, 640.f}};
    sf::FloatRect panelRect{{720.f, 20.f}, {540.f, 680.f}};
    sf::FloatRect newGameButton{{760.f, 80.f}, {460.f, 52.f}};
    sf::FloatRect aiToggleButton{{760.f, 150.f}, {460.f, 52.f}};
    std::array<sf::FloatRect, 4> promotionButtons{
        sf::FloatRect{{430.f, 250.f}, {100.f, 100.f}},
        sf::FloatRect{{540.f, 250.f}, {100.f, 100.f}},
        sf::FloatRect{{650.f, 250.f}, {100.f, 100.f}},
        sf::FloatRect{{760.f, 250.f}, {100.f, 100.f}},
    };
};

class Renderer {
public:
    Renderer();

    bool initialize(const std::filesystem::path& assetsRoot);
    void draw(sf::RenderWindow& window, const engine::Board& board, const RenderState& state);

    void updateViewport(sf::RenderWindow& window, sf::View& view) const;

    [[nodiscard]] const UiLayout& layout() const { return m_layout; }

private:
    [[nodiscard]] sf::Color colorFromHex(unsigned int rgb, uint8_t alpha = 255) const;
    [[nodiscard]] int squareAtPosition(sf::Vector2f pos) const;
    [[nodiscard]] sf::FloatRect squareRect(int sq) const;
    void drawBoardSquares(sf::RenderTarget& target, const engine::Board& board, const RenderState& state) const;
    void drawCoordinates(sf::RenderTarget& target) const;
    void drawPieces(sf::RenderTarget& target, const engine::Board& board, const RenderState& state);
    void drawPanel(sf::RenderTarget& target, const RenderState& state) const;
    void drawPromotionOverlay(sf::RenderTarget& target, const RenderState& state);
    void drawPieceGlyph(sf::RenderTarget& target, int piece, sf::FloatRect bounds, sf::Color color) const;

    UiLayout m_layout;
    float m_squareSize = 80.f;

    sf::Font m_font;
    bool m_fontLoaded = false;

    sf::Texture m_boardTexture;
    bool m_boardTextureLoaded = false;

    std::unordered_map<int, sf::Texture> m_pieceTextures;

    sf::Color m_light;
    sf::Color m_dark;
    sf::Color m_bg;
    sf::Color m_panel;
    sf::Color m_lastMove;
    sf::Color m_legal;
    sf::Color m_selected;
    sf::Color m_check;
};

} // namespace chess
