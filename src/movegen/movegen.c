#include "movegen.h"
#include "masks.h"
#include "move.h"
#include "magic.h"
#include "bitboard.h"

static inline uint32_t capture_or_quiet(uint8_t to, uint64_t enemy) {
    return (BB(to) & enemy) ? CAPTURE : QUIET;
}

static inline void add_move(uint32_t move, uint32_t moves[], uint8_t *count) {
    if (moves) moves[*count] = move;
    (*count)++;
}

static inline void add_promotions(uint8_t from, uint8_t to, uint32_t base,
                                  uint32_t moves[], uint8_t *count) {
    add_move(MOVE(from, to, base | QUEEN_PROMOTION),  moves, count);
    add_move(MOVE(from, to, base | ROOK_PROMOTION),   moves, count);
    add_move(MOVE(from, to, base | BISHOP_PROMOTION), moves, count);
    add_move(MOVE(from, to, base | KNIGHT_PROMOTION), moves, count);
}

static void generate_pawn_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color      = board->current_color;
    const uint64_t enemy      = board->occupied[color ^ 1];
    const uint64_t empty      = ~board->all_occupied;
    const int      push       = (color == WHITE) ? 8 : -8;
    const uint64_t start_rank = (color == WHITE) ? RANK_2 : RANK_7;
    const uint64_t promo_rank = (color == WHITE) ? RANK_8 : RANK_1;

    uint64_t pawns = board->bitboards[color][PAWN];
    while (pawns) {
        const uint8_t from = __builtin_ctzll(pawns);
        pawns &= pawns - 1;

        uint64_t attacks = pawn_masks[color][from] & enemy;
        while (attacks) {
            const uint8_t  to    = __builtin_ctzll(attacks);
            attacks &= attacks - 1;

            if (BB(to) & promo_rank)
                add_promotions(from, to, CAPTURE, moves, count);
            else
                add_move(MOVE(from, to, CAPTURE), moves, count);
        }

        if (board->en_passant_target != NA) {
            const uint8_t ep = board->en_passant_target;
            if (pawn_masks[color][from] & BB(ep))
                add_move(MOVE(from, ep, CAPTURE | EP_CAPTURE), moves, count);
        }

        const uint8_t  to    = (uint8_t)((int)from + push);
        const uint64_t to_bb = BB(to);

        if ((unsigned)to < 64 && (to_bb & empty)) {
            if (to_bb & promo_rank) {
                add_promotions(from, to, 0, moves, count);
            } else {
                add_move(MOVE(from, to, QUIET), moves, count);

                const uint8_t  to2    = (uint8_t)((int)from + 2 * push);
                const uint64_t to2_bb = BB(to2);

                if ((BB(from) & start_rank) && (to2_bb & empty))
                    add_move(MOVE(from, to2, DOUBLE_PAWN_PUSH), moves, count);
            }
        }
    }
}

static void generate_knight_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color = board->current_color;
    const uint64_t own   = board->occupied[color];
    const uint64_t enemy = board->occupied[color ^ 1];

    uint64_t knights = board->bitboards[color][KNIGHT];
    while (knights) {
        const uint8_t from = __builtin_ctzll(knights);
        knights &= knights - 1;

        uint64_t attacks = knight_masks[from] & ~own;
        while (attacks) {
            const uint8_t to = __builtin_ctzll(attacks);
            attacks &= attacks - 1;
            add_move(MOVE(from, to, capture_or_quiet(to, enemy)), moves, count);
        }
    }
}

static void generate_bishop_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color = board->current_color;
    const uint64_t own   = board->occupied[color];
    const uint64_t enemy = board->occupied[color ^ 1];
    const uint64_t all   = board->all_occupied;

    uint64_t bishops = board->bitboards[color][BISHOP];
    while (bishops) {
        const uint8_t from = __builtin_ctzll(bishops);
        bishops &= bishops - 1;

        uint64_t attacks = get_magic_bitboard(&bishop_magics[from], all) & ~own;
        while (attacks) {
            const uint8_t to = __builtin_ctzll(attacks);
            attacks &= attacks - 1;
            add_move(MOVE(from, to, capture_or_quiet(to, enemy)), moves, count);
        }
    }
}

