# EOOL (Evil Oriented Object Lisp)

[![Build Status]][actions] [![Shared engine]][treemap] [![Incredibles-specific]][treemap]
[![RotU-specific]][treemap] [![Rat-specific]][treemap]

[Build Status]: https://github.com/seilc/evilengine/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/seilc/evilengine/actions/workflows/build.yml
[Shared engine]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fevilengine%2Fshared-engine.json
[Incredibles-specific]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fevilengine%2Fincredibles-specific.json
[RotU-specific]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fevilengine%2Frotu-specific.json
[Rat-specific]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fevilengine%2Frat-specific.json
[treemap]: https://seilc.github.io/evilengine/treemap.png

A modified version of @seilc's decompilation of [EvilEngine](https://heavyironmodding.org/wiki/EvilEngine), Heavy Iron Studios' game engine for the
PlayStation 2, GameCube, and Xbox, that includes native support for Crash Bandicoot PSX Data. One source tree builds three of Heavy Iron's games so far, and each build that has an original executable
matches it byte for byte.

The tree started as a copy of the [Ratatouille prototype](https://github.com/seilc/rat) decompilation. Code from the
other games is merged in one file at a time. Each game also has its own decompilation, where changes are made first.

![Progress treemap][treemap]

This repository does **not** contain any game assets or assembly whatsoever. Existing copies of the games are
required.

Code matched before October 21, 2026 was decompiled by hand. Since then, new code has been decompiled with the help
of an LLM, then reviewed and checked against the original binaries. Matching code is byte-for-byte identical to the
original. Names, types, and the layout of the source may still be guesses where the binaries and their debug info
don't show them.

## Supported games

| Game | Versions | Configs |
| --- | --- | --- |
| Ratatouille ([rat]) | `proto` (Jan 18, 2006) | `DEBUG`, `RELEASE`, `MASTERDEBUG`, `MASTER` |
| The Incredibles: Rise of the Underminer ([rotu]) | `us` (GIQE78), `eu` (GIQX78/GIQY78), `jp` (GIQJ8P) | `DEBUG`, `RELEASE`, `MASTERDEBUG`, `MASTER` (retail) |
| The Incredibles ([incredibles]) | 8 versions, in the table below | `MASTER` |

[rat]: https://github.com/seilc/rat
[rotu]: https://github.com/seilc/rotu
[incredibles]: https://github.com/seilc/incredibles

The versions of The Incredibles:

| Version | Disc ID | What it is |
| --- | --- | --- |
| `us` | GICE78 | Retail, USA |
| `fr` | GICF78<br>GICJ78 | Retail, France<br>Prototype (Sep 20, 2004) |
| `eu` | GICP78 | Retail, Europe |
| `de` | GICD78<br>GICH78 | Retail, Germany<br>Retail, Netherlands |
| `jp` | GICJG9 | Retail, Japan |
| `sep13` | GICJ78 | Japanese demo disc (Sep 13, 2004) |
| `sep12` | GICE78 | Prototype, USA (Sep 12, 2004) |
| `jul19` | GICE78 | Prototype, USA (Jul 19, 2004) |

Only retail `MASTER` builds of Rise of the Underminer are known to exist. Its `DEBUG`, `RELEASE`, and
`MASTERDEBUG` builds are unofficial, with no original to compare against. They use Ratatouille's compiler settings,
debug code, and libraries.

The goal is every game building in every config, so the engine's debug features (asserts, the tweak menu, the memory
tracker, etc.) work in every game. A game that only shipped `MASTER` will get its other configs once all of its
code is decompiled.

## Layout

- `src/Engine/Core/x` - engine code shared by every game.
- `src/Engine/Core/gc` - the engine's GameCube-specific code.
- `src/Engine/Game` - game code shared by two or more games.
- `src/Engine/Game/<folder>` - code only one game has. Each folder is named after Heavy Iron's source folder for
  that game:
  - `rt` - Ratatouille
  - `in2` - The Incredibles: Rise of the Underminer

  The next games will use these folders:
  - `in` - The Incredibles
  - `sb04` - The SpongeBob SquarePants Movie
  - `SB` - SpongeBob SquarePants: Battle for Bikini Bottom
  - `SD2` - Scooby-Doo! Night of 100 Frights
