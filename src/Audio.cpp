#include "Audio.h"

namespace chess {

bool Audio::initialize(const std::filesystem::path& assetsRoot) {
    bool anyLoaded = false;
    anyLoaded |= loadOne("move", assetsRoot / "sounds" / "move.ogg");
    anyLoaded |= loadOne("capture", assetsRoot / "sounds" / "capture.ogg");
    anyLoaded |= loadOne("check", assetsRoot / "sounds" / "check.ogg");
    anyLoaded |= loadOne("game_end", assetsRoot / "sounds" / "game_end.ogg");
    return anyLoaded;
}

bool Audio::loadOne(const std::string& key, const std::filesystem::path& path) {
    sf::SoundBuffer buffer;
    if (!buffer.loadFromFile(path.string())) {
        return false;
    }
    m_buffers[key] = std::move(buffer);
    return true;
}

void Audio::play(const std::string& key) {
    const auto it = m_buffers.find(key);
    if (it == m_buffers.end()) {
        return;
    }
    if (!m_sound.has_value()) {
        m_sound.emplace(it->second);
    } else {
        m_sound->stop();
        m_sound->setBuffer(it->second);
    }
    m_sound->play();
}

void Audio::playMove() { play("move"); }
void Audio::playCapture() { play("capture"); }
void Audio::playCheck() { play("check"); }
void Audio::playGameEnd() { play("game_end"); }

} // namespace chess
