/* =====================================================================
 *  mastermind.c - the "Mastermind Algorithmique" challenge
 *
 *  SECTIONS OF THIS FILE
 *    1. Includes and constants
 *    2. Screen helpers (colors, titles)
 *    3. The stack of guesses (push, pop, history)
 *    4. Rules of the game (evaluate a guess, read a guess)
 *    5. Playing by hand (MAIN MODE: gives points)
 *    6. Bonus: the judge that tests the player's own C program
 *    7. Entry point of this challenge (called from main.c)
 *
 *  REQUIRED ELEMENTS - WHERE TO FIND THEM (search for the [TAGS])
 *    [STRUCT]    Guess (in mastermind.h)
 *    [PILE]      the stack of guesses: push / pop / show_history (section 3)
 *    [POINTEUR]  Guess **top, int *well, int *misplaced, malloc/free ...
 *    Not used in this file: queue, tree.
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * 1. INCLUDES AND CONSTANTS
 * --------------------------------------------------------------------- */
#include <stdio.h>      /* printf, fgets, fopen ...                      */
#include <stdlib.h>     /* malloc, free, rand                            */
#include <time.h>       /* time() : used to mix the random numbers       */
#include <string.h>     /* strlen                                        */
#include <ctype.h>
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows    */
#endif
#include "mastermind.h" /* our own header: the Guess struct, etc.        */
#include "judge.h"      /* helpers to compile and run the player's code  */

#define BOX_WIDTH 46    /* width of the title boxes on screen            */


/* ---------------------------------------------------------------------
 * 2. SCREEN HELPERS (colors and title boxes)
 * --------------------------------------------------------------------- */

