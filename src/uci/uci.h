#ifndef UCI_H
#define UCI_H

// Universal Chess Interface
// https://en.wikipedia.org/wiki/Universal_Chess_Interface

#include "board.h"
#include <stdint.h>

void handle_uci(void);
void handle_ucinewgame(Board *board);
void handle_isready(void);
void handle_position(Board *board, char *tokens[], unsigned int count);
void handle_go(Board *board, char *tokens[], unsigned int count);
void handle_d(const Board *board);
void handle_flip(Board *board);
void handle_perft(Board *board, char *tokens[], unsigned int count);

void move_to_uci(uint32_t move, char out[6]);
uint32_t uci_to_move(Board *board, const char *uci_str);

#endif