- `src/Engine/Game/crash` - optional support for Crash Bandicoot (PS1) levels and GOOL objects, off unless configured
  with `--crash`. See [docs/crash_gool.md](docs/crash_gool.md).
- `src/Engine/Game/allgames` - optional: Rise of the Underminer's and The Incredibles' players, NPCs, conditional
  variables and asset types in the Ratatouille prototype build, off unless configured with `rat --allgames`. See
  [docs/allgames.md](docs/allgames.md).
- `src/<sdk>` - the SDKs and libraries (dolphin, rwsdk, PowerPC_EABI_Support, bink, fmod, revolution).
- `config/<GAME>/<VERSION>/<CONFIG>/` - the configuration for each build that has an original to match.

Each build sets one flag per game. Its own game's flag is 1, and the others are 0:

- `N100F` - Scooby-Doo! Night of 100 Frights
- `BFBB` - SpongeBob SquarePants: Battle for Bikini Bottom
- `TSSM` - The SpongeBob SquarePants Movie
- `INCREDIBLES` - The Incredibles
- `ROTU` - The Incredibles: Rise of the Underminer
- `RAT` - Ratatouille

Code that differs between games is separated at compile time with `#if` checks on these flags, such as `#if RAT` or
`#if RAT || ROTU`:

```cpp
#if RAT
void xRayHitsSceneFlags(xScene* sc, const xRay3* r, xCollis* coll, U8 collType, U8 chk);
#else
void xRayHitsSceneFlags(xScene* sc, xRay3* r, xCollis* coll, U8 collType, U8 chk);
#endif
```

## Dependencies

### Windows

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.  
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

### macOS

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