static void generate_rook_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color = board->current_color;
    const uint64_t own   = board->occupied[color];
    const uint64_t enemy = board->occupied[color ^ 1];
    const uint64_t all   = board->all_occupied;

    uint64_t rooks = board->bitboards[color][ROOK];
    while (rooks) {
        const uint8_t from = __builtin_ctzll(rooks);
        rooks &= rooks - 1;

        uint64_t attacks = get_magic_bitboard(&rook_magics[from], all) & ~own;
        while (attacks) {
            const uint8_t to = __builtin_ctzll(attacks);
            attacks &= attacks - 1;
            add_move(MOVE(from, to, capture_or_quiet(to, enemy)), moves, count);
        }
    }
}

static void generate_queen_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color = board->current_color;
    const uint64_t own   = board->occupied[color];
    const uint64_t enemy = board->occupied[color ^ 1];
    const uint64_t all   = board->all_occupied;

    uint64_t queens = board->bitboards[color][QUEEN];
    while (queens) {
        const uint8_t from = __builtin_ctzll(queens);
        queens &= queens - 1;

        uint64_t attacks = (get_magic_bitboard(&bishop_magics[from], all) |
                            get_magic_bitboard(&rook_magics[from],   all)) & ~own;
        while (attacks) {
            const uint8_t to = __builtin_ctzll(attacks);
            attacks &= attacks - 1;
            add_move(MOVE(from, to, capture_or_quiet(to, enemy)), moves, count);
        }
    }
}

static void generate_king_moves(Board *board, uint32_t moves[], uint8_t *count) {
    const uint8_t  color   = board->current_color;
    const uint64_t own     = board->occupied[color];
    const uint64_t enemy   = board->occupied[color ^ 1];
    const uint8_t  opp     = color ^ 1;
    const uint8_t  rights  = board->castling_rights;
    const uint64_t occ     = board->all_occupied;

    uint64_t kings = board->bitboards[color][KING];
    while (kings) {
        const uint8_t from = __builtin_ctzll(kings);
        kings &= kings - 1;

        uint64_t attacks = king_masks[from] & ~own;
        while (attacks) {
            const uint8_t to = __builtin_ctzll(attacks);
            attacks &= attacks - 1;
            add_move(MOVE(from, to, capture_or_quiet(to, enemy)), moves, count);
        }

        if (is_square_attacked(board, from, opp)) continue;

        if (color == WHITE) {
            if ((rights & 0x1) && !(occ & (BB(f1) | BB(g1))) &&
                !is_square_attacked(board, f1, opp) &&
                !is_square_attacked(board, g1, opp))
                add_move(MOVE(e1, g1, QUIET | KING_CASTLE),  moves, count);

            if ((rights & 0x2) && !(occ & (BB(b1) | BB(c1) | BB(d1))) &&
                !is_square_attacked(board, c1, opp) &&
                !is_square_attacked(board, d1, opp))
                add_move(MOVE(e1, c1, QUIET | QUEEN_CASTLE), moves, count);
        } else {
            if ((rights & 0x4) && !(occ & (BB(f8) | BB(g8))) &&
                !is_square_attacked(board, f8, opp) &&
                !is_square_attacked(board, g8, opp))
                add_move(MOVE(e8, g8, QUIET | KING_CASTLE),  moves, count);

            if ((rights & 0x8) && !(occ & (BB(b8) | BB(c8) | BB(d8))) &&
                !is_square_attacked(board, c8, opp) &&
                !is_square_attacked(board, d8, opp))
                add_move(MOVE(e8, c8, QUIET | QUEEN_CASTLE), moves, count);
        }
    }
}

uint8_t generate_legal_moves(Board *board, uint32_t moves[]) {
    if (!board) return 0;

    uint32_t pseudo[MAX_MOVES];
    uint8_t  pseudo_count = 0;

    generate_pawn_moves(  board, pseudo, &pseudo_count);
    generate_knight_moves(board, pseudo, &pseudo_count);
    generate_bishop_moves(board, pseudo, &pseudo_count);
    generate_rook_moves(  board, pseudo, &pseudo_count);
    generate_queen_moves( board, pseudo, &pseudo_count);
    generate_king_moves(  board, pseudo, &pseudo_count);

    uint8_t count = 0;
    for (int i = 0; i < pseudo_count; i++) {
        Undo undo = {0};
        make_move(board, pseudo[i], &undo);

        if (!is_check(board, board->current_color)) {
            if (moves) moves[count] = pseudo[i];
            count++;
        }

        undo_move(board, &undo);
    }

    return count;
}