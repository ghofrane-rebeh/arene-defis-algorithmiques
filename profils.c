#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows */
#endif
#include "profils.h"

#define BOX_WIDTH 46    /* width of the title boxes (same as main.c) */

/* ---------- screen helpers (same as main.c) ---------- */

enum {
    C_NORMAL,   /* plain text         */
    C_TITLE,    /* titles and boxes   -> cyan   */
    C_GOOD,     /* success messages   -> green  */
    C_BAD,      /* errors             -> red    */
    C_INFO,     /* menu numbers       -> yellow */
    C_NUMBER    /* the player's name  -> bright white */
};

static void set_color(int color)
{
    fflush(stdout);
#ifdef _WIN32
    WORD attr = 7;
    switch (color) {
        case C_TITLE:  attr = 11; break;
        case C_GOOD:   attr = 10; break;
        case C_BAD:    attr = 12; break;
        case C_INFO:   attr = 14; break;
        case C_NUMBER: attr = 15; break;
    }
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
#else
    const char *code = "\033[0m";
    switch (color) {
        case C_TITLE:  code = "\033[96m"; break;
        case C_GOOD:   code = "\033[92m"; break;
        case C_BAD:    code = "\033[91m"; break;
        case C_INFO:   code = "\033[93m"; break;
        case C_NUMBER: code = "\033[97m"; break;
    }
    printf("%s", code);
#endif
}

static void print_title(const char *text, int color)
{
    int len = (int) strlen(text);
    int left = (BOX_WIDTH - 2 - len) / 2;
    int right = BOX_WIDTH - 2 - len - left;
    if (left < 0) { left = 0; right = 0; }

    set_color(color);
    printf("\n+");
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n|%*s%s%*s|\n+", left, "", text, right, "");
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n");
    set_color(C_NORMAL);
}

/* Prints one menu line like:   [1] Mon profil   (number in yellow) */
static void menu_line(int number, const char *text)
{
    printf("   ");
    set_color(C_INFO);
    printf("[%d]", number);
    set_color(C_NORMAL);
    printf(" %s\n", text);
}

/* ---------- data ---------- */

static const char *GAME_NAMES[NB_GAMES] = {
    "Le Compte est Bon", "Mastermind", "Course de Robots", "Tri Ultime"
};

int player_total(const Player *ranking, const char *name)
{
    for (const Player *p = ranking; p != NULL; p = p->next) {
        if (strcmp(p->name, name) == 0) return p->score;
    }
    return 0;
}

/* ---------- the binary search tree ---------- */

/* Find the profile of 'name'; create an empty one if it does not exist.
 * 'root' is the ADDRESS of a pointer to a node, so we can fill an empty spot. */
static Profile *find_or_create(Profile **root, const char *name)
{
    if (*root == NULL) {
        Profile *node = calloc(1, sizeof(Profile));   /* calloc = malloc + all zeros */
        if (node == NULL) return NULL;
        strncpy(node->name, name, NAME_MAX_LEN - 1);
        *root = node;
        return node;
    }
    int cmp = strcmp(name, (*root)->name);
    if (cmp == 0) return *root;
    if (cmp < 0) return find_or_create(&(*root)->left, name);
    return find_or_create(&(*root)->right, name);
}

/* Search without creating anything. Returns NULL if not found. */
static const Profile *find(const Profile *root, const char *name)
{
    while (root != NULL) {
        int cmp = strcmp(name, root->name);
        if (cmp == 0) return root;
        root = (cmp < 0) ? root->left : root->right;
    }
    return NULL;
}

void record_result(Profile **root, const char *name, int game, int points)
{
    if (points <= 0 || game < 0 || game >= NB_GAMES) return;
    Profile *p = find_or_create(root, name);
    if (p == NULL) return;
    p->wins[game]++;
    if (points > p->best[game]) p->best[game] = points;
}

/* ---------- display ---------- */

