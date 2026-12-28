# The pictures

Every picture is the original's, with colours of our own over it. The programs here paint. They read the shapes from `original/`, and have none of them. Git has what they make: the masks and the palettes. `art/` has the finished pictures, which git ignores.

You need Pillow. Run from the folder of the game:

```
sh tools/art/all.sh
```

| Program | What it makes |
|---|---|
| `tiles.py` | the two sets of 256 tiles, and a palette for each of the four levels |
| `cast.py` | the 56 pictures of things: `data/cast.bin` has the masks, `src/view/tables.c` the colours |
| `text.py` | the letters, and the colours of the words |
| `scene.py` | to look at: maps with the painted tiles, in `build/art/scene.png` |
| `cast_sheet.py` | to look at: the cast beside the original, in `build/art/cast.png` |

A colour is three digits from 0 to 7: red, green, blue.

## Tiles

A tile has two materials, one for the set pixels and one for the rest. `materials` chooses them from the flags of the tile (ladder, spikes, solid, in front) and from its original colours. A material is a ramp of 8 colours. Light comes from above and from the left, so an edge that faces it gets a lighter step. At the edge of a tile, the program looks at the tile that is beside it most often in the maps.

Two levels share a set of tiles, with other colours for the same indexes. Use 0 to 127 only. The game adds 128 to a tile that hides the things. 104 to 118 are the panel, and 126 and 127 the words at the end of a game. They are the same in every level.

## The cast

Each picture has up to 15 colours of one group, for a 4-bit sprite. `SPEC` gives the areas of a picture and the material of each. A later area goes over an earlier one.
