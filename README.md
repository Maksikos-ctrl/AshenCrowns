# Ashen Crowns

**A medieval grand strategy and dynasty simulation written in C++20.**

![Version](https://img.shields.io/badge/version-0.7-blue) ![C++](https://img.shields.io/badge/C%2B%2B-20-blue) ![SDL](https://img.shields.io/badge/SDL-2-green)

Ashen Crowns is a single-player strategy game set on an original fictional continent. Lead a royal house, manage its economy, negotiate with rival kingdoms and command armies. Your campaign continues across generations as rulers age, fall ill and pass their crown to an heir.

![Campaign map](screenshots/map.png)

## Features

- 60 provinces, six kingdoms and 12 starting rulers with distinct talents.
- Dynasties, marriages, children, inheritance, vassals and court intrigue.
- AI diplomacy, wars, occupation and negotiated territorial concessions.
- Recruitment, troop training, promotions, supply and army movement.
- Regional markets, trade caravans, construction and treasury history.
- 3D battle and settlement scenes, seasonal weather and epidemics.
- 50 narrative events, original background music and campaign saves.

| Court and dynasty | Settlements |
| --- | --- |
| ![Family](screenshots/family.png) | ![Village](screenshots/village.png) |
| **Battles** | **Economy** |
| ![Battle](screenshots/melee.png) | ![Budget](screenshots/accounts.png) |

## Build and run

Requirements: a C++20 compiler, CMake 3.18 or newer, SDL2 and Git (for cloning). The game interface is currently in Russian.

### macOS (Homebrew)

```sh
brew install cmake sdl2
```

### Fedora Linux

```sh
sudo dnf install gcc-c++ cmake SDL2-devel
```

### Build from the repository root

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
./build/AshenCrowns
```

Alternatively, run `bash play.command` on macOS or Linux.

## Controls

| Key | Action |
| --- | --- |
| Space | Pause / resume |
| Esc | Return to menu |
| F5 / F9 | Quick save / load |
| M | Toggle music |
| WASD | Move settlement camera |
| Q / E | Rotate camera |
| Mouse wheel | Zoom |

## Project structure

```text
src/          Simulation, rendering and game interface
data/         JSON world, factions, events and balance definitions
assets/       Runtime graphics, fonts and music
tests/        Automated simulation tests
tools/        Asset generation scripts
vendor/       Third-party headers and notices
screenshots/  In-game screenshots
docs/         Detailed gameplay documentation
```

The simulation is built as a separate CMake library (`sim`). World and campaign logic are separated from the SDL interface. The game uses seeded randomness and JSON campaign saves.

## Testing and formatting

```sh
ctest --test-dir build --output-on-failure
```

The seven test suites cover economy, campaign, towns, realms, army movement, dynasty and interface. The repository includes a `.clang-format` configuration for C++ source files. Third-party headers are left unchanged.

## Development status

Version 0.7 is a playable prototype. AI battles are resolved strategically, each kingdom has one main field army, and settlements use procedural regional layouts rather than free building placement. Future work includes deeper production chains, tactical unit commands, sieges and a personal hero career.

See the [Russian gameplay guide](docs/GAMEPLAY.ru.md) for detailed rules, save compatibility and mechanics.

## Credits and licensing

Ashen Crowns uses SDL2, nlohmann/json, stb and DejaVu fonts. Third-party notices are included in `vendor/` and `assets/`. No project-wide open-source license has been selected yet.
