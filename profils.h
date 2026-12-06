/* profils.h - player profiles (statistics), stored in a binary search tree */
#ifndef PROFILS_H
#define PROFILS_H

#include "scores.h"

#define NB_GAMES 4
enum { GAME_COMPTE, GAME_MASTERMIND, GAME_ROBOTS, GAME_TRI };

/* One node of the tree = the profile of one player.
 * The tree is ordered by NAME: smaller names go left, bigger names go right. */
typedef struct Profile {
    char name[NAME_MAX_LEN];
    int wins[NB_GAMES];             /* challenges won, per game */
    int best[NB_GAMES];             /* best score, per game */
    struct Profile *left;
    struct Profile *right;
} Profile;

/* Total points of a player in the ranking list (0 if he is not in it). */
int player_total(const Player *ranking, const char *name);

/* Record a win. Nothing happens if points <= 0 (the game was not won). */
void record_result(Profile **root, const char *name, int game, int points);

void show_profile(const Profile *root, const char *name);
void list_profiles(const Profile *root);
void profiles_menu(const Profile *root, const char *player_name);

void save_profiles(const Profile *root, const char *filename);
void load_profiles(Profile **root, const char *filename);
void free_profiles(Profile **root);

#endif
