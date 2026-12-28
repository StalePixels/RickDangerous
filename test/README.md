# The tests

They compare memory and registers, never a picture by eye. Run them from the folder of the game. They need the original in `original/`, and the Python packages `z80` and Pillow.

## On your computer

These also need clang, or another C compiler in `CC`.

| Test | What it compares |
|---|---|
| `python test/rules/rules.py [GAMES] [PASSES] [SEED]` | `src/rules/` with the original's own code, the whole state after each pass, with keys by chance. `JOBS` is the number of processes |
| `python test/audio/audio.py` | `src/audio/play.c` with the original's own player, every AY register in each frame |
| `python test/leaks.py [NEX]` | the NEX and all files that git would take with the original's bytes and texts: nothing of it may be there |

## On the Next

These start the NEX from NextZXOS on an SD card image, in MAME. They use no sound device.

| Variable | What it is |
|---|---|
| `PINESY` | the emulator, MAME with the driver `tbblue` |
| `PINESY_HARNESS` | the folder of pinesy-harness, which makes the card |
| `PINESY_HARNESS_IMAGES` | a folder for the card images, outside the project |
| `RICK_NEX` | the NEX. Without it, the release |

| Test | What it compares |
|---|---|
| `python test/next/lockstep.py [SEED] [SECONDS]` | each pass of the rules on the Next with the same pass on your computer |
| `python test/next/layout.py` | the title, the text of a level, the game and its end with the original in MAME's `spec128`, cell by cell: every element is where the original has it |
| `python test/next/view.py [PART PARTS]` | every line of the map and the panel on Layer 2 and every sprite with what the state asks for, in all submaps. It also gives the time of a pass. It needs `art/`: `tools/masks.py png` |
| `python test/next/sound.py [SECONDS]` | the registers of both AY chips with `play.c`, in each frame |
| `python test/next/look.py "FRAMES" ["KEYS"] ["POKES"]` | nothing: snapshots, to `build/look/` |

`test/rules/time.sh LOG` runs the original in MAME's `spec128` and writes how many frames each pass takes.
