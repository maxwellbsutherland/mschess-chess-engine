#ifndef ZOBRIST_H
#define ZOBRIST_H

#include "board.h"

#include <stdint.h>

typedef struct {
    uint64_t piece_keys[2][6][64];
    uint64_t side_key;
    uint64_t castling_keys[4];
    uint64_t en_passant_keys[8];
} Zobrist;

extern Zobrist zobrist;

void initialize_zobrist(void);

uint64_t hash_zobrist(const Board *board);

#endif