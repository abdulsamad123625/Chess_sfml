#include "Input.h"

namespace chess {

sf::Vector2f Input::mapPixelToVirtual(const sf::RenderWindow& window, const sf::View& view, const sf::Vector2i pixel) const {
    return window.mapPixelToCoords(pixel, view);
}

bool Input::contains(const sf::FloatRect& rect, const sf::Vector2f& point) const {
    return rect.contains(point);
}

} // namespace chess
