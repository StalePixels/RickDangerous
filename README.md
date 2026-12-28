# Rick Dangerous Enhancer

Rick Dangerous, by Core Design for Firebird, on the ZX Spectrum Next. This is an engine of its own that plays your copy of the Spectrum game, with 256-colour pictures, hardware sprites and a map that scrolls smoothly. The levels, the traps, the texts and the tunes come from the original disk image, and the rules are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title, with the choice of controls"> <img src="docs/screenshots/boulder.png" width="256" height="192" alt="Rick runs from the boulder in the jungle"> <img src="docs/screenshots/castle.png" width="256" height="192" alt="Rick shoots at a guard in the castle, beside a prisoner">

## Get the game

The game is on SPUN, the Next's package manager: [Rick Dangerous Enhancer](https://spun.nextbestnetwork.com/catalogue/t4mkua). On a Next with SPUN:

```
.spun get t4mkua
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/t4mkua/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/rick_dangerous](https://www.stalepixels.com/dev/spooge/rick_dangerous/).

You need the original game as `Rick Dangerous.dsk`, the +3 disk. The program reads everything of the game from that file, and has none of it itself.

## Play

Put `RickDangerous.nex` in a folder on the SD card and open it in the NextZXOS Browser. If `Rick Dangerous.dsk` is not in the same folder, the program downloads it once, over WiFi. It checks the file at each start.

Rick crashes in South America, and after that Egypt, a castle and a missile base wait for him. Nearly everything is a trap. A trap that you know is a trap that you can use on somebody else.

| | Left, right | Up, down | Fire |
|---|---|---|---|
| 1 Keyboard | Z, X | O, K | ENTER |
| 2 Kempston | joystick | joystick | button |
| 3 Cursor | 5, 8 | 7, 6 | 0 |
| 4 Sinclair | 6, 7 | 9, 8 | 0 |

Choose with 1 to 4 on the title. ENTER starts the game too.

- Up jumps, and climbs. Down crawls, and climbs down.
- Fire and up shoots. Fire and down puts a bomb: get away from it.
- Fire and a side uses the stick. It stops an enemy for a moment, and wakes some traps.
- The top line has the score, bullets, bombs and lives. A crate gives you six bullets or six bombs.
- P holds the game. Q ends it.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/RickDangerous.nex
make release    build/release/RickDangerous.nex
```

The build does not need the original. The tools for the pictures and the tests do: put `Rick Dangerous.dsk` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [tools/art/README.md](tools/art/README.md): how the pictures are painted.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
