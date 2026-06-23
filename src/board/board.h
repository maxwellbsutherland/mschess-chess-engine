#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stdio.h>

#define WHITE 0x00
#define BLACK 0x01

#define PAWN   0x00
#define KNIGHT 0x01
#define BISHOP 0x02
#define ROOK   0x03
#define QUEEN  0x04
#define KING   0x05
#define EMPTY  0x06

#define PIECE_COLOR(p) (((p) >> 3) & 0x01)
#define PIECE_TYPE(p)  (((p) >> 0) & 0x07)

#define PIECE(color, type)   \
    (uint8_t)((((color) & 0x01) << 3) | \
              (((type)  & 0x07) << 0))

typedef struct {
    uint8_t pieces[64];

    uint64_t bitboards[2][6];
    uint64_t occupied[2];
    uint64_t all_occupied;

    uint8_t current_color;
    uint8_t castling_rights;
    uint8_t en_passant_target;

    uint8_t  halfmove_clock;
    uint16_t fullmove_number;

    uint64_t zobrist_hash;
} Board;

uint8_t is_square_attacked(const Board *board, uint8_t sq, uint8_t attacker);

static inline uint8_t is_check(Board *board, uint8_t attacker) {
    uint8_t sq = (uint8_t)__builtin_ctzll(board->bitboards[attacker ^ 1][KING]);
    return is_square_attacked(board, sq, attacker);
}

static inline uint8_t is_checkmate(Board *board, uint8_t attacker, uint8_t count) {
    if (count != 0)
        return 0;

    return is_check(board, attacker);
}

static inline uint8_t is_stalemate(Board *board, uint8_t attacker, uint8_t count) {
    if (count != 0)
        return 0;

    return !is_check(board, attacker);
}

void clear_board(Board *board);
void print_board(const Board *board);

#endif