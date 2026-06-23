#ifndef FEN_H
#define FEN_H

#include "board.h"

#define STANDARD_INITIAL_POSITION \
    ("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")

int load_fen(Board *board, const char *fen);

#endif