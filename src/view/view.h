/* Shared by the files of the view only. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"

/* map.c */
void map_all(uint8_t dark, uint8_t with_panel);
void map_pass(void);
void map_scroll(void);
void map_over(void);
void show_map(void);                /* puts the picture that shows in `show` */

/* start.c */
void view_start(void);
void palette_set(uint8_t dark);

/* things.c */
void things_new(void);              /* no thing comes from another place */
void things_none(void);
void things_show(void);
void things_slide(uint8_t down);

/* row.asm: row_count tiles from row_from to the window WIN1 of Layer 2. */
extern const uint8_t *row_from;
extern uint8_t *row_to;
extern uint8_t row_count;
extern uint8_t row_page;            /* the first page of the tiles */
void row_draw(void);

#endif
