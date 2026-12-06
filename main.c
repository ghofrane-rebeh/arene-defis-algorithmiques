/* =====================================================================
 *  main.c - Arena de Defis Algorithmiques
 *
 *  SECTIONS OF THIS FILE
 *    1. Includes and constants
 *    2. Screen helpers (colors, titles)
 *    3. The menu
 *    4. main(): loads the data, runs the menu loop, saves the data
 *
 *  REQUIRED ELEMENTS - WHERE TO FIND THEM (search for the [TAGS])
 *    [LISTE CHAINEE]  'ranking' : the list of players (scores.c)
 *    [ARBRE]          'profiles': the tree of player profiles (profils.c)
 *    [POINTEUR]       &ranking, &profiles : we pass ADDRESSES so the
 *                     functions can change the list and the tree
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * 1. INCLUDES AND CONSTANTS
 * --------------------------------------------------------------------- */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows    */
#endif
#include "scores.h"
#include "compte.h"
#include "mastermind.h"
#include "robots.h"
#include "tri.h"
#include "profils.h"

#define RANKING_FILE "classement.txt"   /* ranking saved between sessions */
#define PROFILES_FILE "profils.txt"     /* profiles saved between sessions */
#define BOX_WIDTH 46                    /* width of the title boxes       */


/* ---------------------------------------------------------------------
 * 2. SCREEN HELPERS (colors and title boxes)
 * --------------------------------------------------------------------- */

/* The colors we use. Each name says WHEN we use it. */
enum {
    C_NORMAL,   /* plain text (default console color) */
    C_TITLE,    /* titles and boxes   -> cyan   */
    C_GOOD,     /* success messages   -> green  */
    C_BAD,      /* errors             -> red    */
    C_INFO,     /* menu numbers       -> yellow */
    C_NUMBER    /* the player's name  -> bright white */
};

/* Changes the color of everything printed AFTER this call.
 * Windows: SetConsoleTextAttribute. Elsewhere: ANSI codes. */
static void set_color(int color)
{
    fflush(stdout);     /* print what is waiting BEFORE changing the color */
#ifdef _WIN32
    WORD attr = 7;                                   /* 7 = default grey   */
    switch (color) {
        case C_TITLE:  attr = 11; break;             /* bright cyan        */
        case C_GOOD:   attr = 10; break;             /* bright green       */
        case C_BAD:    attr = 12; break;             /* bright red         */
        case C_INFO:   attr = 14; break;             /* yellow             */
        case C_NUMBER: attr = 15; break;             /* bright white       */
    }
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
#else
    const char *code = "\033[0m";                    /* reset              */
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

/* Prints a title centered in a box. 'text' is a pointer to the characters. */
static void print_title(const char *text, int color)
{
    int len = (int) strlen(text);
    int left = (BOX_WIDTH - 2 - len) / 2;            /* spaces on the left  */
    int right = BOX_WIDTH - 2 - len - left;          /* spaces on the right */
    if (left < 0) { left = 0; right = 0; }

    set_color(color);
    printf("\n+");
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n|%*s%s%*s|\n+", left, "", text, right, "");
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n");
    set_color(C_NORMAL);
}


/* ---------------------------------------------------------------------
 * 3. THE MENU
 * --------------------------------------------------------------------- */

/* Prints one menu line like:   [1] Defi "Le Compte est Bon"
 * The number is yellow, the text is plain. */
static void menu_line(int number, const char *text)
{
    printf("   ");
    set_color(C_INFO);
    printf("[%d]", number);
    set_color(C_NORMAL);
    printf(" %s\n", text);
}

/* Shows the menu on screen. */
static void show_menu(const char *player)
{
    print_title("ARENE DE DEFIS ALGORITHMIQUES", C_TITLE);
    printf("   Joueur : ");
    set_color(C_NUMBER);
    printf("%s\n\n", player);
    set_color(C_NORMAL);

    menu_line(1, "Defi \"Le Compte est Bon\"");
    menu_line(2, "Defi \"Mastermind Algorithmique\"");
    menu_line(3, "Defi \"Course de Robots\"");
    menu_line(4, "Defi \"Tri Ultime\"");
    menu_line(5, "Classement des meilleurs joueurs");
    menu_line(6, "Profils des joueurs");
    menu_line(0, "Quitter");

    printf("\n  > Votre choix : ");
    fflush(stdout);
}


/* ---------------------------------------------------------------------
 * 4. MAIN
 * --------------------------------------------------------------------- */
int main(void)
{
    char player[NAME_MAX_LEN];
    int choice = -1;
    Player *ranking = NULL;       /* [LISTE CHAINEE] the ranking: empty list at the start */
    Profile *profiles = NULL;     /* [ARBRE] the profiles: empty tree at the start */

    load_ranking(&ranking, RANKING_FILE);        /* data from previous sessions */
    load_profiles(&profiles, PROFILES_FILE);

    print_title("BIENVENUE", C_TITLE);
    printf("  Entrez votre nom (un seul mot) : ");
    fflush(stdout);
    if (scanf("%29s", player) != 1) {
        return 1;
    }

    while (choice != 0) {
        show_menu(player);
        if (scanf("%d", &choice) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }   /* throw away the bad input */
            choice = -1;
        }

        /* points of the player BEFORE the game: if they grow, he won */
        int before = player_total(ranking, player);

        /* [POINTEUR] &ranking / &profiles : the ADDRESS of our pointers, so
         * the games can add to the list and to the tree. */
        switch (choice) {
            case 1:
                run_compte_est_bon(&ranking, player);
                record_result(&profiles, player, GAME_COMPTE, player_total(ranking, player) - before);
                break;
            case 2:
                run_mastermind(&ranking, player);
                record_result(&profiles, player, GAME_MASTERMIND, player_total(ranking, player) - before);
                break;
            case 3:
                run_course_robots(&ranking, player);
                record_result(&profiles, player, GAME_ROBOTS, player_total(ranking, player) - before);
                break;
            case 4:
                run_tri_ultime(&ranking, player);
                record_result(&profiles, player, GAME_TRI, player_total(ranking, player) - before);
                break;
            case 5: show_ranking(ranking); break;
            case 6: profiles_menu(profiles, player); break;
            case 0:
                set_color(C_GOOD);
                printf("\n  Au revoir, %s !\n", player);
                set_color(C_NORMAL);
                break;
            default:
                set_color(C_BAD);
                printf("\n  [X] Choix invalide, recommencez.\n");
                set_color(C_NORMAL);
        }
        save_ranking(ranking, RANKING_FILE);       /* never lose anything */
        save_profiles(profiles, PROFILES_FILE);
    }
    free_ranking(&ranking);         /* give the memory back */
    free_profiles(&profiles);
    return 0;
}
