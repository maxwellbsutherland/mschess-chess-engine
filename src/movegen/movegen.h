#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"

#include <stdint.h>

#define MAX_MOVES 218u

uint8_t generate_legal_moves(Board *board, uint32_t moves[]);

#endif