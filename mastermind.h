/* =====================================================================
 *  mastermind.h - the "Mastermind Algorithmique" challenge (header)
 *
 *  A header file lists what other files (like main.c) are allowed to use.
 * ===================================================================== */
#ifndef MASTERMIND_H
#define MASTERMIND_H

#include "scores.h"

#define CODE_LEN 4          /* digits in the secret code */
#define MAX_TRIES 10

/* [STRUCT] + [PILE]
 * One node = one guess. The guesses are kept in a STACK (pile):
 * 'top' always points to the most recent guess; 'next' is a [POINTEUR]
 * to the guess below it. */
typedef struct Guess {
    int digits[CODE_LEN];
    int well_placed;            /* right digit, right position */
    int misplaced;              /* right digit, wrong position */
    struct Guess *next;         /* [POINTEUR] the guess below in the stack */
} Guess;

void run_mastermind(Player **ranking, const char *player_name);

#endif
