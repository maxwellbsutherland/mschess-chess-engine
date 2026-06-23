#ifndef TT_H
#define TT_H

#include "board.h"

#include <stdint.h>

#define TT_SIZE (1 << 22)

typedef enum {
    NODE_EXACT = 0, 
    NODE_UPPER = 1,
    NODE_LOWER = 2 
} TTNode;

typedef struct {
    uint64_t key;   
    uint32_t best_move; 
    int16_t  score;      
    uint8_t  depth;      
    uint8_t  age;     
    TTNode   node;  
} TTEntry;

extern TTEntry tt[TT_SIZE];
extern uint8_t tt_age;

void     tt_clear(void);
void     tt_new_search(void);  
void     tt_store(uint64_t hash, uint32_t best_move, int16_t score,
                  int depth, TTNode node);
TTEntry *tt_probe(uint64_t hash);

#endif
