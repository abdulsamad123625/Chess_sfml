cmake_minimum_required(VERSION 3.21)
project(ChessSFML VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHESS_BUILD_GUI "Build SFML GUI executable" ON)

set(ENGINE_SOURCES
    src/engine/Board.cpp
    src/engine/Move.cpp
    src/engine/MoveGen.cpp
    src/engine/Rules.cpp
    src/engine/Perft.cpp
    src/engine/Zobrist.cpp
    src/engine/Search.cpp
    src/engine/Eval.cpp
)

set(ENGINE_HEADERS
    src/engine/Board.h
    src/engine/Move.h
    src/engine/MoveGen.h
    src/engine/Rules.h
    src/engine/Perft.h
    src/engine/Zobrist.h
    src/engine/Search.h
    src/engine/Eval.h
)

add_library(chess_engine STATIC ${ENGINE_SOURCES} ${ENGINE_HEADERS})
target_include_directories(chess_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CHESS_BUILD_GUI)
    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)

    add_executable(chess_sfml
        src/main.cpp
        src/GameApp.cpp src/GameApp.h
        src/Renderer.cpp src/Renderer.h
        src/Input.cpp src/Input.h
        src/Audio.cpp src/Audio.h
    )

    target_link_libraries(chess_sfml PRIVATE chess_engine SFML::Graphics SFML::Window SFML::System SFML::Audio)
    target_compile_definitions(chess_sfml PRIVATE CHESS_WITH_GUI=1)

    if(MSVC)
        target_compile_options(chess_sfml PRIVATE /W4 /permissive-)
        target_compile_options(chess_engine PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chess_sfml PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(chess_engine PRIVATE -Wall -Wextra -Wpedantic)
    endif()
else()
    add_executable(chess_perft src/main.cpp)
    target_link_libraries(chess_perft PRIVATE chess_engine)
    if(MSVC)
        target_compile_options(chess_perft PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chess_perft PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
