#include "fen.h"
#include "bitboard.h"
#include "zobrist.h"

#include <stdint.h>
#include <ctype.h>

static inline const char *skip_spaces(const char *p) {
    while (*p == ' ') p++;
    return p;
}

static inline int fen_piece(char c, uint8_t *color, uint8_t *piece) {
    switch (c) {
        case 'P':
            *color = WHITE;
            *piece = PAWN;
            return 1;

        case 'N':
            *color = WHITE;
            *piece = KNIGHT;
            return 1;

        case 'B':
            *color = WHITE;
            *piece = BISHOP;
            return 1;

        case 'R':
            *color = WHITE;
            *piece = ROOK;
            return 1;

        case 'Q':
            *color = WHITE;
            *piece = QUEEN;
            return 1;

        case 'K':
            *color = WHITE;
            *piece = KING;
            return 1;

        case 'p':
            *color = BLACK;
            *piece = PAWN;
            return 1;

        case 'n':
            *color = BLACK;
            *piece = KNIGHT;
            return 1;

        case 'b':
            *color = BLACK;
            *piece = BISHOP;
            return 1;

        case 'r':
            *color = BLACK;
            *piece = ROOK;
            return 1;

        case 'q':
            *color = BLACK;
            *piece = QUEEN;
            return 1;

        case 'k':
            *color = BLACK;
            *piece = KING;
            return 1;
    }

    return 0;
}

static int parse_ep_square(const char *p, uint8_t *out_sq) {
    if (p[0] == '-') { 
        *out_sq = NA; 
        return 1; 
    }

    char f = p[0], r = p[1];
    if (f < 'a' || f > 'h') return -1;
    if (r < '1' || r > '8') return -1;

    int file = f - 'a';
    int rank = r - '1';
    *out_sq = (uint8_t)INDEX(file, rank);
    return 2;
}

static int parse_int(const char **p, unsigned int *out) {
    const char *s = *p;
    if (!isdigit((unsigned char)*s)) return -1;

    int v = 0;
    while (isdigit((unsigned char)*s)) {
        v = v * 10u + (unsigned int)(*s - '0');
        s++;
    }

    *out = v;
    *p = s;
    return 0;
}

int load_fen(Board *board, const char *fen) {
    if (!board || !fen) return -1;
    clear_board(board);

    int file = 0, rank = 7;

    /* Piece Placement */ {
        while (*fen && *fen != ' ') {
            char c = *fen++;

            if (c == '/') { 
                rank--; 
                file = 0; 
                continue; 
            }

            if (c >= '1' && c <= '8') { 
                file += (c - '0'); 
                continue; 
            }

            uint8_t color, piece;

            if (!fen_piece(c, &color, &piece))
                return -1;

            uint8_t sq = INDEX(file, rank);

            SET_BIT(board->bitboards[color][piece], sq);
            SET_BIT(board->occupied[color], sq);
            SET_BIT(board->all_occupied, sq);

            board->pieces[sq] = PIECE(color, piece);

            file++;
        }
    }

    fen = skip_spaces(fen);

    /* Active Color */ {
        if (*fen != 'w' && *fen != 'b') return -1;
        board->current_color = (*fen == 'w') ? WHITE : BLACK;

        fen++;
    }

    fen = skip_spaces(fen);

    /* Castling Rights */ {
        while (*fen && *fen != ' ') {
            char c = *fen++;
            switch (c) {
                case 'K': board->castling_rights |= 0x01; break;
                case 'Q': board->castling_rights |= 0x02; break;
                case 'k': board->castling_rights |= 0x04; break;
                case 'q': board->castling_rights |= 0x08; break;
            }
        }
    }

    fen = skip_spaces(fen);

    /* En Passant Square */ {
        int n = parse_ep_square(fen, &board->en_passant_target);
        if (n < 0) return -1;
        fen += n;
    }

    fen = skip_spaces(fen);

    /* Halfmove Clock */ {
        unsigned int hm = 0;
        if (parse_int(&fen, &hm) != 0) return -1;
        if (hm > 255u) return -1;
        board->halfmove_clock = (uint8_t)hm;
    }

    fen = skip_spaces(fen);

    /* Fullmove Number */ {
        unsigned int fm = 0;
        if (parse_int(&fen, &fm) != 0) return -1;
        if (fm > 65535u) return -1;
        board->fullmove_number = (uint16_t)fm;
    }

    board->zobrist_hash = hash_zobrist(board);

    return 0;
}