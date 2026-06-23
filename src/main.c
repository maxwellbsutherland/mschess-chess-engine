#include "board.h"
#include "fen.h"
#include "move.h"
#include "movegen.h"
#include "zobrist.h"
#include "magic.h"
#include "search.h"
#include "eval.h"
#include "uci.h"

#include <stdio.h>
#include <string.h>

#define MAX_LINE   4096
#define MAX_TOKENS   64

static void tokenize(char *line, char *tokens[], unsigned int *count) {
    *count = 0;
    line[strcspn(line, "\r\n")] = '\0';
    char *tok = strtok(line, " ");
    while (tok && *count < MAX_TOKENS) {
        tokens[(*count)++] = tok;
        tok = strtok(NULL, " ");
    }
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);

    Board board = {0};

    initialize_bishop_magics();
    initialize_rook_magics();
    initialize_zobrist();
    initialize_evaluation();

    load_fen(&board, STANDARD_INITIAL_POSITION);

    char line[MAX_LINE];

    while (fgets(line, sizeof(line), stdin)) {
        char *tokens[MAX_TOKENS];
        unsigned int count = 0;

        tokenize(line, tokens, &count);
        if (count == 0) continue;

        const char *cmd = tokens[0];

        if      (strcmp(cmd, "quit")       == 0) { break; }
        else if (strcmp(cmd, "uci")        == 0) { handle_uci();                           }
        else if (strcmp(cmd, "ucinewgame") == 0) { handle_ucinewgame(&board);              }
        else if (strcmp(cmd, "isready")    == 0) { handle_isready();                       }
        else if (strcmp(cmd, "setoption")  == 0) { /* TODO */                              }
        else if (strcmp(cmd, "position")   == 0) { handle_position(&board, tokens, count); }
        else if (strcmp(cmd, "go")         == 0) { handle_go(&board, tokens, count);       }
        else if (strcmp(cmd, "stop")       == 0) { search_stop = 1;                        }
        else if (strcmp(cmd, "ponderhit")  == 0) { /* TODO */                              }
        else if (strcmp(cmd, "d")          == 0) { handle_d(&board);                       }
        else if (strcmp(cmd, "flip")       == 0) { handle_flip(&board);                    }
        else if (strcmp(cmd, "perft")      == 0) { handle_perft(&board, tokens, count);    }
        else if (strcmp(cmd, "help")       == 0) {
            printf("Commands: uci ucinewgame isready position go stop quit d flip\n");
            fflush(stdout);
        }
    }

    return 0;
}
