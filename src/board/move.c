#include "move.h"
#include "bitboard.h"
#include "zobrist.h"

#include <assert.h>

// ─────────────────────────────────────────────
//  Board mutation helpers
// ─────────────────────────────────────────────

static inline void pop_piece(Board *board, uint8_t piece, uint8_t sq) {
    assert(piece != EMPTY);

    const uint8_t color = PIECE_COLOR(piece);
    const uint8_t type  = PIECE_TYPE(piece);

    board->zobrist_hash ^= zobrist.piece_keys[color][type][sq];

    POP_BIT(board->bitboards[color][type], sq);
    POP_BIT(board->occupied[color], sq);

    board->pieces[sq] = EMPTY;
    board->all_occupied = board->occupied[WHITE] | board->occupied[BLACK];
}

static inline void set_piece(Board *board, uint8_t piece, uint8_t sq) {
    const uint8_t color = PIECE_COLOR(piece);
    const uint8_t type  = PIECE_TYPE(piece);

    board->zobrist_hash ^= zobrist.piece_keys[color][type][sq];

    SET_BIT(board->bitboards[color][type], sq);
    SET_BIT(board->occupied[color], sq);

    board->pieces[sq] = piece;
    board->all_occupied = board->occupied[WHITE] | board->occupied[BLACK];
}

static inline void move_piece(Board *board, uint8_t piece, uint8_t from, uint8_t to) {
    pop_piece(board, piece, from);
    set_piece(board, piece, to);
}

static inline int is_promotion(uint8_t flags) {
    return flags >= KNIGHT_PROMOTION;
}

static inline int is_capture(uint8_t flags) {
    return flags == CAPTURE              ||
           flags == QUEEN_PROMO_CAPTURE  ||
           flags == ROOK_PROMO_CAPTURE   ||
           flags == BISHOP_PROMO_CAPTURE ||
           flags == KNIGHT_PROMO_CAPTURE;
}

static inline int is_ep(uint8_t flags) {
    return flags == EP_CAPTURE;
}

static const uint8_t PROMO_TYPE[8] = {
    KNIGHT, BISHOP, ROOK, QUEEN,
    KNIGHT, BISHOP, ROOK, QUEEN,
};

void make_move(Board *board, uint32_t move, Undo *undo) {
    const uint8_t from  = MOVE_FROM(move);
    const uint8_t to    = MOVE_TO(move);
    const uint8_t flags = MOVE_FLAGS(move);

    const uint8_t piece = board->pieces[from];
    const uint8_t color = PIECE_COLOR(piece);

    undo->move          = move;
    undo->capture       = EMPTY;
    undo->castle_rights = board->castling_rights;
    undo->en_passant    = board->en_passant_target;
    undo->halfmove      = board->halfmove_clock;
    undo->zobrist_hash  = board->zobrist_hash;

    board->en_passant_target = NA;

    if (is_ep(flags)) {
        const uint8_t cap_sq = (color == WHITE) ? (to - 8) : (to + 8);
        undo->capture = board->pieces[cap_sq];
        pop_piece(board, undo->capture, cap_sq);
    } else if (is_capture(flags)) {
        undo->capture = board->pieces[to];
        pop_piece(board, undo->capture, to);
    }

    move_piece(board, piece, from, to);

    if (is_promotion(flags)) {
        pop_piece(board, piece, to);
        set_piece(board, PIECE(color, PROMO_TYPE[flags - KNIGHT_PROMOTION]), to);
    }

    if (flags == KING_CASTLE) {
        move_piece(board, PIECE(color, ROOK),
            (color == WHITE) ? h1 : h8,
            (color == WHITE) ? f1 : f8);
    } else if (flags == QUEEN_CASTLE) {
        move_piece(board, PIECE(color, ROOK),
            (color == WHITE) ? a1 : a8,
            (color == WHITE) ? d1 : d8);
    }

    if (board->en_passant_target != NA) {
        board->zobrist_hash ^= zobrist.en_passant_keys[FILE(board->en_passant_target)];
    }

    if (flags == DOUBLE_PAWN_PUSH) {
        board->en_passant_target = (color == WHITE) ? (to - 8) : (to + 8);
        board->zobrist_hash ^= zobrist.en_passant_keys[FILE(board->en_passant_target)];
    } else {
        board->en_passant_target = NA;
    }

    switch (from) {
        case e1: board->castling_rights &= ~(0x01 | 0x02); break;
        case e8: board->castling_rights &= ~(0x04 | 0x08); break;
        case h1: board->castling_rights &= ~0x01;          break;
        case a1: board->castling_rights &= ~0x02;          break;
        case h8: board->castling_rights &= ~0x04;          break;
        case a8: board->castling_rights &= ~0x08;          break;
    }

    switch (to) {
        case h1: board->castling_rights &= ~0x01; break;
        case a1: board->castling_rights &= ~0x02; break;
        case h8: board->castling_rights &= ~0x04; break;
        case a8: board->castling_rights &= ~0x08; break;
    }

    board->halfmove_clock = (PIECE_TYPE(piece) == PAWN || undo->capture != EMPTY)
        ? 0
        : board->halfmove_clock + 1;

    if (color == BLACK) board->fullmove_number++;

    board->zobrist_hash ^= zobrist.side_key;
    board->current_color ^= 1;
}

void undo_move(Board *board, Undo *undo) {
    const uint32_t move  = undo->move;
    const uint8_t  from  = MOVE_FROM(move);
    const uint8_t  to    = MOVE_TO(move);
    const uint8_t  flags = MOVE_FLAGS(move);

    board->current_color ^= 1;

    const uint8_t color = board->current_color;

    board->castling_rights   = undo->castle_rights;
    board->en_passant_target = undo->en_passant;
    board->halfmove_clock    = undo->halfmove;
    board->zobrist_hash      = undo->zobrist_hash;

    if (color == BLACK) board->fullmove_number--;

    uint8_t piece = board->pieces[to];

    if (is_promotion(flags)) {
        pop_piece(board, piece, to);
        piece = PIECE(color, PAWN);
        set_piece(board, piece, to);
    }

    move_piece(board, piece, to, from);

    if (undo->capture != EMPTY) {
        if (is_ep(flags)) {
            const uint8_t cap_sq = (color == WHITE) ? (to - 8) : (to + 8);
            set_piece(board, undo->capture, cap_sq);
        } else {
            set_piece(board, undo->capture, to);
        }
    }

    if (flags == KING_CASTLE) {
        move_piece(board, PIECE(color, ROOK),
            (color == WHITE) ? f1 : f8,
            (color == WHITE) ? h1 : h8);
    } else if (flags == QUEEN_CASTLE) {
        move_piece(board, PIECE(color, ROOK),
            (color == WHITE) ? d1 : d8,
            (color == WHITE) ? a1 : a8);
    }
}