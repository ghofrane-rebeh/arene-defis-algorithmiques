/* =====================================================================
 *  compte.h - the "Le Compte est Bon" challenge (header file)
 *
 *  A header file lists what other files (like main.c) are allowed to use.
 * ===================================================================== */
#ifndef COMPTE_H
#define COMPTE_H

#include "scores.h"

/* [STRUCT] + [LISTE CHAINEE]
 * One node = one operation, e.g. 25 * 5 = 125.
 * 'next' is a POINTER to the following node: that is what links the
 * nodes together into a linked list (NULL = last node). */
typedef struct Operation {
    int a;                      /* first number */
    char op;                    /* '+', '-', '*' or '/' */
    int b;                      /* second number */
    int result;                 /* a op b */
    struct Operation *next;     /* [POINTEUR] next step (NULL = last) */
} Operation;

/* Automatic solver (used for hints and to make sure a puzzle is possible).
 * Returns 1 if a solution exists; the steps are stored in *solution. */
int solve(const int *nums, int count, int target, Operation **solution);

void show_solution(const Operation *solution);
void free_solution(Operation **solution);

/* The game: the PLAYER types the operations, the program checks them.
 * On success, the score is added to the ranking. */
void run_compte_est_bon(Player **ranking, const char *player_name);

#endif
