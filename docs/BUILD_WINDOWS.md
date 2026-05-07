# Windows Build (SFML 3.0.2, dynamic DLL linking)

## 1) Prerequisites
- CMake 3.21+
- Visual Studio 2022 (MSVC)
- SFML 3.0.2 extracted at:
  - `C:\libraries\SFML-3.0.2\`

## 2) Configure + build
From repository root:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/libraries/SFML-3.0.2"
cmake --build build --config Release
```

If `find_package(SFML 3 ...)` cannot find SFML, use one of:

```powershell
cmake -S . -B build -DSFML_DIR="C:/libraries/SFML-3.0.2/lib/cmake/SFML"
cmake --build build --config Release
```

or set both:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/libraries/SFML-3.0.2" -DSFML_DIR="C:/libraries/SFML-3.0.2/lib/cmake/SFML"
```

## 3) Runtime DLLs (dynamic linking)
Copy SFML DLLs from your SFML `bin` directory next to the generated executable
(e.g. `build/Release/chess_sfml.exe`) or add that SFML `bin` directory to your `PATH`.

Typical required DLLs include `sfml-graphics-3.dll`, `sfml-window-3.dll`, `sfml-system-3.dll`, `sfml-audio-3.dll`.

## 4) Assets runtime path
The app looks for `assets` in:
- `./assets`
- `../assets`
- `../../assets`

So you can either:
- run from repo root, or
- copy the `assets` folder next to the executable.

## 5) Perft CLI
Examples:

```powershell
./build/Release/chess_sfml.exe --perft "startpos" 4
./build/Release/chess_sfml.exe --perft "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" 4
```

Expected start position values:
- depth 1: 20
- depth 2: 400
- depth 3: 8902
- depth 4: 197281

## Engine notes
- Board representation: mailbox-style 64-square array (`0..63`) for readability and safe make/unmake debugging.
- Move generation: pseudo-legal generation followed by legality filtering via make/unmake and in-check test.
