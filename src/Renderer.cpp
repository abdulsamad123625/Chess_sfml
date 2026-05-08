#include "Renderer.h"

#include <array>

namespace chess {
namespace {
// Compensates for font baseline so fallback glyph appears visually centered in square.
constexpr float kGlyphVerticalCenteringOffset = 8.f;
constexpr float kDragHalfScale = 0.45f;
constexpr float kDragScale = 0.9f;
}

Renderer::Renderer()
    : m_light(colorFromHex(0xF0D9B5)),
      m_dark(colorFromHex(0xB58863)),
      m_bg(colorFromHex(0x262421)),
      m_panel(colorFromHex(0x312E2B)),
      m_lastMove(colorFromHex(0xF7EC74, 125)),
      m_legal(colorFromHex(0x8BC34A, 120)),
      m_selected(colorFromHex(0x64B5F6, 160)),
      m_check(colorFromHex(0xE57373, 170)) {}

sf::Color Renderer::colorFromHex(const unsigned int rgb, const uint8_t alpha) const {
    return sf::Color((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, alpha);
}

bool Renderer::initialize(const std::filesystem::path& assetsRoot) {
    m_boardTextureLoaded = m_boardTexture.loadFromFile((assetsRoot / "boards" / "board.png").string());

    const std::array<std::pair<int, std::string>, 12> names = {
        std::pair{engine::WhitePawn, "white_pawn.png"},
        {engine::WhiteKnight, "white_knight.png"},
        {engine::WhiteBishop, "white_bishop.png"},
        {engine::WhiteRook, "white_rook.png"},
        {engine::WhiteQueen, "white_queen.png"},
        {engine::WhiteKing, "white_king.png"},
        {engine::BlackPawn, "black_pawn.png"},
        {engine::BlackKnight, "black_knight.png"},
        {engine::BlackBishop, "black_bishop.png"},
        {engine::BlackRook, "black_rook.png"},
        {engine::BlackQueen, "black_queen.png"},
        {engine::BlackKing, "black_king.png"},
    };

    for (const auto& [piece, file] : names) {
        sf::Texture tex;
        if (tex.loadFromFile((assetsRoot / "pieces" / file).string())) {
            m_pieceTextures[piece] = std::move(tex);
        }
    }

    const std::array<std::filesystem::path, 5> fontCandidates = {
        assetsRoot / "fonts" / "Inter-Regular.ttf",
        assetsRoot / "fonts" / "NotoSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
    };

    for (const auto& path : fontCandidates) {
        if (m_font.openFromFile(path.string())) {
            m_fontLoaded = true;
            break;
        }
    }

    return m_fontLoaded;
}

void Renderer::updateViewport(sf::RenderWindow& window, sf::View& view) const {
    const sf::Vector2u sz = window.getSize();
    if (sz.y == 0) {
        return;
    }

    const float windowRatio = static_cast<float>(sz.x) / static_cast<float>(sz.y);
    constexpr float targetRatio = 1280.f / 720.f;

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > targetRatio) {
        const float width = targetRatio / windowRatio;
        viewport.position.x = (1.f - width) * 0.5f;
        viewport.size.x = width;
    } else if (windowRatio < targetRatio) {
        const float height = windowRatio / targetRatio;
        viewport.position.y = (1.f - height) * 0.5f;
        viewport.size.y = height;
    }
    view.setViewport(viewport);
    window.setView(view);
}

int Renderer::squareAtPosition(const sf::Vector2f pos) const {
    if (!m_layout.boardRect.contains(pos)) {
        return -1;
    }

    const int file = static_cast<int>((pos.x - m_layout.boardRect.position.x) / m_squareSize);
    const int rankFromTop = static_cast<int>((pos.y - m_layout.boardRect.position.y) / m_squareSize);
    if (file < 0 || file > 7 || rankFromTop < 0 || rankFromTop > 7) {
        return -1;
    }
    const int rank = 7 - rankFromTop;
    return rank * 8 + file;
}

sf::FloatRect Renderer::squareRect(const int sq) const {
    const int file = sq % 8;
    const int rank = sq / 8;
    const int rankFromTop = 7 - rank;
    return sf::FloatRect(
        sf::Vector2f(m_layout.boardRect.position.x + file * m_squareSize, m_layout.boardRect.position.y + rankFromTop * m_squareSize),
        sf::Vector2f(m_squareSize, m_squareSize));
}

void Renderer::drawBoardSquares(sf::RenderTarget& target, const engine::Board& board, const RenderState& state) const {
    sf::RectangleShape bg(sf::Vector2f(1280.f, 720.f));
    bg.setFillColor(m_bg);
    target.draw(bg);

    for (int sq = 0; sq < 64; ++sq) {
        auto rect = squareRect(sq);
        sf::RectangleShape tile(sf::Vector2f(rect.size.x, rect.size.y));
        tile.setPosition(sf::Vector2f(rect.position.x, rect.position.y));

        const int file = sq % 8;
        const int rank = sq / 8;
        const bool light = ((file + rank) % 2 == 0);
        tile.setFillColor(light ? m_light : m_dark);
        target.draw(tile);
    }

    if (state.lastMove.has_value()) {
        for (const int sq : {state.lastMove->from, state.lastMove->to}) {
            auto rect = squareRect(sq);
            sf::RectangleShape h(sf::Vector2f(rect.size.x, rect.size.y));
            h.setPosition(sf::Vector2f(rect.position.x, rect.position.y));
            h.setFillColor(m_lastMove);
            target.draw(h);
        }
    }

    if (state.dragging && state.dragFrom >= 0) {
        auto rect = squareRect(state.dragFrom);
        sf::RectangleShape h(sf::Vector2f(rect.size.x, rect.size.y));
        h.setPosition(sf::Vector2f(rect.position.x, rect.position.y));
        h.setFillColor(m_selected);
        target.draw(h);

        for (const int targetSq : state.legalTargets) {
            auto tRect = squareRect(targetSq);
            sf::CircleShape dot(12.f);
            dot.setPosition(sf::Vector2f(tRect.position.x + tRect.size.x * 0.5f - 12.f, tRect.position.y + tRect.size.y * 0.5f - 12.f));
            dot.setFillColor(m_legal);
            target.draw(dot);
        }

        if (state.hoverSquare >= 0) {
            auto hr = squareRect(state.hoverSquare);
            sf::RectangleShape hover(sf::Vector2f(hr.size.x, hr.size.y));
            hover.setPosition(sf::Vector2f(hr.position.x, hr.position.y));
            hover.setFillColor(colorFromHex(0x90CAF9, 120));
            target.draw(hover);
        }
    }

    if (state.whiteInCheck) {
        const int kingSq = board.kingSquare(true);
        if (kingSq >= 0) {
            auto r = squareRect(kingSq);
            sf::RectangleShape h(sf::Vector2f(r.size.x, r.size.y));
            h.setPosition(sf::Vector2f(r.position.x, r.position.y));
            h.setFillColor(m_check);
            target.draw(h);
        }
    }
    if (state.blackInCheck) {
        const int kingSq = board.kingSquare(false);
        if (kingSq >= 0) {
            auto r = squareRect(kingSq);
            sf::RectangleShape h(sf::Vector2f(r.size.x, r.size.y));
            h.setPosition(sf::Vector2f(r.position.x, r.position.y));
            h.setFillColor(m_check);
            target.draw(h);
        }
    }
}

void Renderer::drawPieceGlyph(sf::RenderTarget& target, const int piece, const sf::FloatRect bounds, const sf::Color color) const {
    if (!m_fontLoaded) {
        sf::CircleShape fallback(bounds.size.x * 0.4f);
        fallback.setFillColor(color);
        fallback.setPosition(sf::Vector2f(bounds.position.x + bounds.size.x * 0.1f, bounds.position.y + bounds.size.y * 0.1f));
        target.draw(fallback);
        return;
    }

    sf::Text t(m_font, "", 44);
    t.setFillColor(color);

    char c = '?';
    switch (std::abs(piece)) {
        case engine::WhitePawn: c = 'P'; break;
        case engine::WhiteKnight: c = 'N'; break;
        case engine::WhiteBishop: c = 'B'; break;
        case engine::WhiteRook: c = 'R'; break;
        case engine::WhiteQueen: c = 'Q'; break;
        case engine::WhiteKing: c = 'K'; break;
        default: break;
    }
    t.setString(std::string(1, c));
    const auto lb = t.getLocalBounds();
    t.setPosition(sf::Vector2f(
        bounds.position.x + (bounds.size.x - lb.size.x) * 0.5f,
        bounds.position.y + (bounds.size.y - lb.size.y) * 0.5f - kGlyphVerticalCenteringOffset));
    target.draw(t);
}

void Renderer::drawPieces(sf::RenderTarget& target, const engine::Board& board, const RenderState& state) {
    for (int sq = 0; sq < 64; ++sq) {
        if (state.dragging && sq == state.dragFrom) {
            continue;
        }
        const int piece = board.pieceAt(sq);
        if (piece == engine::Empty) {
            continue;
        }

        const auto rect = squareRect(sq);

        const auto texIt = m_pieceTextures.find(piece);
        if (texIt != m_pieceTextures.end()) {
            sf::Sprite sprite(texIt->second);
            const auto texSize = texIt->second.getSize();
            sprite.setScale(sf::Vector2f(rect.size.x / texSize.x, rect.size.y / texSize.y));
            sprite.setPosition(sf::Vector2f(rect.position.x, rect.position.y));
            target.draw(sprite);
        } else {
            drawPieceGlyph(target, piece, rect, piece > 0 ? colorFromHex(0xFAFAFA) : colorFromHex(0x111111));
        }
    }

    if (state.dragging && state.dragPiece != engine::Empty) {
        sf::FloatRect dragRect(
            sf::Vector2f(state.dragPosition.x - m_squareSize * kDragHalfScale, state.dragPosition.y - m_squareSize * kDragHalfScale),
            sf::Vector2f(m_squareSize * kDragScale, m_squareSize * kDragScale));
        const auto texIt = m_pieceTextures.find(state.dragPiece);
        if (texIt != m_pieceTextures.end()) {
            sf::Sprite sprite(texIt->second);
            const auto texSize = texIt->second.getSize();
            sprite.setScale(sf::Vector2f(dragRect.size.x / texSize.x, dragRect.size.y / texSize.y));
            sprite.setPosition(sf::Vector2f(dragRect.position.x, dragRect.position.y));
            target.draw(sprite);
        } else {
            drawPieceGlyph(target, state.dragPiece, dragRect, state.dragPiece > 0 ? colorFromHex(0xFAFAFA) : colorFromHex(0x111111));
        }
    }
}

void Renderer::drawCoordinates(sf::RenderTarget& target) const {
    if (!m_fontLoaded) {
        return;
    }

    for (int i = 0; i < 8; ++i) {
        sf::Text file(m_font, std::string(1, static_cast<char>('a' + i)), 14);
        file.setFillColor(colorFromHex(0xDDDDDD));
        file.setPosition(sf::Vector2f(
            m_layout.boardRect.position.x + i * m_squareSize + m_squareSize - 14.f,
            m_layout.boardRect.position.y + m_layout.boardRect.size.y - 18.f));
        target.draw(file);

        sf::Text rank(m_font, std::to_string(8 - i), 14);
        rank.setFillColor(colorFromHex(0xDDDDDD));
        rank.setPosition(sf::Vector2f(
            m_layout.boardRect.position.x + 4.f,
            m_layout.boardRect.position.y + i * m_squareSize + 2.f));
        target.draw(rank);
    }
}

void Renderer::drawPanel(sf::RenderTarget& target, const RenderState& state) const {
    sf::RectangleShape panel(sf::Vector2f(m_layout.panelRect.size.x, m_layout.panelRect.size.y));
    panel.setPosition(sf::Vector2f(m_layout.panelRect.position.x, m_layout.panelRect.position.y));
    panel.setFillColor(m_panel);
    target.draw(panel);

    const auto drawButton = [&](const sf::FloatRect& rect, const sf::Color fill) {
        sf::RectangleShape b(sf::Vector2f(rect.size.x, rect.size.y));
        b.setPosition(sf::Vector2f(rect.position.x, rect.position.y));
        b.setFillColor(fill);
        target.draw(b);
    };

    drawButton(m_layout.newGameButton, colorFromHex(0x4F46E5));
    drawButton(m_layout.aiToggleButton, state.playVsAI ? colorFromHex(0x059669) : colorFromHex(0x6B7280));

    if (!m_fontLoaded) {
        return;
    }

    auto drawText = [&](const std::string& text, const float x, const float y, const int size = 22, const sf::Color color = sf::Color::White) {
        sf::Text t(m_font, text, static_cast<unsigned int>(size));
        t.setFillColor(color);
        t.setPosition(sf::Vector2f(x, y));
        target.draw(t);
    };

    drawText("Chess SFML", 760.f, 30.f, 28);
    drawText("New Game", 780.f, 91.f, 24);
    drawText(state.playVsAI ? "Play vs AI: ON" : "Play vs AI: OFF", 780.f, 161.f, 24);
    drawText(state.whiteToMove ? "Side: White" : "Side: Black", 760.f, 240.f, 24);
    drawText(state.statusText.empty() ? "In Progress" : state.statusText, 760.f, 280.f, 22, colorFromHex(0xFCD34D));

    drawText("Moves", 760.f, 330.f, 20);
    float y = 360.f;
    const std::size_t maxRows = 12;
    const std::size_t begin = state.moveLog.size() > maxRows ? (state.moveLog.size() - maxRows) : 0;
    for (std::size_t i = begin; i < state.moveLog.size(); ++i) {
        drawText(state.moveLog[i], 760.f, y, 18, colorFromHex(0xD1D5DB));
        y += 22.f;
    }
}

void Renderer::drawPromotionOverlay(sf::RenderTarget& target, const RenderState& state) {
    if (!state.promotionModal) {
        return;
    }

    sf::RectangleShape overlay(sf::Vector2f(1280.f, 720.f));
    overlay.setFillColor(colorFromHex(0x000000, 160));
    target.draw(overlay);

    sf::RectangleShape panel(sf::Vector2f(500.f, 180.f));
    panel.setPosition(sf::Vector2f(390.f, 220.f));
    panel.setFillColor(colorFromHex(0x1F2937));
    target.draw(panel);

    const std::array<int, 4> whitePromoPieces = {engine::WhiteQueen, engine::WhiteRook, engine::WhiteBishop, engine::WhiteKnight};

    for (int i = 0; i < 4; ++i) {
        const auto& rect = m_layout.promotionButtons[i];
        sf::RectangleShape choice(sf::Vector2f(rect.size.x, rect.size.y));
        choice.setPosition(sf::Vector2f(rect.position.x, rect.position.y));
        choice.setFillColor(colorFromHex(0x374151));
        target.draw(choice);

        drawPieceGlyph(target, whitePromoPieces[i], rect, colorFromHex(0xF3F4F6));
    }

    if (m_fontLoaded) {
        sf::Text label(m_font, "Choose promotion", 24);
        label.setFillColor(sf::Color::White);
        label.setPosition(sf::Vector2f(540.f, 230.f));
        target.draw(label);
    }
}

void Renderer::draw(sf::RenderWindow& window, const engine::Board& board, const RenderState& state) {
    drawBoardSquares(window, board, state);
    drawPieces(window, board, state);
    drawCoordinates(window);
    drawPanel(window, state);
    drawPromotionOverlay(window, state);
}

} // namespace chess
