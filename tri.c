/* =====================================================================
 *  tri.c - the "Tri Ultime" challenge (sort an array with few swaps)
 *
 *  SECTIONS OF THIS FILE
 *    1. Includes and constants
 *    2. Screen helpers (colors, titles)
 *    3. The binary search tree (gives the correct sorted array)
 *    4. Helpers: reference answer, minimum swaps, drawing the array
 *    5. Playing by hand (MAIN MODE: gives points)
 *    6. Bonus: the judge that tests the player's own C program
 *    7. Entry point of this challenge (called from main.c)
 *
 *  REQUIRED ELEMENTS - WHERE TO FIND THEM (search for the [TAGS])
 *    [STRUCT]    TreeNode and SortTest
 *    [ARBRE]     the binary search tree: tree_insert / tree_in_order /
 *                tree_free (section 3), used by build_expected (section 4)
 *    [POINTEUR]  TreeNode *root, int *comparisons, int *out, int *n ...
 *    Not used in this file: stack, queue, linked list.
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * 1. INCLUDES AND CONSTANTS
 * --------------------------------------------------------------------- */
#include <stdio.h>      /* printf, fgets, fopen ...                      */
#include <stdlib.h>     /* malloc, free, rand                            */
#include <string.h>     /* strlen                                        */
#include <time.h>       /* time() : used to mix the random numbers       */
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows    */
#endif
#include "tri.h"        /* our own header                                */
#include "judge.h"      /* helpers to compile and run the player's code  */

#define MAX_N 12        /* biggest array we handle                       */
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
    C_INFO,     /* positions, info    -> yellow */
    C_NUMBER    /* the values of the array -> bright white */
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
 * 3. THE BINARY SEARCH TREE (arbre binaire de recherche)
 *
 * [ARBRE] A tree is like a family tree. Each node has a value and up to
 * two children: 'left' (smaller values) and 'right' (bigger or equal
 * values). If we insert every value of the array and then read the tree
 * "in order" (left child, node, right child), the values come out
 * SORTED. The arena uses this to know what the correct result is.
 * --------------------------------------------------------------------- */

/* [STRUCT] + [ARBRE]
 * One node of the tree. 'left' and 'right' are [POINTEUR]s to the
 * children (NULL = no child). */
typedef struct TreeNode {
    int value;
    struct TreeNode *left;      /* smaller values */
    struct TreeNode *right;     /* bigger or equal values */
} TreeNode;

/* [ARBRE] [POINTEUR]
 * Inserts 'value' in the tree below 'root'. Returns the new root.
 * It is RECURSIVE: it calls itself on the left or right child until it
 * finds an empty place. *comparisons counts how many comparisons were
 * needed (a pointer to the caller's counter). */
static TreeNode *tree_insert(TreeNode *root, int value, int *comparisons)
{
    if (root == NULL) {                         /* empty place: create the node here */
        TreeNode *node = malloc(sizeof(TreeNode));
        if (node == NULL) return NULL;
        node->value = value;
        node->left = node->right = NULL;
        return node;
    }
    (*comparisons)++;
    if (value < root->value) root->left = tree_insert(root->left, value, comparisons);
    else root->right = tree_insert(root->right, value, comparisons);
    return root;
}

/* [ARBRE] [POINTEUR]
 * In-order walk: writes the values in increasing order into out[].
 * Order: everything on the left, then the node, then everything on the
 * right. *n is the position where the next value goes. */
static void tree_in_order(const TreeNode *root, int *out, int *n)
{
    if (root == NULL) return;
    tree_in_order(root->left, out, n);
    out[(*n)++] = root->value;
    tree_in_order(root->right, out, n);
}

/* [ARBRE]
 * Frees the whole tree (children first, then the node itself). */
static void tree_free(TreeNode *root)
{
    if (root == NULL) return;
    tree_free(root->left);
    tree_free(root->right);
    free(root);
}


/* ---------------------------------------------------------------------
 * 4. HELPERS: REFERENCE ANSWER, MINIMUM SWAPS, DRAWING THE ARRAY
 * --------------------------------------------------------------------- */

