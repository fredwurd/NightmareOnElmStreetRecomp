# A Nightmare on Elm Street Recompiled

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

A native static recompilation of **A Nightmare on Elm Street (USA)** for the NES, built with [NESRecomp](https://github.com/mstan/nesrecomp) and [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui). It runs from your own original ROM and is packaged for [RecompLauncher](https://recomplauncher.com).

## Features

- **Static recompilation**: 4,722 code seeds cover every ROM path tested (title, menus, first house, Dream World); 100% of tested ROM instructions run as native code and about 98.7% of all CPU cycles run natively (the rest is the game's RAM-resident code and PPU/APU work).
- **Up to 4K at 60 FPS**: borderless fullscreen renders at your display resolution (3840 x 2160 on a 4K display) with VSync. Windowed sizes from 2x to 8x; integer scaling, nearest/linear/sharp-bilinear filters.
- **Cheats menu**: seven cheats in the in-game menu (Escape or controller RB, then **Cheats**), matching the classic Game Genie / Action Replay effects.
- **Achievements**: 10 achievements tracked locally with unlock toasts and saved under the game's data folder. The same unlocks fire Recomp Achievements events (`achievements.json`).
- **Controller support**: Xbox, DualSense and Switch Pro controllers work out of the box, plus any other SDL game controller. Controllers can be hot-plugged and used together for up to 4 players (player 1 uses the keyboard and the first controller; players 2 to 4 use controllers 2 to 4).
- **4-player support**: the game's four-player mode is enabled; configure seats in recomp-ui's Controls page or `config.ini`. Cheats and achievement checks use each seat's own active flags and work in 1 to 4 player games.
- **Save states and rewind**: F7 opens the 12-slot state browser with thumbnails; F8 opens rewind. The in-game menu has the same actions.

## Requirements

- Your own copy of **A Nightmare on Elm Street (USA)** for the NES (`.nes`, 131,088 bytes, iNES header `4E 45 53 1A 08 00 70 08`, payload CRC32 `DA2CB59A`, full-file SHA-256 `7d441bd193d45216c4ca40b5b83c2ab05a4652ef0aa1061de631b17d626e2695`). The ROM is **not** included in this repository or in any release.
- Windows 10 or 11, 64-bit. The release build includes the runtime DLLs it needs.

## Play with RecompLauncher

1. Install the release ZIP from the GitHub Releases page (or add the folder in RecompLauncher's Developer tools while testing).
2. Point RecompLauncher at your `.nes` file when it asks for your copy.
3. Play. RecompLauncher writes `config.ini` and `achievements.txt` under `{data}` and passes them to the game.

## Controls

Controllers use SDL's game-controller names, so the same physical buttons work on every supported pad. The NES pad buttons follow their physical positions: A is the bottom face button, B is the face button to its left. On a Switch Pro pad this means the button labelled B is NES A and the button labelled Y is NES B. To use the printed Switch Pro labels instead, set `a = b` and `b = a` under `[Gamepad.Player1]` to `[Gamepad.Player4]` in `config.ini`.

| NES action | Keyboard | Xbox | DualSense | Switch Pro |
| --- | --- | --- | --- | --- |
| D-pad | Arrow keys | D-pad | D-pad | D-pad |
| A | Z | A (bottom) | Cross (bottom) | B (bottom) |
| B | X | X (left) | Square (left) | Y (left) |
| Select | Backslash | View | Create | Minus |
| Start | Return | Menu | Options | Plus |
| In-game menu | Escape | RB | R1 | R |
| Fast-forward (hold) | Tab | RT | R2 | ZR |
| Save states browser | F7 | View + L3 | Create + L3 | Minus + L3 |
| Rewind | F8 | View + R3 | Create + R3 | Minus + R3 |
| Fullscreen | F11 or Alt+Enter | - | - | - |
| Screenshot | F12 | - | - | - |

`L3` and `R3` are stick clicks. Plug in controllers at any time. Player 1 reads the keyboard and the first free controller, Player 2 reads the next controller, and Players 3 and 4 follow in order. NESRecomp supplies the default NES pad map (`a` and `x` face buttons, Back/Start, D-pad), and the game profile sets the controller shortcut pads. They are saved in `[Gamepad.Player1]` to `[Gamepad.Player4]` and `[Gamepad.Shortcuts]` in `config.ini` when the game writes that file. To change a pad button, edit those sections, or open recomp-ui's Controls page by starting the game directly (not through RecompLauncher) with `NESRECOMP_NO_LAUNCHER` unset and with `SkipLauncher = 0` under `[Launcher]` in `config.ini`.

## Cheats

Open the in-game menu (**Escape**, or **RB** on Xbox, **R1** on DualSense, **R** on Switch Pro) and select **Cheats**. Cheats are saved in `[Game]` of `config.ini`. Using a cheat marks the session as casual for Recomp Achievements and pauses local achievement unlocks.

| Menu row | Effect | RAM address |
| --- | --- | --- |
| Infinite Zzz | Refill the sleep meter in the normal world | `$06C8-$06CB` = `0A` |
| Infinite Lives | Keep active players at 9 lives | `$0139-$013C` = `09` |
| Invincible | Hold the invulnerability timer | `$06BA-$06BD` = `52` |
| Infinite Health | Reset the hit counter each frame | `$010A-$010D` = `00` |
| All Dream Warriors | Unlock Shadow Warrior, Necromancer and Acrobat | `$06BE-$06C1` = `07` |
| One-Hit Bosses | Keep stage boss and Freddy HP at zero | `$0113` = `00` |
| Bones Ready (31) | Keep the stage bone counter at 31 | `$06EB` = `1F` |
| Warrior Form (P1) | Force Normal / Shadow Warrior / Necromancer / Acrobat | `$054D` = `00`-`03` |

Command-line switches for testing: `--cheat inf-zzz` (repeatable; ids: `inf-zzz`, `inf-lives`, `invincible`, `inf-health`, `all-warriors`, `one-hit-bosses`, `max-bones`) and `--warrior-form 0..3`.

## Achievements

| # | Title | Description | Points |
| --- | --- | --- | --- |
| 1 | Welcome to Elm Street | Start a game | 5 |
| 2 | Sweet Dreams | Fall into the Dream World | 10 |
| 3 | Dream Warrior | Unlock your first Dream Warrior | 10 |
| 4 | Dream Team | Unlock all three Dream Warriors | 25 |
| 5 | Warrior Within | Transform into a Dream Warrior | 10 |
| 6 | Bone Collector | Collect 10 bones in one stage | 10 |
| 7 | Bone Dry | Collect 31 bones in one stage | 25 |
| 8 | No More Nightmares | Defeat a stage boss | 25 |
| 9 | Elm Street High | Reach the final stage | 25 |
| 10 | Freddy's End | Beat the game | 50 |

Unlocks are saved in `achievements.txt`: under `{data}` when RecompLauncher starts the game, otherwise in the current working directory. The in-game menu's **Achievements** section lists each one as Off or On.

RecompLauncher's hosted achievements list format does not list NES yet. This game therefore tracks all 10 achievements locally now, and also fires the matching Recomp Achievements events through `achievements.json` (and `rl_ach_casual("cheats")` when a cheat is used) for when NES lists are supported.

## Build from source

Prerequisites: Git, CMake 3.20+, Python 3.11+, and MSYS2 with `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-ninja` and `mingw-w64-ucrt-x86_64-SDL2` (or MSVC with vcpkg SDL2).

```bash
git clone --recursive https://github.com/OWNER/nightmare-on-elm-street-recomp.git
cd nightmare-on-elm-street-recomp
cmake -S . -B build_release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNESRECOMP_ROM="C:/path/to/Nightmare on Elm Street, A (USA).nes" \
  -DNESRECOMP_RECOMP_UI="$(pwd)/recomp-ui"
cmake --build build_release
```

Packaging for RecompLauncher (release profile, Windows x64):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/make_release.ps1 -Rom "C:\path\to\Nightmare on Elm Street, A (USA).nes"
```

The packager refuses quick builds, ROMs and player data in the archive. It writes `README.txt` from `README.md`, adds `recomplauncher.json` and `achievements.json`, and includes the box art as `assets/img/boxart.tga`.

## Repository layout

- `src/nightmare_extras.c` — cheats, menu rows, settings, options.
- `src/nightmare_achievements.c` — local achievement state and Recomp Achievements events.
- `achievements.json` — Recomp Achievements events list.
- `recomplauncher.json` — RecompLauncher Easy Setup manifest.
- `game.toml`, `cyc_seeds.txt` — NESRecomp configuration and code coverage seeds.
- `nesrecomp/`, `recomp-ui/`, `third_party/RecompAchievements/` — pinned git submodules.

## Credits and license

- Recompilation engine: [NESRecomp](https://github.com/mstan/nesrecomp) by mstan (see its license in `nesrecomp/`).
- Launcher UI: [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui) (see `recomp-ui/LICENSE`).
- Achievements library: [Recomp Achievements](https://github.com/elripalda/RecompAchievements) (Recomp Achievements License 1.0; see `third_party/RecompAchievements/LICENSE`).
- Game code, art and music are the property of their respective owners. This project ships no game data.

Project code in `src/`, `tools/` and the configuration files is released under the MIT License (see `LICENSE`).
