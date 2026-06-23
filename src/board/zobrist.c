#include "zobrist.h"
#include "bitboard.h"

Zobrist zobrist;

static uint64_t xo_state[4];

static inline uint64_t rotl(const uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

void seed_rng(uint64_t seed) {
    uint64_t z = seed;
    for (int i = 0; i < 4; i++) {
        z += 0x9E3779B97F4A7C15ULL;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        xo_state[i] = z ^ (z >> 31);
    }
}

static inline uint64_t randint64(void) {
    const uint64_t result = rotl(xo_state[0] + xo_state[3], 23) + xo_state[0];
    const uint64_t t = xo_state[1] << 17;

    xo_state[2] ^= xo_state[0];
    xo_state[3] ^= xo_state[1];
    xo_state[1] ^= xo_state[2];
    xo_state[0] ^= xo_state[3];
    xo_state[2] ^= t;
    xo_state[3] = rotl(xo_state[3], 45);

    return result;
}

void initialize_zobrist(void) {
    uint64_t seed = 1070372ULL;
    seed_rng(seed);

    for (int c = 0; c < 2; c++)
        for (int p = 0; p < 6; p++)
            for (int s = 0; s < 64; s++)
                zobrist.piece_keys[c][p][s] = randint64();

    zobrist.side_key = randint64();

    for (int i = 0; i < 4; i++)
        zobrist.castling_keys[i]   = randint64();
    for (int i = 0; i < 8; i++)
        zobrist.en_passant_keys[i] = randint64();
}

uint64_t hash_zobrist(const Board *board) {
    uint64_t hash = 0ULL;

    for (int i = 0; i < 64; i++) {
        uint8_t piece = board->pieces[i];
        if (piece == EMPTY) continue;

        uint8_t type  = PIECE_TYPE(piece);
        uint8_t color = PIECE_COLOR(piece);
        hash ^= zobrist.piece_keys[color][type][i];
    }

    if (board->current_color == BLACK)
        hash ^= zobrist.side_key;

    for (int i = 0; i < 4; i++) {
        if ((board->castling_rights >> i) & 1)
            hash ^= zobrist.castling_keys[i];
    }

    if (board->en_passant_target != NA)
        hash ^= zobrist.en_passant_keys[board->en_passant_target % 8];

    return hash;
}