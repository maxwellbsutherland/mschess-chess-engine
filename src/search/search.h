#ifndef SEARCH_H
#define SEARCH_H

#include "board.h"
#include "tt.h"
#include <stdint.h>

extern volatile int search_stop;

int search(Board *board, int depth, int alloc_ms, uint32_t *best_move);

#endif
