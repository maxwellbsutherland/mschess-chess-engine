#include "tt.h"

#include <string.h>

TTEntry tt[TT_SIZE];
uint8_t tt_age = 0;

void tt_clear(void) {
    memset(tt, 0, sizeof(tt));
    tt_age = 0;
}

void tt_new_search(void) {
    tt_age++;
}

void tt_store(uint64_t hash, uint32_t best_move, int16_t score,
              int depth, TTNode node) {
    TTEntry *entry = &tt[hash & (TT_SIZE - 1)];

    if (entry->key == 0 || entry->age != tt_age || entry->depth <= (uint8_t)depth) {
        entry->key       = hash;
        entry->best_move = best_move;
        entry->score     = score;
        entry->depth     = (uint8_t)depth;
        entry->age       = tt_age;
        entry->node      = node;
    }
}

TTEntry *tt_probe(uint64_t hash) {
    TTEntry *entry = &tt[hash & (TT_SIZE - 1)];
    if (entry->key != hash) return NULL;
    return entry;
}
