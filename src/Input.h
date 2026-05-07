#pragma once

#include <SFML/Graphics.hpp>

namespace chess {

class Input {
public:
    [[nodiscard]] sf::Vector2f mapPixelToVirtual(const sf::RenderWindow& window, const sf::View& view, sf::Vector2i pixel) const;
    [[nodiscard]] bool contains(const sf::FloatRect& rect, const sf::Vector2f& point) const;
};

} // namespace chess