/* The colors we use. Each name says WHEN we use it. */
enum {
    C_NORMAL,   /* plain text (default console color) */
    C_TITLE,    /* titles and boxes   -> cyan   */
    C_GOOD,     /* success messages   -> green  */
    C_BAD,      /* errors, failures   -> red    */
    C_INFO,     /* hints, info        -> yellow */
    C_NUMBER    /* the digits of the game -> bright white */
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
 * 3. THE STACK OF GUESSES
 *
 * [PILE] A stack works like a pile of plates: you can only add (push) or
 * remove (pop) at the TOP. Last in, first out. Here every guess of the
 * player is pushed on the stack, so the most recent one is always on top.
 * Each node is a struct Guess (see mastermind.h).
 * --------------------------------------------------------------------- */

/* [PILE] [POINTEUR]
 * push = put a new guess on TOP of the stack.
 * 'top' is a pointer to the pointer to the top node (two stars **), because
 * push must be able to CHANGE which node is on top. */
static void push(Guess **top, const int *digits, int well, int misplaced)
{
    Guess *node = malloc(sizeof(Guess));        /* ask for memory */
    if (node == NULL) {
        set_color(C_BAD);
        printf("Erreur : memoire insuffisante\n");
        set_color(C_NORMAL);
        return;
    }
    for (int i = 0; i < CODE_LEN; i++) node->digits[i] = digits[i];
    node->well_placed = well;
    node->misplaced = misplaced;
    node->next = *top;          /* the old top goes under the new one */
    *top = node;                /* the new node becomes the top */
}

/* [PILE] [POINTEUR]
 * pop = remove the top guess. Returns 1 if something was removed. */
static int pop(Guess **top)
{
    if (*top == NULL) return 0;     /* empty stack: nothing to remove */
    Guess *old = *top;
    *top = old->next;               /* the node below becomes the top */
    free(old);                      /* give the memory back */
    return 1;
}

/* [PILE]
 * Shows the history, most recent guess first (the natural order of a
 * stack: we start at the top and go down). */
static void show_history(const Guess *top, int tries)
{
    int n = tries;
    if (top == NULL) return;
    printf("\n  Historique :\n");
    for (const Guess *g = top; g != NULL; g = g->next) {
        printf("    #%d : ", n--);
        set_color(C_NUMBER);
        for (int i = 0; i < CODE_LEN; i++) printf("%d", g->digits[i]);
        set_color(C_NORMAL);
        printf("  ->  ");
        set_color(C_GOOD);
        printf("%d bien place(s)", g->well_placed);
        set_color(C_NORMAL);
        printf(", ");
        set_color(C_INFO);
        printf("%d mal place(s)\n", g->misplaced);
        set_color(C_NORMAL);
    }
}


/* ---------------------------------------------------------------------
 * 4. RULES OF THE GAME
 * --------------------------------------------------------------------- */

/* [POINTEUR]
 * Compares a guess with the secret. The two results come back through
 * pointers: the function writes them into the caller's variables. */
static void evaluate(const int *secret, const int *guess, int *well, int *misplaced)
{
    int count_s[7] = {0}, count_g[7] = {0};   /* how many times each digit 1..6 appears */
    *well = 0;
    for (int i = 0; i < CODE_LEN; i++) {
        if (secret[i] == guess[i]) {
            (*well)++;                         /* right digit, right place */
        } else {
            count_s[secret[i]]++;              /* remember the digits that did not match */
            count_g[guess[i]]++;
        }
    }
    *misplaced = 0;
    for (int d = 1; d <= 6; d++) {
        /* a digit is "misplaced" as many times as it appears in both lists */
        *misplaced += (count_s[d] < count_g[d]) ? count_s[d] : count_g[d];
    }
}

/* Reads the digits 1..6 from a text line. Returns 1 if there are exactly
 * CODE_LEN digits, otherwise 0. */
static int parse_guess(const char *line, int *digits)
{
    int n = 0;
    for (int i = 0; line[i] != '\0' && line[i] != '\n' && line[i] != '\r'; i++) {
        if (line[i] == ' ') continue;
        if (line[i] < '1' || line[i] > '6' || n >= CODE_LEN) return 0;
        digits[n++] = line[i] - '0';
    }
    return n == CODE_LEN;
}


/* ---------------------------------------------------------------------
 * 5. PLAYING BY HAND (MAIN MODE)
 *
 * The program picks a secret code, the player guesses, and each guess is
 * pushed on the stack. Points are given when the code is found.
 * [POINTEUR] 'ranking' is a pointer to the ranking list (to add points).
 * --------------------------------------------------------------------- */
static void play_by_hand(Player **ranking, const char *player_name)
{
    /* --- variables of the game --- */
    int secret[CODE_LEN], guess[CODE_LEN];
    Guess *history = NULL;              /* [PILE] empty stack at the start */
    int tries = 0, won = 0;
    char line[100];

    /* --- block A: short explanation of the game --- */
    print_title("MASTERMIND", C_TITLE);
    printf("  Je pense a un code de %d chiffres (de 1 a 6,\n", CODE_LEN);
    printf("  repetitions possibles). Devinez-le en %d essais.\n", MAX_TRIES);
    printf("  Tapez par exemple :  1234        [0] abandonner\n");
    printf("  bien place = bon chiffre, bonne position\n");
    printf("  mal place  = bon chiffre, mauvaise position\n");
    printf("  Score : 30 pts, -2 par essai en plus (minimum 5).\n");

    /* --- block B: pick the secret code --- */
    srand((unsigned) time(NULL));       /* mix the random generator */
    for (int i = 0; i < CODE_LEN; i++) secret[i] = 1 + rand() % 6;

    /* --- block C: main loop, one guess per round --- */
    while (tries < MAX_TRIES && !won) {
        show_history(history, tries);
        printf("\n  > Essai %d/%d : ", tries + 1, MAX_TRIES);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        if (line[0] == '0') break;      /* the player gives up */

        if (!parse_guess(line, guess)) {
            set_color(C_BAD);
            printf("  [X] Entree invalide : tapez %d chiffres entre 1 et 6.\n", CODE_LEN);
            set_color(C_NORMAL);
            continue;                   /* a wrong format does not use a try */
        }

        int well, misplaced;
        evaluate(secret, guess, &well, &misplaced);   /* [POINTEUR] we pass ADDRESSES */
        tries++;
        push(&history, guess, well, misplaced);       /* [PILE] push on top */
        if (well == CODE_LEN) won = 1;
    }

    /* --- block D: end of the game, show the result --- */
    if (won) {
        /* score: 30 points, minus 2 per extra try, but never below 5 */
        int points = 30 - 2 * (tries - 1);
        if (points < 5) points = 5;
        print_title("VICTOIRE !", C_GOOD);
        set_color(C_GOOD);
        printf("  Bravo %s ! Code trouve en %d essai(s).\n", player_name, tries);
        printf("  Score : +%d points (30 max, -2 par essai en plus)\n", points);
        set_color(C_NORMAL);
        add_score(ranking, player_name, points);      /* update the ranking list */
    } else {
        print_title("PARTIE TERMINEE", C_BAD);
        printf("  Le code etait : ");
        set_color(C_NUMBER);
        for (int i = 0; i < CODE_LEN; i++) printf("%d", secret[i]);
        set_color(C_NORMAL);
        printf("\n  Courage, rejouez !\n");
    }

    while (pop(&history)) { }           /* [PILE] empty the stack = free all the memory */
}


/* ---------------------------------------------------------------------
 * 6. BONUS: THE JUDGE
 *
 * The player submits a C program that plays Mastermind.
 * The arena runs it once per guess. Each time, the program receives:
 *     line 1 : k = number of guesses already made
 *     k lines: d1 d2 d3 d4 well_placed misplaced   (oldest guess first)
 * and must print its next guess on ONE line: four digits (1..6).
 * --------------------------------------------------------------------- */

/* [PILE]
 * Writes the history oldest-first. The stack gives us the newest first, so
 * we go down to the bottom with recursion and write on the way back up. */
static void write_history(const Guess *top, FILE *f)
{
    if (top == NULL) return;
    write_history(top->next, f);        /* first go down to the bottom... */
    for (int i = 0; i < CODE_LEN; i++) fprintf(f, "%d ", top->digits[i]);
    fprintf(f, "%d %d\n", top->well_placed, top->misplaced);   /* ...then write */
}

/* [PILE]
 * Counts the guesses in the stack by walking from the top to the bottom. */
static int stack_size(const Guess *top)
{
    int n = 0;
    for (; top != NULL; top = top->next) n++;
    return n;
}

/* Lets the player's program find ONE secret. Returns 1 if found (and stores
 * the number of guesses in *tries_out). */
static int judge_one_secret(const int *secret, int *tries_out)
{
    Guess *history = NULL;              /* [PILE] one stack per secret */
    int found = 0, tries = 0;

    while (tries < MAX_TRIES && !found) {
        FILE *in = fopen("test_in.txt", "w");
        if (in == NULL) break;
        fprintf(in, "%d\n", stack_size(history));
        write_history(history, in);
        fclose(in);

        if (!judge_run()) {
            printf("    le programme a plante ou depasse 3 secondes\n");
            break;
        }
        char line[100];
        int guess[CODE_LEN];
        FILE *out = fopen("test_out.txt", "r");
        if (out == NULL || fgets(line, sizeof(line), out) == NULL) {
            printf("    le programme n'a rien affiche\n");
            if (out != NULL) fclose(out);
            break;
        }
        fclose(out);
        if (!parse_guess(line, guess)) {
            printf("    proposition invalide : %d chiffres entre 1 et 6 attendus\n", CODE_LEN);
            break;
        }
        int well, misplaced;
        evaluate(secret, guess, &well, &misplaced);
        push(&history, guess, well, misplaced);       /* [PILE] */
        tries++;
        if (well == CODE_LEN) found = 1;
    }
    while (pop(&history)) { }           /* [PILE] free the stack */
    if (!found && tries >= MAX_TRIES) printf("    code non trouve en %d essais\n", MAX_TRIES);
    *tries_out = tries;                 /* [POINTEUR] result written to the caller */
    return found;
}

/* The whole bonus mode: explains the mission, asks for the file path,
 * compiles, tests, and gives points if all codes are found. */
static void submit_c_file(Player **ranking, const char *player_name)
{
    static const int secrets[5][CODE_LEN] = {
        {1,2,3,4}, {6,6,5,5}, {3,3,3,3}, {2,4,6,1}, {5,1,1,6}
    };
    char path[JUDGE_PATH_LEN];

    print_title("BONUS : ECRIVEZ LE CODE", C_INFO);
    printf("  Ecrivez un programme C qui joue au Mastermind.\n");
    printf("  Il est lance une fois par proposition. Il lit :\n");
    printf("   - k, le nombre de propositions deja faites,\n");
    printf("   - k lignes : d1 d2 d3 d4 bien_places mal_places\n");
    printf("     (la plus ancienne d'abord)\n");
    printf("  et affiche sa proposition : 4 chiffres (1 a 6)\n");
    printf("  sur une ligne.\n");
    printf("  Il doit trouver 5 codes secrets, en %d essais\n", MAX_TRIES);
    printf("  maximum chacun.\n");

    while (judge_ask_path(path)) {
        if (!judge_compile(path)) continue;

        int total_tries = 0, solved = 0;
        for (int t = 0; t < 5; t++) {
            int tries;
            printf("  Code %d/5 : ", t + 1);
            fflush(stdout);
            if (judge_one_secret(secrets[t], &tries)) {
                set_color(C_GOOD);
                printf("trouve en %d essai(s)\n", tries);
                set_color(C_NORMAL);
                solved++;
                total_tries += tries;
            } else {
                set_color(C_BAD);
                printf("    -> ECHEC\n");
                set_color(C_NORMAL);
            }
        }
        printf("\n  Resultat : %d/5 codes trouves.\n", solved);
        if (solved == 5) {
            double avg = total_tries / 5.0;
            int points = (int) (40 - 3 * (avg - 1));    /* fewer guesses = more points */
            if (points < 10) points = 10;
            print_title("BONUS REUSSI !", C_GOOD);
            set_color(C_GOOD);
            printf("  Moyenne : %.1f essais. Bravo %s !\n", avg, player_name);
            printf("  Score : +%d points (40 max)\n", points);
            set_color(C_NORMAL);
            add_score(ranking, player_name, points);
            break;
        }
        printf("  Corrigez votre programme et soumettez-le a nouveau.\n");
    }
}


/* ---------------------------------------------------------------------
 * 7. ENTRY POINT OF THIS CHALLENGE (called from main.c)
 * --------------------------------------------------------------------- */
void run_mastermind(Player **ranking, const char *player_name)
{
    char line[20];
    int c;

    /* The menu in main.c used scanf, which leaves the "Enter" key in the
     * input buffer. We remove it here so fgets does not read it by mistake. */
    while ((c = getchar()) != '\n' && c != EOF) { }

    /* Step 1: the main game (the player just plays) */
    play_by_hand(ranking, player_name);

    /* Step 2: after the round (win OR lose), suggest the bonus */
    print_title("BONUS", C_INFO);
    printf("  Voulez-vous ecrire un programme C qui joue\n");
    printf("  au Mastermind ? Nous le testerons pour vous.\n");
    printf("\n  > Votre reponse (o/n) : ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) != NULL && (line[0] == 'o' || line[0] == 'O')) {
        submit_c_file(ranking, player_name);
    }
}
