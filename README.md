# RiftRogue

A small offline MOBA written in C++ with SDL2. Single lane, two champions,
minion waves, towers and a nexus. Built as my final-year project.

## Overview

You play a blue-side champion against an AI-controlled red champion. Waves
of three melee and three caster minions spawn every 25 seconds (first wave
at 0:45) and push down the lane. Last-hit minions for gold, spend it on
items, work with your minions to bring down towers, and eventually destroy
the enemy nexus.

## Features

- Single-lane map with spawn points, inner and outer towers, and a nexus
  on each side.
- Minion waves with role-based behaviour (melee frontline, casters behind).
- Player champion with WASD movement, auto-attack, and two abilities.
- AI champion with rule-based lane behaviour (advance, hold, farm, poke
  the player, retreat when low).
- Tower combat with minion-shielding (towers prefer minions, only switch
  to champions when nothing else is in range).
- Nexus win condition gated behind tower destruction.
- Gold economy with last-hit attribution for minions, towers and champions.
- Four-item shop (damage, HP, attack speed, move speed).
- Two abilities: Q is a damage projectile, E is a short self-buff.
- HUD with match timer, health/mana bars, gold, ability cooldowns, and a
  victory/defeat banner.

## Tech stack

- C++17
- SDL2 for windowing, input and 2D rendering
- CMake (3.16+) build system, with CMakePresets for Visual Studio
- vcpkg for SDL2 on Windows, apt for SDL2 on Linux
- Custom test harness (header-only, no third-party test framework)
- GitHub Actions for CI

## Controls

| Key | Action |
|---|---|
| W / A / S / D | Move |
| Q | Power Bolt (projectile ability) |
| E | Battle Surge (self-buff ability) |
| B | Open/close shop |
| 1 - 4 | Buy item in shop slot |
| P | Pause |
| R | Reset match |
| Esc | Quit |

## Building

### Linux

```
sudo apt install libsdl2-dev cmake ninja-build
cmake -S . -B build -G Ninja
cmake --build build
./build/RiftRogue
```

### Windows

Install SDL2 via vcpkg:

```
vcpkg install sdl2
vcpkg integrate install
```

Edit `CMakePresets.json` so the `CMAKE_TOOLCHAIN_FILE` path points at your
vcpkg install, then open the folder in Visual Studio. The preset will
handle configure/build.

## Testing and CI

Unit tests live under `tests/` and are built alongside the game by
default. Disable with `-DRIFTROGUE_BUILD_TESTS=OFF` if you only want the
game binary.

Run tests directly:

```
./build/riftrogue_tests
```

or via CTest:

```
ctest --test-dir build --output-on-failure
```

The suite covers vector math, the damage/armor formula, target selection,
wave timing, shop purchases, ability cooldowns and mana, and a handful of
other logic systems. Renderer and SDL event-loop code aren't unit tested
(they need a window); those are exercised manually.

A GitHub Actions workflow (`.github/workflows/ci.yml`) runs the build and
test suite on Ubuntu on every push and pull request.

## Project layout

```
include/        public headers, mirrored by src/
  core/           Game, GameState
  data/           Enums, Stats, GameplayTypes, GameConstants, Items
  entities/       Entity, Unit, Champion, Minion, Tower, BaseCore, Projectile
  systems/        Map, Lane, WaveManager, Targeting, Collision, Combat,
                  ChampionAIController, HUD, Shop, BitmapFont
  utils/          Vector2
src/            implementations
tests/          unit tests + test harness
```

## Known limitations

Things that are intentionally out of scope:

- No networking or multiplayer
- Single lane, no jungle
- No champion levelling, no ultimate ability, no crowd control
- Items stack additively, no unique passives
- No pathfinding - units move in straight lines
- Bitmap font only, no SDL_ttf / .ttf assets

THANKS, :)
Andrei Ciustea
SID: 2304748