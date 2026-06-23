#ifndef MAGIC_H
#define MAGIC_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    const uint64_t *ptr;
    uint64_t mask;
    uint64_t magic;
    uint8_t shift;
} Magic;

extern const uint64_t bishop_magic_values[64];
extern const uint64_t rook_magic_values[64];

extern Magic bishop_magics[64];
extern Magic rook_magics[64];

static inline size_t get_magic_index(const Magic *magic, uint64_t occupied) {
    return (size_t)(((occupied & magic->mask) * magic->magic) >> magic->shift);
}

static inline uint64_t get_magic_bitboard(const Magic *magic, uint64_t occupied) {
    return magic->ptr[get_magic_index(magic, occupied)];
}

void initialize_bishop_magics(void);
void initialize_rook_magics(void);

#endif