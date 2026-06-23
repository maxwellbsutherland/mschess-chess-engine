#ifndef MASKS_H
#define MASKS_H

#include <stdint.h>

extern const uint64_t pawn_masks[2][64];
extern const uint64_t knight_masks[64];
extern const uint64_t bishop_masks[64];
extern const uint64_t rook_masks[64];
extern const uint64_t king_masks[64];

extern const uint64_t bishop_magic_masks[64][512];
extern const uint64_t rook_magic_masks[64][4096];

#endif