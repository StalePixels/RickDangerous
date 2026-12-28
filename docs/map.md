# The original

This page describes the original game: its disk, its data and its rules. The game in `src/` is made from this page. `tools/map/map.json` has every item with its place in the file, `tools/map/items.py` writes it, and `tools/map/check.py` decodes it to `build/map/items/`.

A number after `0x` with four digits is an address in the memory of the running game.

## The disk

`Rick Dangerous.dsk` has 40 tracks of 9 sectors of 512 bytes. Each track has a header of 256 bytes in the file.

| Where | What |
|---|---|
| track 0, sector 1 | the boot sector. It loads 81 sectors from track 20 on to 0x5E00, and jumps to 0xAB4D |
| track 1 | a BASIC program that no part of the game uses |
| tracks 20 to 28 | the game, 41472 bytes for 0x5E00 to 0xFFFF. All of it is plain |

There is no loading screen. The game runs with the 48K ROM and bank 0. On a 128K machine it moves the sound player to bank 1 and plays through the AY. A 48K machine has clicks for some effects and no tunes. This page is about the 128K machine.

## Time

A pass of the main loop is 2 frames, so 25 in a second, in every place. `test/rules/time.sh` measures it. A scroll of the map takes 8 frames, and a new start after a lost life 9.

The order of a pass: the 12 things, the bonus clock, a lost life or a way out, the picture, a scroll.

## The screen

The map is in cells of 8 x 8 pixels. The game keeps 44 rows of 32 cells: 8 above the screen, 24 on it and 12 below. A place has x from 0 to 255 and y from the top of those 44 rows, so the screen is y 64 to 255. Things live in all of it.

The panel is over the map, in row 1 of the screen: the score in columns 1 to 6, bullets from 9, bombs from 17 and lives from 25, six at most of each. The signs have black paper, and where there is no sign the map shows. Things are not drawn in its cells. The panel is also on the text of a level, and not on the title.

| Text | First cell, row and column |
|---|---|
| the name on the title | 2, 1 |
| the four controls | 7, 10. One every second row. The word of the chosen one starts in column 14 and changes its colours |
| fire to start | 18, 7 |
| the text of a level | from the table of levels |
| game over | 10, 11: a blue box of 3 rows of 11 cells |

Rick stays between y 0x60 and 0xCC. When he is above or below at the end of a pass, the map moves by 8 rows, in two steps of 4. All things move with it, and one that leaves the 44 rows is gone. Then the things of the 8 new rows appear.

A thing is not drawn in a cell with a tile that has one of the flags 0x78.

## Pictures

| What | Where | Format |
|---|---|---|
| tiles, set 0 and 1 | 0x7100, 0x7A00 | 256 of 8 x 8 pixels each. Set 0 is for levels 0 and 1, set 1 for 2 and 3 |
| their colours | 0x7900, 0x8200 | an attribute for each. The level gives that of tile 0 |
| the cast | 0x8383 + 126 n, n from 1 to 54 | 24 x 21 pixels |
| a crate, a jewel | 0x6BA4, 0x6C22 | the same format. The start copies them to 0x6A80 and 0x7080 |
| letters | 0x9E95 | 42 of 8 x 8 pixels. Letter n has code n + 0x37: digits, letters, bullet, bomb, head, comma, point, question mark |

A line of the cast has 6 bytes: the pixels of the right, middle and left third, then the mask of the left, right and middle third. A clear bit of the mask is dark.

| Pictures | Who |
|---|---|
| 1 to 3 | Rick walks |
| 4 | he falls |
| 5 | a bullet |
| 6, 7 | he crawls |
| 8, 9, 10 | he shoots, uses his stick, climbs |
| 11 | a bomb |
| 12 | a crate of bullets |
| 13 to 15 | an explosion |
| 16, 17, 18 | the items of levels 2, 0 and 3 |
| 19 to 23 | the enemy of level 1: three steps, falls, climbs |
| 24 to 27 | the enemy of level 0: three steps, falls |
| 28 to 32 | the enemy of levels 2 and 3 |
| 33 to 54 | blocks, traps and animals |

## The map

| Table | Where | An entry |
|---|---|---|
| levels | 0xE4AE, 5 of 11 bytes | the address of the text, its place on the Spectrum's screen, the attribute of tile 0, x, y (2 bytes), submap, top row. The fifth is the text at the end |
| submaps | 0xD55C, 34 of 7 bytes | set of tiles, then the addresses of the blocks, the ways and the marks |
| blocks | 0xAF64 | 8 numbers for each 4 rows |
| tiles of a block | 0xC31C, 256 of 16 bytes | 4 rows of 4 tiles |
| ways | 0xD64A | side (0 left, 1 right), row, submap, row there. 0xFFFF in place of a submap is the end of the level |
| marks | 0xD7FC | the things. See below |
| flags | 0xF6C0, 0xF6D0 | 8 pairs for each set: how many tiles, and their flags |

A way is right when his row is its row or one of the 2 after it. The top row of the new submap is the old one less the difference of the two rows.

The flags of a tile:

| Flag | What it does |
|---|---|
| 0x80 | the top of a ladder: it holds him, and he can climb down |
| 0x40 | solid |
| 0x20 | throws him up, when he falls on it |
| 0x10 | holds from above, lets through from below |
| 0x08 | in front of the things |
| 0x04 | kills |
| 0x02 | can be climbed |

