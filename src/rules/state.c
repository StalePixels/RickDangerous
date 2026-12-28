#include "rules.h"

state_t st;
uint8_t cells[ROWS * COLS];
uint8_t cell_flags[256];
uint8_t done[46];
uint8_t flag_runs[32];
uint8_t rules_keys, rules_event;
