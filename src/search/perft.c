#include "perft.h"
#include "movegen.h"
#include "move.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <time.h>

uint64_t perft(Board *board, int depth, double *timer) {
#ifdef _WIN32
    LARGE_INTEGER freq, start, end;
    if (timer) { QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&start); }
#else
    struct timespec start, end;
    if (timer) clock_gettime(CLOCK_MONOTONIC, &start);
#endif

    if (depth == 0)
        return 1ULL;

    uint32_t moves[MAX_MOVES];
    uint8_t c = generate_legal_moves(board, moves);

    if (depth == 1)
        return c;

    uint64_t nodes = 0ULL;
    for (int i = 0; i < c; i++) {
        Undo undo = {0};
        make_move(board, moves[i], &undo);
        nodes += perft(board, depth - 1, NULL);
        undo_move(board, &undo);
    }

#ifdef _WIN32
    if (timer) { QueryPerformanceCounter(&end); *timer = (double)(end.QuadPart - start.QuadPart) / freq.QuadPart; }
#else
    if (timer) { clock_gettime(CLOCK_MONOTONIC, &end); *timer = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9; }
#endif

    return nodes;
}