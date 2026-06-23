#ifndef MOVE_H
#define MOVE_H

#include "board.h"

#include <stdint.h>

#define QUIET                0x0
#define DOUBLE_PAWN_PUSH     0x1
#define KING_CASTLE          0x2
#define QUEEN_CASTLE         0x3
#define CAPTURE              0x4
#define EP_CAPTURE           0x5
#define KNIGHT_PROMOTION     0x8
#define BISHOP_PROMOTION     0x9
#define ROOK_PROMOTION       0xA
#define QUEEN_PROMOTION      0xB
#define KNIGHT_PROMO_CAPTURE 0xC
#define BISHOP_PROMO_CAPTURE 0xD
#define ROOK_PROMO_CAPTURE   0xE
#define QUEEN_PROMO_CAPTURE  0xF

#define MOVE_TO(m)    (((m) >> 0)  & 0x3F)
#define MOVE_FROM(m)  (((m) >> 6)  & 0x3F)
#define MOVE_FLAGS(m) (((m) >> 12) & 0x0F)

#define MOVE(from, to, flags)            \
    (uint32_t)((((to)    & 0x3F) << 0) | \
               (((from)  & 0x3F) << 6) | \
               (((flags) & 0x0F) << 12))

typedef struct {
    uint32_t move;

    uint8_t capture;
    uint8_t castle_rights;
    uint8_t en_passant;
    uint8_t halfmove;

    uint64_t zobrist_hash;
} Undo;

void make_move(Board *board, uint32_t move, Undo *undo);
void undo_move(Board *board, Undo *undo);

#endif