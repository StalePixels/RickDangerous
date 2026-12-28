/* What src/rules/ asks for, on this computer. rules.py sets the inputs. */
#include "rules/rules.h"

uint8_t memory[65536];
uint8_t heard[64], heard_count;

static void note(uint8_t v) { if (heard_count < 64) heard[heard_count++] = v; }
void sound(uint8_t which) { note(which); }
void tune(uint8_t which) { note(which | 0x80); }
int state_size(void) { return sizeof(state_t); }