/* [ARBRE] [POINTEUR]
 * Builds the correct sorted array: inserts every value in the tree, then
 * reads the tree in order. The result is written into expected[]. */
static void build_expected(const int *values, int n, int *expected)
{
    TreeNode *root = NULL;              /* [ARBRE] empty tree */
    int comparisons = 0, count = 0;
    for (int i = 0; i < n; i++) root = tree_insert(root, values[i], &comparisons);
    tree_in_order(root, expected, &count);
    tree_free(root);                    /* give the memory back */
}

/* Minimum number of swaps to sort (cycles of the permutation, equal values
 * keep their order). It is the reference to judge the player's efficiency. */
static int minimum_swaps(const int *values, int n)
{
    int order[MAX_N], visited[MAX_N] = {0}, swaps = 0;
    for (int i = 0; i < n; i++) order[i] = i;
    /* stable insertion sort of the indexes by value */
    for (int i = 1; i < n; i++) {
        int k = order[i], j = i - 1;
        while (j >= 0 && values[order[j]] > values[k]) { order[j + 1] = order[j]; j--; }
        order[j + 1] = k;
    }
    for (int i = 0; i < n; i++) {
        if (visited[i] || order[i] == i) continue;
        int len = 0, j = i;
        while (!visited[j]) { visited[j] = 1; j = order[j]; len++; }
        swaps += len - 1;
    }
    return swaps;
}

/* Draws the array with the positions above the values:
 *   Position :   0     1     2
 *   Tableau  : [  5] [  2] [  9]                                   */
static void show_array(const int *arr, int n)
{
    printf("\n  Position : ");
    set_color(C_INFO);
    for (int i = 0; i < n; i++) printf(" %3d  ", i);
    set_color(C_NORMAL);
    printf("\n  Tableau  : ");
    set_color(C_NUMBER);
    for (int i = 0; i < n; i++) printf("[%3d] ", arr[i]);
    set_color(C_NORMAL);
    printf("\n");
}


/* ---------------------------------------------------------------------
 * 5. PLAYING BY HAND (MAIN MODE)
 *
 * A random array is drawn. The player types swaps like "0 3" (swap the
 * values at positions 0 and 3) until the array is sorted. Points depend
 * on how close the player is to the minimum number of swaps.
 * [POINTEUR] 'ranking' is a pointer to the ranking list (to add points).
 * --------------------------------------------------------------------- */
