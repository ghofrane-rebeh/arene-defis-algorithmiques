/* =====================================================================
 *  robots.h - the "Course de Robots" challenge (header file)
 *
 *  Shortest path in a maze. A header file lists what other files
 *  (like main.c) are allowed to use.
 * ===================================================================== */
#ifndef ROBOTS_H
#define ROBOTS_H

#include "scores.h"

/* Runs the whole challenge: the player plays, then the bonus is suggested.
 * [POINTEUR] 'ranking' points to the ranking list (to add the points). */
void run_course_robots(Player **ranking, const char *player_name);

#endif