- Install [wine-crossover](https://github.com/Gcenx/homebrew-wine):

  ```sh
  brew install --cask --no-quarantine gcenx/wine/wine-crossover
  ```

After OS upgrades, if macOS complains about `Wine Crossover.app` being unverified, you can unquarantine it using:

```sh
sudo xattr -rd com.apple.quarantine '/Applications/Wine Crossover.app'
```

### Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).
- For non-x86(_64) platforms: Install wine from your package manager.
  - For x86(_64), [wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

## Building

- Clone the repository:

  ```sh
  git clone https://github.com/seilc/evilengine.git
  ```

- Using [Dolphin Emulator](https://dolphin-emu.org/), extract your game to its folder in `orig`.
![](assets/dolphin-extract.png)
  - Ratatouille: `orig/RELSAB`
  - Rise of the Underminer:
    - US: `orig/GIQE78`
    - Europe: `orig/GIQX78`. The English/French disc (GIQX78) and the French/German disc (GIQY78) have the same
      executable (`sys/main.dol`, a DOL file), so either one goes here.
    - Japan: `orig/GIQJ8P`
  - The Incredibles:
    - US: `orig/GICE78`
    - France: `orig/GICF78`. The French disc (GICF78) and the Sep 20, 2004 prototype (GICJ78) have the same
      `sys/main.dol`, so either one goes here.
    - Europe: `orig/GICP78`
    - Germany: `orig/GICD78`. The German disc (GICD78) and the Dutch disc (GICH78) have the same `sys/main.dol`, so
      either one goes here.
    - Japan: `orig/GICJG9`
    - Japanese demo disc (Sep 13, 2004): `orig/GICJ78_20040913`
    - Prototype (Sep 12, 2004): `orig/GICE78_20040912`
    - Prototype (Jul 19, 2004): `orig/GICE78_20040719`
- To save space, the only necessary files are the following. Any others can be deleted.
  - Ratatouille:
    - `files/ratsgc_d.elf`
    - `files/ratsgc_m.elf`
    - `files/ratsgc_md.elf`
    - `files/ratsgc_r.elf`
  - Rise of the Underminer:
    - `sys/main.dol`
  - The Incredibles:
    - `sys/main.dol`
- Rise of the Underminer's `DEBUG`, `RELEASE`, and `MASTERDEBUG` builds also need Ratatouille's files in
  `orig/RELSAB`.
- Configure:

  ```sh
  python configure.py rat debug       # Ratatouille prototype, DEBUG
  python configure.py rat master      # Ratatouille prototype, MASTER
  python configure.py rotu            # Rise of the Underminer US, MASTER
  python configure.py rotu eu         # Rise of the Underminer Europe, MASTER
  python configure.py rotu jp         # Rise of the Underminer Japan, MASTER
  python configure.py rotu debug      # Rise of the Underminer US, DEBUG
  python configure.py incredibles     # The Incredibles US, MASTER
  python configure.py incredibles fr  # The Incredibles France, MASTER
  ```

  The arguments are the game, version, and config, in any order. Leave out the version or config to get the game's
  default. Ratatouille has no default config, so always pass one.

- Build:

  ```sh
  ninja
  ```

  The DOL is written to `build/<GAME>/<VERSION>/<CONFIG>/`.

## Running

To run a build, copy its DOL over `sys/main.dol` in an extracted copy of the game's disc, then open that file in
Dolphin.

Ratatouille's `RELEASE` build was made for a prototype Wii controller, but it also reads a GameCube controller. It
only does so when all 4 controller ports have a controller, otherwise it ignores the controller and crashes on the
loading screen. In Dolphin, set every port to Standard Controller (Options > Controller Settings).

### Memory

The `DEBUG` and `RELEASE` builds need more memory than a retail GameCube has. Set the memory size in two places:

1. Dolphin's memory override. Right-click the game in Dolphin, open Properties > Game Config > Editor, and add this to
   the User Config with the game's `MEM1Size` from the table below:

   ```ini
   [Core]
   RAMOverrideEnable = True
   MEM1Size = 36700160
   ```

2. The disc's memory size. Write the game's `bi2.bin` bytes from the table below at offset 4 of `sys/bi2.bin`. The
   game takes its memory size from this file, not from Dolphin's setting.

| Game | Memory | `MEM1Size` | `bi2.bin` bytes |
| --- | --- | --- | --- |
| Ratatouille | 35 MB | `36700160` | `02 30 00 00` |
| Rise of the Underminer | 34 MB | `35651584` | `02 20 00 00` |

Don't use more memory than this. From 36 MB up, Dolphin shows some textures and text as noise.

### Debug overlay

In the `DEBUG` and `RELEASE` builds, press Z+Start to show the debug overlay. In Rise of the Underminer, map your
controller to both port 1 and port 2 in Dolphin first. With port 1 alone, Z+Start turns the player's controls off and
on instead of showing the overlay. Ratatouille needs both ports only if you set `ShowMenuOnBoot = 1` in
`files/rats.ini`.

## Code style

The game code is formatted by hand, not with clang-format. Ratatouille's `DEBUG` build records which source line each
piece of code came from, and the layout follows it wherever it can. Some code looks inconsistent because of that, on
purpose:

- **Two statements on one line.** The original had them on one line.
  ```cpp
  if (m->asset->bezIndex != 1) return; if (m->spl) return;
  ```
- **No blank line where you'd expect one.** The original had none there, between statements or between functions.
  ```cpp
      xMovePoint* previousOption;
      xASSERT_L(218, m);
  ```
  ```cpp
  }
  void xMat3x3RotY(xMat3x3* m, F32 t)
  ```
- **Very long lines.** A statement the original kept on one line stays on one line.
  ```cpp
  AramMgr[segIndex].pAramAddress = AramMgr[blockIndex].pAramAddress + AramMgr[blockIndex].uAllocByteCount;
  ```
- **Wrapped calls.** A call breaks across lines where the original's line numbers leave room for it.
  ```cpp
  pre_render_buckets<ptank_pool__color_mat>(buckets[PGT_COLOR_MAT],
                                            buckets[PGT_COLOR_MAT] + buckets_size[PGT_COLOR_MAT], dt);
  ```
- **Assert conditions** are spelled exactly as the original assert messages show them.
  ```cpp
  xASSERT_FMT_L(142, 0==xSTFindAsset(assetID, NULL), "movie assets should NOT be in memory %X", assetID);
  ```

Please don't run an auto-formatter over the C/C++ source. New code that has no line information to follow uses 4-space
indents, puts function braces on their own line, and keeps control-statement braces on the same line.

## Diffing

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](assets/objdiff.png)

## Credits

**[@encounter](https://github.com/encounter)** -
Creating [decomp-toolkit](https://github.com/encounter/decomp-toolkit),
[dtk-template](https://github.com/encounter/dtk-template), and [objdiff](https://github.com/encounter/objdiff).