static void play_by_hand(Player **ranking, const char *player_name)
{
    /* --- variables of the game --- */
    int arr[MAX_N];                 /* the array the player is sorting     */
    int expected[MAX_N];            /* the correct result (from the tree)  */
    int n;                          /* size of the array                   */
    int best;                       /* minimum possible number of swaps    */
    int swaps = 0;                  /* swaps used by the player            */
    int errors = 0;                 /* mistakes                            */
    int sorted = 0, gave_up = 0;    /* 1 = yes, 0 = no                     */
    char line[100];                 /* what the player types               */

    /* --- block A: short explanation of the game --- */
    print_title("TRI ULTIME", C_TITLE);
    printf("  Triez le tableau en echangeant deux valeurs a la fois.\n");
    printf("  Tapez deux positions, par exemple :  0 3\n");
    printf("  (echange la valeur en position 0 avec celle en position 3)\n");
    printf("  Moins vous faites d'echanges, plus vous gagnez.\n");
    printf("  [q] abandonner      Score : 30 pts max (minimum 5).\n");

    /* --- block B: draw a random array that is NOT already sorted --- */
    srand((unsigned) time(NULL));       /* mix the random generator */
    do {
        n = 6 + rand() % 3;                             /* 6, 7 or 8 values */
        for (int i = 0; i < n; i++) arr[i] = 1 + rand() % 20;
        best = minimum_swaps(arr, n);                   /* 0 = already sorted */
    } while (best == 0);
    build_expected(arr, n, expected);   /* [ARBRE] the tree gives the target */

    /* --- block C: main loop, one swap per round --- */
    while (!sorted && !gave_up) {
        show_array(arr, n);
        printf("\n  > Votre echange (i j) : ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        if (line[0] == 'q' || line[0] == 'Q') { gave_up = 1; break; }

        int i, j;
        if (sscanf(line, " %d %d", &i, &j) != 2) {      /* read two numbers */
            set_color(C_BAD);
            printf("  [X] Format invalide. Exemple : 0 3\n");
            set_color(C_NORMAL);
            errors++;
            continue;
        }
        if (i < 0 || j < 0 || i >= n || j >= n) {
            set_color(C_BAD);
            printf("  [X] Positions entre 0 et %d seulement.\n", n - 1);
            set_color(C_NORMAL);
            errors++;
            continue;
        }
        if (i == j) {
            set_color(C_BAD);
            printf("  [X] Choisissez deux positions differentes.\n");
            set_color(C_NORMAL);
            errors++;
            continue;
        }

        /* the swap is valid: exchange the two values */
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
        swaps++;
        set_color(C_GOOD);
        printf("  [+] Echange %d : positions %d et %d\n", swaps, i, j);
        set_color(C_NORMAL);

        /* is the array now equal to the correct sorted array? */
        sorted = 1;
        for (int k = 0; k < n; k++) {
            if (arr[k] != expected[k]) { sorted = 0; break; }
        }
    }

    /* --- block D: end of the game, show the result --- */
    if (sorted) {
        /* score: 30 points scaled by (minimum swaps / your swaps) */
        double ratio = (double) best / swaps;
        if (ratio > 1.0) ratio = 1.0;
        int points = (int) (30.0 * ratio + 0.5);
        if (points < 5) points = 5;

        show_array(arr, n);
        print_title("VICTOIRE !", C_GOOD);
        set_color(C_GOOD);
        printf("  Bravo %s ! Tableau trie en %d echange(s).\n", player_name, swaps);
        set_color(C_NORMAL);
        if (swaps <= best) printf("  C'est le minimum possible !\n");
        else printf("  Le minimum possible etait %d echange(s).\n", best);
        printf("  Erreurs : %d\n", errors);
        set_color(C_GOOD);
        printf("  Score : +%d points (30 max)\n", points);
        set_color(C_NORMAL);
        add_score(ranking, player_name, points);        /* update the ranking list */
    } else {
        print_title("PARTIE TERMINEE", C_BAD);
        printf("  Le tableau pouvait etre trie en %d echange(s).\n", best);
        printf("  Courage, rejouez !\n");
    }
}


/* ---------------------------------------------------------------------
 * 6. BONUS: THE JUDGE
 *
 * The player submits a C program that sorts an array with few swaps. The
 * program does not change the array: it prints the swaps to make.
 * We apply them and check the result against the tree's sorted array.
 * --------------------------------------------------------------------- */

/* [STRUCT] One test = an array (its size and its values). */
typedef struct {
    int n;
    int values[MAX_N];
} SortTest;

static const SortTest TESTS[5] = {
    { 6,  { 5, 2, 9, 1, 7, 3 } },
    { 9,  { 9, 8, 7, 6, 5, 4, 3, 2, 1 } },
    { 5,  { 1, 2, 3, 4, 5 } },
    { 8,  { 4, 2, 4, 1, 2, 3, 3, 1 } },
    { 10, { 12, 5, 8, 20, 3, 17, 9, 1, 14, 6 } }
};

/* Applies the player's swaps ("i j" per line) to a copy of the array.
 * Returns the number of swaps used, or -1 (with a message). */
static int apply_swaps(const SortTest *t, const int *expected, const char *filename)
{
    int arr[MAX_N], used = 0;
    char line[100];
    FILE *f = fopen(filename, "r");
    if (f == NULL) { printf("    sortie illisible\n"); return -1; }
    for (int i = 0; i < t->n; i++) arr[i] = t->values[i];

    while (fgets(line, sizeof(line), f) != NULL) {
        int i, j;
        if (line[0] == '\n' || line[0] == '\r') continue;
        if (sscanf(line, " %d %d", &i, &j) != 2) {
            printf("    format invalide (attendu : i j)\n"); fclose(f); return -1;
        }
        if (i < 0 || j < 0 || i >= t->n || j >= t->n) {
            printf("    positions hors du tableau (%d %d)\n", i, j); fclose(f); return -1;
        }
        used++;
        if (used > t->n - 1) {
            printf("    trop d'echanges (maximum %d)\n", t->n - 1); fclose(f); return -1;
        }
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
    }
    fclose(f);

    for (int i = 0; i < t->n; i++) {
        if (arr[i] != expected[i]) {
            printf("    le tableau n'est pas trie a la fin\n");
            return -1;
        }
    }
    return used;
}

/* The whole bonus mode: explains the mission, asks for the file path,
 * compiles, tests, and gives points if all arrays are sorted. */
static void submit_c_file(Player **ranking, const char *player_name)
{
    char path[JUDGE_PATH_LEN];

    print_title("BONUS : ECRIVEZ LE CODE", C_INFO);
    printf("  Ecrivez un programme C qui trie un tableau avec\n");
    printf("  peu d'echanges. Il lit : n, puis n entiers.\n");
    printf("  Il ne change pas le tableau lui-meme : il affiche\n");
    printf("  les echanges a faire, un par ligne : 'i j'\n");
    printf("  (positions de 0 a n-1).\n");
    printf("  Maximum n-1 echanges. Moins vous en utilisez,\n");
    printf("  plus vous avez de points (20 max).\n");

    while (judge_ask_path(path)) {
        if (!judge_compile(path)) continue;

        double ratio_sum = 0;
        int valid = 0;
        for (int t = 0; t < 5; t++) {
            const SortTest *test = &TESTS[t];
            int expected[MAX_N];

            /* the reference answer comes from the tree */
            build_expected(test->values, test->n, expected);    /* [ARBRE] */
            int best = minimum_swaps(test->values, test->n);

            /* write the test in test_in.txt: it becomes the player's input */
            FILE *in = fopen("test_in.txt", "w");
            if (in == NULL) break;
            fprintf(in, "%d\n", test->n);
            for (int i = 0; i < test->n; i++) fprintf(in, "%d ", test->values[i]);
            fprintf(in, "\n");
            fclose(in);

            printf("  Tableau %d/5 (n=%d, minimum possible : %d echanges) : ", t + 1, test->n, best);
            fflush(stdout);
            if (!judge_run()) {
                set_color(C_BAD);
                printf("\n    le programme a plante ou depasse 3 secondes\n    -> ECHEC\n");
                set_color(C_NORMAL);
                continue;
            }
            int used = apply_swaps(test, expected, "test_out.txt");
            if (used < 0) {
                set_color(C_BAD);
                printf("    -> ECHEC\n");
                set_color(C_NORMAL);
                continue;
            }

            double ratio = (used == 0) ? 1.0 : (double) best / used;
            if (ratio > 1.0) ratio = 1.0;
            if (ratio < 0.3) ratio = 0.3;
            set_color(C_GOOD);
            printf("trie en %d echange(s)\n", used);
            set_color(C_NORMAL);
            ratio_sum += ratio;
            valid++;
        }

        printf("\n  Resultat : %d/5 tableaux tries.\n", valid);
        if (valid == 5) {
            int points = (int) (20 * ratio_sum / 5 + 0.5);
            if (points < 5) points = 5;
            print_title("BONUS REUSSI !", C_GOOD);
            set_color(C_GOOD);
            printf("  Bravo %s ! Score : +%d points (20 max)\n", player_name, points);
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
void run_tri_ultime(Player **ranking, const char *player_name)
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
    printf("  Voulez-vous ecrire un programme C qui trie un\n");
    printf("  tableau avec peu d'echanges ? Nous le testerons\n");
    printf("  pour vous.\n");
    printf("\n  > Votre reponse (o/n) : ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) != NULL && (line[0] == 'o' || line[0] == 'O')) {
        submit_c_file(ranking, player_name);
    }
}
