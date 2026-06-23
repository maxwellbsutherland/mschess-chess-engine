#include "search.h"
#include "tt.h"
#include "movegen.h"
#include "move.h"
#include "eval.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define INF              1000000
#define MATE              100000
#define MAX_PLY                64
#define MAX_QUIESCENCE_DEPTH    8

static const int PIECE_VALUE[6] = {
    [PAWN]   = 100,
    [KNIGHT] = 300,
    [BISHOP] = 325,
    [ROOK]   = 500,
    [QUEEN]  = 900,
    [KING]   = 20000,
};

volatile int search_stop = 0;

static uint64_t nodes;
static uint32_t killer_moves[MAX_PLY][2];
static clock_t  search_start;
static int      search_alloc_ms;

static inline int move_score(const Board *board, uint32_t move,
                              uint32_t tt_move, int ply) {
    if (move == tt_move)                      return 20000;
    if (MOVE_FLAGS(move) & CAPTURE) {
        int victim   = PIECE_TYPE(board->pieces[MOVE_TO(move)]);
        int attacker = PIECE_TYPE(board->pieces[MOVE_FROM(move)]);
        return 10000 + PIECE_VALUE[victim] - PIECE_VALUE[attacker];
    }
    if (move == killer_moves[ply][0])         return 9000;
    if (move == killer_moves[ply][1])         return 8000;
    return 0;
}

static inline void sort_moves(const Board *board, uint32_t moves[],
                               uint8_t count, uint32_t tt_move, int ply) {
    for (uint8_t i = 0; i < count; i++) {
        uint8_t best       = i;
        int     best_score = move_score(board, moves[i], tt_move, ply);

        for (uint8_t j = i + 1; j < count; j++) {
            int score = move_score(board, moves[j], tt_move, ply);
            if (score > best_score) { best_score = score; best = j; }
        }

        if (best != i) {
            uint32_t tmp = moves[i];
            moves[i]     = moves[best];
            moves[best]  = tmp;
        }
    }
}

static int quiescence(Board *board, int alpha, int beta, int ply) {
    if (search_stop) return 0;
    nodes++;

    if (ply >= MAX_QUIESCENCE_DEPTH)
        return evaluate(board);

    int stand_pat = evaluate(board);
    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    uint32_t moves[MAX_MOVES];
    uint8_t  count = generate_legal_moves(board, moves);
    sort_moves(board, moves, count, 0, ply);

    for (uint8_t i = 0; i < count; i++) {
        if (!(MOVE_FLAGS(moves[i]) & CAPTURE)) continue;

        Undo undo = {0};
        make_move(board, moves[i], &undo);
        int score = -quiescence(board, -beta, -alpha, ply + 1);
        undo_move(board, &undo);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

static int negamax(Board *board, int depth, int alpha, int beta, int ply) {
    if ((nodes & 4095) == 0 && search_alloc_ms > 0) {
        int elapsed = (int)(((double)(clock() - search_start)) / CLOCKS_PER_SEC * 1000.0);
        if (elapsed >= search_alloc_ms) search_stop = 1;
    }
    if (search_stop) return 0;

    nodes++;

    uint32_t  tt_move = 0;
    TTEntry  *tte     = tt_probe(board->zobrist_hash);

    if (tte) {
        tt_move = tte->best_move;

        if (tte->depth >= (uint8_t)depth) {
            int16_t s = tte->score;
            if (tte->node == NODE_EXACT)                      return s;
            if (tte->node == NODE_LOWER && (int)s >= beta)    return s;
            if (tte->node == NODE_UPPER && (int)s <= alpha)   return s;
        }
    }

    if (depth <= 0)
        return quiescence(board, alpha, beta, 0);

    uint32_t moves[MAX_MOVES];
    uint8_t  count = generate_legal_moves(board, moves);

    if (count == 0)
        return is_check(board, board->current_color) ? -MATE + ply : 0;

    sort_moves(board, moves, count, tt_move, ply);

    int      orig_alpha = alpha;
    uint32_t best_move  = moves[0];
    int      best_score = -INF;

    for (uint8_t i = 0; i < count; i++) {
        Undo undo = {0};
        make_move(board, moves[i], &undo);
        int score = -negamax(board, depth - 1, -beta, -alpha, ply + 1);
        undo_move(board, &undo);

        if (search_stop) return 0;

        if (score > best_score) {
            best_score = score;
            best_move  = moves[i];
        }

        if (score > alpha) alpha = score;

        if (score >= beta) {
            if (!(MOVE_FLAGS(moves[i]) & CAPTURE)) {
                killer_moves[ply][1] = killer_moves[ply][0];
                killer_moves[ply][0] = moves[i];
            }
            break;
        }
    }

    if (!search_stop) {
        TTNode node_type;
        if      (best_score <= orig_alpha) node_type = NODE_UPPER;
        else if (best_score >= beta)       node_type = NODE_LOWER;
        else                               node_type = NODE_EXACT;

        tt_store(board->zobrist_hash, best_move, (int16_t)best_score,
                 depth, node_type);
    }

    return best_score;
}

int search(Board *board, int depth, int alloc_ms, uint32_t *best_move) {
    nodes           = 0;
    search_stop     = 0;
    search_start    = clock();
    search_alloc_ms = alloc_ms;

    tt_new_search();
    memset(killer_moves, 0, sizeof(killer_moves));

    *best_move = 0;

    uint32_t moves[MAX_MOVES];
    uint8_t  count = generate_legal_moves(board, moves);
    if (count == 0) return 0;

    uint32_t tt_hint = 0;
    TTEntry *tte     = tt_probe(board->zobrist_hash);
    if (tte) tt_hint = tte->best_move;

    sort_moves(board, moves, count, tt_hint, 0);

    int alpha      = -INF;
    int best_score = -INF;
    *best_move     = moves[0];

    for (uint8_t i = 0; i < count; i++) {
        Undo undo = {0};
        make_move(board, moves[i], &undo);
        int score = -negamax(board, depth - 1, -INF, -alpha, 1);
        undo_move(board, &undo);

        if (search_stop) break;

        if (score > best_score) {
            best_score = score;
            *best_move = moves[i];
        }
        if (score > alpha) alpha = score;
    }

    if (!search_stop && *best_move != 0)
        tt_store(board->zobrist_hash, *best_move, (int16_t)best_score,
                 depth, NODE_EXACT);

    return best_score;
}
