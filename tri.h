/* =====================================================================
 *  tri.h - the "Tri Ultime" challenge (header file)
 *
 *  Sorting an array with as few swaps as possible. A header file lists
 *  what other files (like main.c) are allowed to use.
 * ===================================================================== */
#ifndef TRI_H
#define TRI_H

#include "scores.h"

/* Runs the whole challenge: the player plays, then the bonus is suggested.
 * [POINTEUR] 'ranking' points to the ranking list (to add the points). */
void run_tri_ultime(Player **ranking, const char *player_name);

#endif
