#pragma once

#include <SFML/Audio.hpp>

#include <filesystem>
#include <unordered_map>

namespace chess {

class Audio {
public:
    bool initialize(const std::filesystem::path& assetsRoot);

    void playMove();
    void playCapture();
    void playCheck();
    void playGameEnd();

private:
    bool loadOne(const std::string& key, const std::filesystem::path& path);
    void play(const std::string& key);

    std::unordered_map<std::string, sf::SoundBuffer> m_buffers;
    sf::Sound m_sound;
};

} // namespace chess
