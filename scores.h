/* scores.h - the ranking, stored as a sorted linked list */
#ifndef SCORES_H
#define SCORES_H

#define NAME_MAX_LEN 30

/* One node = one player's score + a pointer to the NEXT node. */
typedef struct Player {
    char name[NAME_MAX_LEN];
    int score;
    struct Player *next;      /* NULL means "this is the last one" */
} Player;

/* Add points to a player (created if new). The list stays sorted (highest first).
 * We receive the ADDRESS of the head pointer (Player **) because
 * the head itself may change when the new score is the best one. */
void add_score(Player **head, const char *name, int score);

void show_ranking(const Player *head);      /* shows the top 10 */

/* The ranking is saved in a text file and loaded at the start. */
void save_ranking(const Player *head, const char *filename);
void load_ranking(Player **head, const char *filename);

/* Give all the memory back (every malloc needs a free). */
void free_ranking(Player **head);

#endif
