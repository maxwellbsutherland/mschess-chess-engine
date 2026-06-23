#include "board.h"
#include "bitboard.h"
#include "masks.h"
#include "magic.h"

#include <stdio.h>
#include <string.h>

void clear_board(Board *board) {
    if (!board) return;

    memset(board, 0, sizeof(*board));

    for (int i = 0; i < 64; i++) {
        board->pieces[i] = EMPTY;
    }

    board->current_color = WHITE;
    board->en_passant_target = NA;
    board->fullmove_number = 1;
}

void print_board(const Board *board)
{
    for (int i = 63; i >= 0; i--) {
        if (i % 8 == 7)
            printf("%d   ", i / 8 + 1);

        uint8_t piece = board->pieces[i];

        uint8_t color = PIECE_COLOR(piece);
        uint8_t type  = PIECE_TYPE(piece);

        char c = '?';

        switch (type) {
            case PAWN:   c = 'P'; break;
            case KNIGHT: c = 'N'; break;
            case BISHOP: c = 'B'; break;
            case ROOK:   c = 'R'; break;
            case QUEEN:  c = 'Q'; break;
            case KING:   c = 'K'; break;
            default:     c = '.'; break;
        }

        if (color == BLACK)
            c += 32;

        printf("%c ", c);

        if (i % 8 == 0)
            printf("\n");
    }

    printf("\n    a b c d e f g h\n");
}

uint8_t is_square_attacked(const Board *board, uint8_t sq, uint8_t attacker) {
    if (!board) return 0;

    const uint64_t occupied = board->all_occupied;

    // Pawn
    if (pawn_masks[attacker ^ 1][sq] & board->bitboards[attacker][PAWN])
        return 1;

    // Knight
    if (knight_masks[sq] & board->bitboards[attacker][KNIGHT])
        return 1;

    // King
    if (king_masks[sq] & board->bitboards[attacker][KING])
        return 1;
    
    // Bishop & Queen
    const Magic *bmagic = &bishop_magics[sq];
    uint64_t battacks = get_magic_bitboard(bmagic, occupied);

    if (battacks & (
        board->bitboards[attacker][BISHOP] |
        board->bitboards[attacker][QUEEN]
    )) return 1;

    // Rook & Queen
    const Magic *rmagic = &rook_magics[sq];
    uint64_t rattacks = get_magic_bitboard(rmagic, occupied);

    if (rattacks & (
        board->bitboards[attacker][ROOK] |
        board->bitboards[attacker][QUEEN]
    ))return 1;

    return 0;
}