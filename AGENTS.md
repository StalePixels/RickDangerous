# RickDangerous

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/RickDangerous.nex`. `make release` builds `build/release/RickDangerous.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

It is an engine for the player's file, and not the original's code in C. Read `docs/map.md` first: it has the data and the rules of the original.

| Path | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start, and the loop: a pass of the rules, then a picture |
| `src/machine.c` | main memory | the interrupt, the time, the keys, the sounds that are to start |
| `src/game.h` | | the plan: banks, pages, windows, and what each bank can do |
| `src/rules/` | bank 12, `state.c` in main memory | the rules. `rick.c`, `walkers.c` (enemies), `traps.c`, `things.c` (the rest), `hits.c` (what touches), `map.c` (submaps, scroll, levels) |
| `src/view/` | bank 13 | `map.c` and `row.asm` the map and the panel, `things.c` the sprites, `start.c` what is needed once |
| `src/audio/` | bank 22 | `play.c` the player for tunes and effects |
| `src/front/` | bank 23 | the title and the texts |
| `data/cast.bin` | bank 39 | the masks of the cast |
| `tools/map/` | | the map of the disk. `items.py` writes `map.json`, and `check.py` decodes it |
| `tools/art/` | | the programs that paint. `all.sh` runs them |

All pages are below 96, so the game runs on a Next with 1 MB.

### The rules

`rules_pass` does what a pass of the original does, in its order. It changes the state `st` and never draws, and calls only `sound` and `tune`. With `HOST` it compiles on a computer, for the tests. The rules are equal to the original's in every pass: run `test/rules/rules.py` after each change, and `test/next/lockstep.py` too. The second finds what the compiler for the Next does in its own way.

`rules_event` says how a pass ended. For a scroll, the loop first shows the pass, then `map_scroll` moves the picture, then the rules move their places (`rules_scroll` twice, and `rules_scrolled`).

The tables are read in place, at `ORIG(address)`. A mark that is used up is a bit in `done`, because the tables are not changed.

### Time

A pass is 2 ticks of 1/50 second. The interrupt takes a picture with the things half way between two passes, and a tick later puts them at their places. So everything moves in each frame. At 60 Hz, 5 frames in 6 count as ticks. A scroll shows 8 pictures, one for each tick.

### The picture

- **Everything is in the cell where the original has it**: the panel, the title, the texts, the box at the end. `test/next/layout.py` compares it with the original. Never move an element to make the engine simpler.
- There are two pictures on Layer 2, each a ring of 24 rows. A scroll moves the one that does not show: it changes the first line and draws the missing rows. Then that one shows. A new submap is drawn in the same way, and the second picture gets its rows in the next passes.
- The panel is in Layer 2, in the second row, over the map. It has priority colours, so nothing covers it. `move` puts the map back where the panel was.
- A tile that hides the things (flags 0x78) has indexes 128 to 255. They have the same colours as 0 to 127, with the priority bit of Layer 2, so they are in front of the sprites. `palette_set` writes both halves, and `tiles` in `start.c` moves the tiles.
- Behind words the colours are dark, and have no priority bit.
- A thing is 4 sprites of 16 x 16 with 4 bits a pixel. The last thing of the rules has the lowest sprites and is in front. Pattern memory holds 32 pictures of 4 patterns. `slot` gives a new one the place that is not in use for the longest.
- The title and the texts are on the tilemap, in front. Cell 0, 0 of the original is row 4, column 4 there.
- The words at the end of a game are drawn into Layer 2, on the priority colours, so that no wall hides them.

### Memory windows

During the game MMU1 to MMU3 hold the original from 0x9E00 to 0xFDFF, for `ORIG`. MMU0 is a window for all: map the page that you need each time, because a call of another bank can have changed it. The interrupt puts it back. There is no ROM, so no file call is possible after `load`.

### The sound

The rules ask with `sound` and `tune`. The interrupt starts them and runs the player once a tick. The tune has the first AY chip and the effects the second. In the original they share one.

### Where it is not the original

- The map scrolls by 8 lines a tick, not by 32 in 4.
- An effect does not take a voice from a tune.
- The Kempston joystick works.
- An enemy that climbs out of the map is gone, where the original crashes.
- The title and the texts have the first place of the level behind them, in dark colours.

### Rules for a change

- An array in a 16K bank is reached through a pointer: `src/bank.h`.
- After a change in `src/view/` or `src/front/`, run `test/next/view.py` and `test/next/layout.py`. After one in `src/audio/`, `test/audio/audio.py` and `test/next/sound.py`.
- `sp.py audit` names two uses of `audio_do` in `src/machine.c`. They are right: the interrupt maps the bank itself before the calls.
- `test/README.md` says what the tests need.