void show_profile(const Profile *root, const char *name)
{
    const Profile *p = find(root, name);
    int total_wins = 0;
    char title[80];

    if (p == NULL) {
        set_color(C_INFO);
        printf("\n  Aucun profil pour %s (pas encore de victoire).\n", name);
        set_color(C_NORMAL);
        return;
    }

    snprintf(title, sizeof(title), "PROFIL DE %s", p->name);
    print_title(title, C_TITLE);

    for (int g = 0; g < NB_GAMES; g++) {
        printf("  %-18s : ", GAME_NAMES[g]);
        set_color(C_NUMBER);
        printf("%d", p->wins[g]);
        set_color(C_NORMAL);
        printf(" victoire(s), meilleur score ");
        set_color(C_NUMBER);
        printf("%d\n", p->best[g]);
        set_color(C_NORMAL);
        total_wins += p->wins[g];
    }
    set_color(C_GOOD);
    printf("\n  Total : %d victoire(s)\n", total_wins);
    set_color(C_NORMAL);
}

/* In-order walk (left, node, right) = alphabetical order. */
void list_profiles(const Profile *root)
{
    if (root == NULL) return;
    list_profiles(root->left);
    int total = 0;
    for (int g = 0; g < NB_GAMES; g++) total += root->wins[g];

    printf("  ");
    set_color(C_NUMBER);
    printf("%-15s", root->name);
    set_color(C_NORMAL);
    printf(" %d victoire(s)\n", total);
    list_profiles(root->right);
}

void profiles_menu(const Profile *root, const char *player_name)
{
    char line[100], name[NAME_MAX_LEN];
    int c;

    /* the menu's scanf left the end of its line in the buffer: remove it */
    while ((c = getchar()) != '\n' && c != EOF) { }

    print_title("PROFILS DES JOUEURS", C_TITLE);
    menu_line(1, "Mon profil");
    menu_line(2, "Chercher un joueur par son nom");
    menu_line(3, "Liste des joueurs (ordre alphabetique)");
    menu_line(0, "Retour");
    printf("\n  > Votre choix : ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL) return;

    if (line[0] == '1') {
        show_profile(root, player_name);
    } else if (line[0] == '2') {
        printf("  Nom du joueur : ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) != NULL && sscanf(line, "%29s", name) == 1) {
            show_profile(root, name);
        }
    } else if (line[0] == '3') {
        print_title("JOUEURS", C_TITLE);
        if (root == NULL) printf("  (aucun profil)\n");
        list_profiles(root);
    }
}

/* ---------- files ---------- */

static void save_node(const Profile *p, FILE *f)
{
    if (p == NULL) return;
    save_node(p->left, f);
    fprintf(f, "%s", p->name);
    for (int g = 0; g < NB_GAMES; g++) fprintf(f, " %d %d", p->wins[g], p->best[g]);
    fprintf(f, "\n");
    save_node(p->right, f);
}

void save_profiles(const Profile *root, const char *filename)
{
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        set_color(C_BAD);
        printf("  [X] Impossible de sauvegarder les profils.\n");
        set_color(C_NORMAL);
        return;
    }
    save_node(root, f);
    fclose(f);
}

void load_profiles(Profile **root, const char *filename)
{
    FILE *f = fopen(filename, "r");
    char name[NAME_MAX_LEN];
    if (f == NULL) return;                  /* no file yet: nothing to load */

    while (fscanf(f, "%29s", name) == 1) {
        Profile *p = find_or_create(root, name);
        for (int g = 0; g < NB_GAMES; g++) {
            int w = 0, b = 0;
            if (fscanf(f, "%d %d", &w, &b) != 2) break;
            if (p != NULL) { p->wins[g] = w; p->best[g] = b; }
        }
    }
    fclose(f);
}

void free_profiles(Profile **root)
{
    if (*root == NULL) return;
    free_profiles(&(*root)->left);
    free_profiles(&(*root)->right);
    free(*root);
    *root = NULL;
}