A body is 24 pixels wide, but only x + 4 to x + 19 counts for the map, in 2 or 3 columns and 3 or 4 rows. In the outer columns 0x10 and 0x02 count for nothing, and in all rows but the lowest neither do 0x80 and 0x10. The exact masks are in `body` of `src/rules/hits.c`.

A mark has 5 bytes:

| Byte | What |
|---|---|
| 0 | its row, bits 3 to 7. 0xFF is the end of a list |
| 1 | the kind of thing. The game sets bit 7 when it is used up |
| 2 | flags: 0x01 once only, 0x02 a solid block, 0x04 kills while it waits, 0x08 kills when it goes, 0x10 a bomb wakes it, 0x20 a bullet, 0x40 the stick, 0x80 Rick |
| 3 | x in bits 3 to 7, rows to add in bits 0 to 2 |
| 4 | the same for the place that wakes it. For an enemy: how far it walks, and in bits 0 to 2 a first wait of 32 passes each |

## The things

12 slots: a solid block, Rick, his bullet, his bomb, 5 traps or items, 3 enemies. When all slots of a sort are full, a mark gives nothing. A later slot is in front.

The kinds are at 0xD31C, 8 bytes each: width, height, picture or list of pictures, list of moves, width and height of the place that wakes it (in 8 pixels).

| Kind | What it is |
|---|---|
| 1, 2, 3 | Rick, bullet, bomb |
| 4 to 15 | enemies, in groups of three: walks to and fro, turns to him, climbs |
| 16, 17 | bombs, bullets: he then has 6 |
| 18 to 21 | the item of a level, 500 points |
| 22, 23 | start and end of a stretch with a bonus |
| 24 to 70 | blocks and traps |

### Rick

All speeds are for a pass. y moves by a 16-bit speed in 1/256 of a line. It grows by 0x80, to 0x800 at most.

- He walks and climbs 2 pixels. x stays below 0xE8. Over an edge he goes to x 0xE4 or 2 of the next submap.
- A jump starts at -0x580. His head on something stops it. On the ground his speed is 0x100.
- From a spring he leaves at -0x800 with up held, and else with a little less than he came with.
- Up on a ladder tile, or up or down in the air, makes him climb. Off the end of a ladder he goes at -0x300 or 0x100.
- Down makes him crawl. He gets up when nothing is above him. While he crawls, 8 lines of his height do not count.
- Fire on the ground, when he did not crawl the pass before: with a side, his stick, at 14 lines from his top. With up, a shot. With down, a bomb.
- One bullet and one bomb at a time. A bullet goes 8 pixels.
- A bomb takes 50 passes. It ticks when 20 are left and blows from 19 on. Until 4 are left it kills him. Its blast is 32 wide from x - 4 and 29 high from y - 4.
- He has 6 lives, 6 bullets and 6 bombs. A lost life gives him 6 of both, and puts him where he came into the submap.

### Enemies

- They fall as he does, and walk 2 pixels.
- The first sort turns at walls and after half as many passes as the x of its trigger place.
- The second turns to him each time (x & 0x1E) is 0x10.
- The third turns by chance when (x & 0x1E) is 8. At a ladder it climbs when he is above or below, and leaves the ladder towards him when his place is at its height.
- His stick stops an enemy for 20 passes, counted from the last touch.
- A bullet, a blast, a block, a trap that kills and a tile that kills finish them: 50 points. They fly off at -0x400, turning over.

### Traps

A trap waits until one of its wakers comes to its place. Then it follows its moves: how many passes, x step, y step. At the end it is gone (flag 0x01) or goes back and waits. Its pictures repeat from the first of its list, with 0 for none and bit 7 for a mirror.

### Random numbers

One place takes them: the third sort of enemy. A 16-bit seed adds the low half of the count of interrupts, 13, and the high half with the carry. The low byte of the result is then all bytes XORed with each other and with the value in A.

### The bonus

It starts at 2000 and goes down by 10 every 30 passes. The score gets it at the end of the stretch. After the last level the score gets 10000 for each life, and 10000 more.

### Faults

- The Kempston choice of this disk does not read the joystick. He walks right all the time. The new game reads it.
- An enemy that climbs out of the 44 rows makes the original crash. In the new game it is gone.

## Controls

| | Keys |
|---|---|
| keyboard | Z, X, O, K, ENTER |
| cursor | 5, 8, 7, 6, 0 |
| Sinclair | 6, 7, 9, 8, 0 |

ENTER is always fire on the title. P stops the game until P is down again. Q ends it.

## Sound

| Tune | When |
|---|---|
| 0 to 3 | the text of each level |
| 4 | the end |
| 5 | the title |
| 6 | game over |
| 7 | the end of a bonus stretch |

| Effect | When |
|---|---|
| 0, 1 | a shot, no bullets |
| 2 | the bomb ticks |
| 3 | his stick, a trap wakes |
| 4 | his steps |
| 6 | a jump, his head |
| 8, 9, 10 | a crate, an item, a bonus starts |
| 11 | he or an enemy is hit |

The player runs in each interrupt. `src/audio/play.c` describes its data. A note of a tune and an effect use the same three voices in the original. The new game has a chip for each.
