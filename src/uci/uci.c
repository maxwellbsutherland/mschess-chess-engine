#include "uci.h"
#include "board.h"
#include "fen.h"
#include "move.h"
#include "movegen.h"
#include "search.h"
#include "bitboard.h"
#include "perft.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void move_to_uci(uint32_t move, char out[6]) {
    uint8_t from  = MOVE_FROM(move);
    uint8_t to    = MOVE_TO(move);
    uint8_t flags = MOVE_FLAGS(move);

    out[0] = (char)('a' + FILE(from));
    out[1] = (char)('1' + RANK(from));
    out[2] = (char)('a' + FILE(to));
    out[3] = (char)('1' + RANK(to));
    out[4] = '\0';
    out[5] = '\0';

    switch (flags) {
        case KNIGHT_PROMOTION:
        case KNIGHT_PROMO_CAPTURE: out[4] = 'n'; out[5] = '\0'; break;
        case BISHOP_PROMOTION:
        case BISHOP_PROMO_CAPTURE: out[4] = 'b'; out[5] = '\0'; break;
        case ROOK_PROMOTION:
        case ROOK_PROMO_CAPTURE:   out[4] = 'r'; out[5] = '\0'; break;
        case QUEEN_PROMOTION:
        case QUEEN_PROMO_CAPTURE:  out[4] = 'q'; out[5] = '\0'; break;
        default: break;
    }
}

uint32_t uci_to_move(Board *board, const char *s) {
    if (!s || strlen(s) < 4) return 0;

    int from_file = s[0] - 'a';
    int from_rank = s[1] - '1';
    int to_file   = s[2] - 'a';
    int to_rank   = s[3] - '1';

    if (from_file < 0 || from_file > 7) return 0;
    if (from_rank < 0 || from_rank > 7) return 0;
    if (to_file   < 0 || to_file   > 7) return 0;
    if (to_rank   < 0 || to_rank   > 7) return 0;

    uint8_t from = (uint8_t)INDEX(from_file, from_rank);
    uint8_t to   = (uint8_t)INDEX(to_file,   to_rank);

    char promo = s[4];

    uint32_t moves[MAX_MOVES];
    uint8_t  count = generate_legal_moves(board, moves);

    for (uint8_t i = 0; i < count; i++) {
        uint32_t m     = moves[i];
        uint8_t  flags = MOVE_FLAGS(m);

        if (MOVE_FROM(m) != from) continue;
        if (MOVE_TO(m)   != to)   continue;

        if (promo) {
            switch (flags) {
                case KNIGHT_PROMOTION:
                case KNIGHT_PROMO_CAPTURE: if (promo != 'n') continue; break;
                case BISHOP_PROMOTION:
                case BISHOP_PROMO_CAPTURE: if (promo != 'b') continue; break;
                case ROOK_PROMOTION:
                case ROOK_PROMO_CAPTURE:   if (promo != 'r') continue; break;
                case QUEEN_PROMOTION:
                case QUEEN_PROMO_CAPTURE:  if (promo != 'q') continue; break;
                default: continue;
            }
        }

        return m;
    }

    return 0;
}

void handle_uci(void) {
    printf("id name MSChess\n");
    printf("id author Maxwell Sutherland\n");
    printf("uciok\n");
    fflush(stdout);
}

void handle_ucinewgame(Board *board) {
    clear_board(board);
    load_fen(board, STANDARD_INITIAL_POSITION);
    tt_clear();
}

void handle_isready(void) {
    printf("readyok\n");
    fflush(stdout);
}

void handle_position(Board *board, char *tokens[], unsigned int count) {
    if (count < 2) return;

    unsigned int idx = 1;

    if (strcmp(tokens[idx], "startpos") == 0) {
        load_fen(board, STANDARD_INITIAL_POSITION);
        idx++;
    } else if (strcmp(tokens[idx], "fen") == 0) {
        idx++;

        char fen_buf[128] = {0};
        unsigned int fen_parts = 0;

        while (idx < count && fen_parts < 6 &&
               strcmp(tokens[idx], "moves") != 0) {
            if (fen_parts > 0) strncat(fen_buf, " ", sizeof(fen_buf) - strlen(fen_buf) - 1);
            strncat(fen_buf, tokens[idx], sizeof(fen_buf) - strlen(fen_buf) - 1);
            idx++;
            fen_parts++;
        }

        if (load_fen(board, fen_buf) != 0) return;
    } else {
        return;
    }

    if (idx < count && strcmp(tokens[idx], "moves") == 0) {
        idx++;
        while (idx < count) {
            uint32_t m = uci_to_move(board, tokens[idx]);
            if (m == 0) break;
            Undo undo = {0};
            make_move(board, m, &undo);
            idx++;
        }
    }
}

void handle_go(Board *board, char *tokens[], unsigned int count) {
    int max_depth = 64;
    int movetime  = 0;
    int wtime     = 0;
    int btime     = 0;
    int movestogo = 30;
    int infinite  = 0;

    for (unsigned int i = 1; i + 1 < count; i++) {
        if      (strcmp(tokens[i], "depth")     == 0) { max_depth = atoi(tokens[i+1]); i++; }
        else if (strcmp(tokens[i], "movetime")  == 0) { movetime  = atoi(tokens[i+1]); i++; }
        else if (strcmp(tokens[i], "wtime")     == 0) { wtime     = atoi(tokens[i+1]); i++; }
        else if (strcmp(tokens[i], "btime")     == 0) { btime     = atoi(tokens[i+1]); i++; }
        else if (strcmp(tokens[i], "movestogo") == 0) { movestogo = atoi(tokens[i+1]); i++; }
    }
    for (unsigned int i = 1; i < count; i++)
        if (strcmp(tokens[i], "infinite") == 0) infinite = 1;

    int alloc_ms = 0;
    if (!infinite) {
        if (movetime > 0) {
            alloc_ms = movetime - 50;
            if (alloc_ms < 10) alloc_ms = 10;
        } else {
            int my_time = (board->current_color == WHITE) ? wtime : btime;
            if (my_time > 0) {
                alloc_ms = my_time / (movestogo > 0 ? movestogo : 30);
                if (alloc_ms < 50)    alloc_ms = 50;
                if (alloc_ms > 5000)  alloc_ms = 5000;
            }
        }
    }

    uint32_t best_move  = 0;
    search_stop         = 0;

    for (int d = 1; d <= max_depth; d++) {
        uint32_t candidate = 0;
        int score = search(board, d, alloc_ms, &candidate);

        if (search_stop) break;

        if (candidate != 0) best_move = candidate;

        char uci_str[6];
        move_to_uci(best_move, uci_str);
        printf("info depth %d score cp %d pv %s\n", d, score, uci_str);
        fflush(stdout);
    }

    char uci_str[6];
    if (best_move == 0)
        printf("bestmove 0000\n");
    else {
        move_to_uci(best_move, uci_str);
        printf("bestmove %s\n", uci_str);
    }
    fflush(stdout);
}

void handle_d(const Board *board) {
    print_board(board);
    fflush(stdout);
}

void handle_flip(Board *board) {
    board->current_color ^= 1;
}

void handle_perft(Board *board, char *tokens[], unsigned int count) {
    if (count < 2) return;

    int depth = atoi(tokens[1]);
    double timer = 0.0;
    uint64_t nodes = perft(board, depth, &timer);

    printf("Perft %lli, %fs\n", nodes, timer);

    fflush(stdout);
}