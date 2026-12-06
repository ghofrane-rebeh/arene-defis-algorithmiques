/* =====================================================================
 *  compte.c - the "Le Compte est Bon" challenge
 *
 *  SECTIONS OF THIS FILE
 *    1. Includes and constants
 *    2. Screen helpers (colors, titles) - makes the terminal pretty
 *    3. Linked list of operations (the player's / solver's steps)
 *    4. Rules of the game (is an operation allowed?)
 *    5. Automatic solver (used for hints and to build puzzles)
 *    6. Puzzle generation and small helpers
 *    7. Playing by hand (MAIN MODE: gives points)
 *    8. Bonus: the judge that tests the player's own C program
 *    9. Entry point of this challenge (called from main.c)
 *
 *  REQUIRED ELEMENTS - WHERE TO FIND THEM (search for the [TAGS])
 *    [STRUCT]          Operation (in compte.h) and TestCase (section 8)
 *    [LISTE CHAINEE]   list of Operation nodes (section 3, used in 5 and 7)
 *                      list of TestCase nodes (section 8)
 *    [POINTEUR]        malloc/free, Operation **head, int *res,
 *                      const int *nums, Player **ranking ...
 *    Not used in this file: stack, queue, tree.
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * 1. INCLUDES AND CONSTANTS
 * --------------------------------------------------------------------- */
#include <stdio.h>      /* printf, fgets, fopen ...                      */
#include <stdlib.h>     /* malloc, free, rand, system                    */
#include <time.h>       /* time() : used to mix the random numbers       */
#include <string.h>     /* strlen, strcmp, memmove ...                   */
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows    */
#endif
#include "compte.h"     /* our own header: the Operation struct, etc.    */

#define MAX_NUMBERS 6       /* the game always starts with 6 numbers     */
#define MAX_PATH_LEN 260    /* longest file path we accept (Windows size)*/
#define BOX_WIDTH 46        /* width of the title boxes on screen        */

/* How to compile and run the player's program (bonus mode only).
 * #ifdef _WIN32 means "if we are compiling on Windows". */
#define COMPILER "gcc"      /* if gcc is not in your PATH, write its full path */
#ifdef _WIN32
  #define EXE_FILE   "soumission.exe"
  #define RUN_CMD    "soumission.exe < test_in.txt > test_out.txt"
#else
  #define EXE_FILE   "soumission"
  #define RUN_CMD    "timeout 3 ./soumission < test_in.txt > test_out.txt"   /* 3 s limit */
#endif


/* ---------------------------------------------------------------------
 * 2. SCREEN HELPERS (colors and title boxes)
 * --------------------------------------------------------------------- */

/* The colors we use. Each name says WHEN we use it. */
enum {
    C_NORMAL,   /* plain text (default console color) */
    C_TITLE,    /* titles and boxes   -> cyan   */
    C_GOOD,     /* success messages   -> green  */
    C_BAD,      /* errors, failures   -> red    */
    C_INFO,     /* hints, target      -> yellow */
    C_NUMBER    /* the numbers of the game -> bright white */
};

/* Changes the color of everything printed AFTER this call.
 * On Windows we use the system function SetConsoleTextAttribute.
 * Elsewhere (Linux, Mac) we use "ANSI codes" (special text sequences). */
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

/* Prints a title centered in a box, like:
 *   +============================================+
 *   |            LE COMPTE EST BON               |
 *   +============================================+
 * 'text' is a pointer to the characters to display. */
static void print_title(const char *text, int color)
{
    int len = (int) strlen(text);
    int left = (BOX_WIDTH - 2 - len) / 2;            /* spaces on the left  */
    int right = BOX_WIDTH - 2 - len - left;          /* spaces on the right */
    if (left < 0) { left = 0; right = 0; }           /* text too long: no padding */

    set_color(color);
    printf("\n+");
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n|%*s%s%*s|\n+", left, "", text, right, "");   /* %*s = spaces */
    for (int i = 0; i < BOX_WIDTH - 2; i++) printf("=");
    printf("+\n");
    set_color(C_NORMAL);
}


/* ---------------------------------------------------------------------
 * 3. LINKED LIST OF OPERATIONS
 *
 * [LISTE CHAINEE] A linked list is a chain of boxes ("nodes").
 * [STRUCT] Each node is a struct Operation (defined in compte.h): it
 * holds one step such as 25 * 5 = 125 and a pointer 'next' to the
 * following node. The last node has next == NULL.
 * We use it to store the solution step by step.
 * --------------------------------------------------------------------- */

/* [STRUCT] [POINTEUR]
 * Creates ONE node in memory (malloc) and fills it. Returns its address
 * (a pointer), or NULL if the computer has no memory left. */
static Operation *new_operation(int a, char op, int b, int result)
{
    Operation *node = malloc(sizeof(Operation));   /* ask for memory */
    if (node == NULL) {
        set_color(C_BAD);
        printf("Erreur : memoire insuffisante\n");
        set_color(C_NORMAL);
        return NULL;
    }
    node->a = a;            /* node->a is the same as (*node).a */
    node->op = op;
    node->b = b;
    node->result = result;
    node->next = NULL;      /* for now it points to nothing */
    return node;
}

/* [LISTE CHAINEE] [POINTEUR]
 * Adds a node at the FRONT of the list.
 * 'head' is a pointer to the pointer to the first node (that is why
 * there are two stars **): we must be able to CHANGE which node is first. */
static void push_front(Operation **head, int a, char op, int b, int result)
{
    Operation *node = new_operation(a, op, b, result);
    if (node == NULL) return;
    node->next = *head;     /* the new node points to the old first node */
    *head = node;           /* the new node becomes the first one */
}

/* [LISTE CHAINEE] [POINTEUR]
 * Adds a node at the END of the list, so the steps keep their order. */
static void push_back(Operation **head, int a, char op, int b, int result)
{
    Operation *node = new_operation(a, op, b, result);
    if (node == NULL) return;
    if (*head == NULL) {            /* empty list: the node is the first one */
        *head = node;
    } else {
        Operation *cur = *head;     /* walk along the list to the last node */
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = node;           /* attach the new node after the last */
    }
}

/* [LISTE CHAINEE]
 * Prints every step of the list, from first to last. */
void show_solution(const Operation *solution)
{
    for (const Operation *p = solution; p != NULL; p = p->next) {
        printf("    %d %c %d = %d\n", p->a, p->op, p->b, p->result);
    }
}

/* [LISTE CHAINEE] [POINTEUR]
 * Gives all the nodes back to the computer (free) so no memory is lost. */
void free_solution(Operation **solution)
{
    Operation *cur = *solution;
    while (cur != NULL) {
        Operation *next = cur->next;    /* remember the next one BEFORE freeing */
        free(cur);
        cur = next;
    }
    *solution = NULL;                   /* the list is now empty */
}


/* ---------------------------------------------------------------------
 * 4. RULES OF THE GAME
 * --------------------------------------------------------------------- */

/* [POINTEUR]
 * Checks whether "x op y" is allowed. If yes, it stores the answer in *res
 * and returns 1. If not, it returns 0.
 * Rules: a subtraction must stay positive, a division must be exact.
 * 'res' is a pointer: the function writes the answer into the caller's
 * variable. */
static int apply(int x, char op, int y, int *res)
{
    switch (op) {
        case '+': *res = x + y; return 1;
        case '-': if (x - y > 0) { *res = x - y; return 1; } return 0;
        case '*': *res = x * y; return 1;
        case '/': if (y != 0 && x % y == 0) { *res = x / y; return 1; } return 0;
    }
    return 0;   /* unknown operator */
}


/* ---------------------------------------------------------------------
 * 5. AUTOMATIC SOLVER (backtracking)
 *
 * Idea: try every pair of numbers with every operation. Replace the pair
 * by the result and call solve() again on the smaller list (recursion).
 * If it leads nowhere, go back and try something else (backtracking).
 * Returns 1 if a solution exists; the steps are stored in *solution.
 * [POINTEUR] 'nums' is a pointer to an array; 'solution' is a pointer to
 * the head pointer of the [LISTE CHAINEE] where the steps are stored.
 * --------------------------------------------------------------------- */
int solve(const int *nums, int count, int target, Operation **solution)
{
    const char ops[4] = { '+', '-', '*', '/' };

    /* Stop case 1: the target is already in the list -> solved. */
    for (int i = 0; i < count; i++) {
        if (nums[i] == target) return 1;
    }
    /* Stop case 2: fewer than 2 numbers left -> nothing to combine. */
    if (count < 2) return 0;

    /* Try every pair (i, j) of numbers... */
    for (int i = 0; i < count; i++) {
        for (int j = i + 1; j < count; j++) {
            /* put the bigger number first, so subtraction stays positive */
            int x = nums[i] >= nums[j] ? nums[i] : nums[j];
            int y = nums[i] >= nums[j] ? nums[j] : nums[i];

            /* ...with every operation */
            for (int k = 0; k < 4; k++) {
                int res;
                /* multiplying or dividing by 1 changes nothing: skip it */
                if ((ops[k] == '*' || ops[k] == '/') && y == 1) continue;
                if (!apply(x, ops[k], y, &res)) continue;   /* not allowed */

                /* build the new list: all numbers except i and j, plus res */
                int next[MAX_NUMBERS];
                int n = 0;
                for (int m = 0; m < count; m++) {
                    if (m != i && m != j) next[n++] = nums[m];
                }
                next[n++] = res;

                /* recursion: can we solve the smaller problem? */
                if (solve(next, n, target, solution)) {
                    /* yes: add our step at the FRONT, so that the steps
                     * end up in the right order (first step first). */
                    push_front(solution, x, ops[k], y, res);
                    return 1;
                }
            }
        }
    }
    return 0;   /* nothing worked */
}


/* ---------------------------------------------------------------------
 * 6. PUZZLE GENERATION AND SMALL HELPERS
 * --------------------------------------------------------------------- */

/* [POINTEUR]
 * Draws 6 numbers like the real TV game, plus a target.
 * 'nums' and 'target' are pointers: the function fills the caller's
 * variables. It retries until the solver confirms the puzzle is solvable. */
static void make_puzzle(int *nums, int *target)
{
    /* the pool of tiles of the real game: two of each 1..10, plus 25 50 75 100 */
    const int pool[24] = { 1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,25,50,75,100 };
    int used[24];               /* used[r] = 1 if tile r was already drawn */
    Operation *check = NULL;    /* temporary [LISTE CHAINEE] for the solver */

    do {
        free_solution(&check);
        for (int i = 0; i < 24; i++) used[i] = 0;
        for (int i = 0; i < MAX_NUMBERS; i++) {
            int r;
            do { r = rand() % 24; } while (used[r]);   /* draw an unused tile */
            used[r] = 1;
            nums[i] = pool[r];
        }
        *target = 100 + rand() % 900;                  /* target in 100..999 */
    } while (!solve(nums, MAX_NUMBERS, *target, &check));
    free_solution(&check);
}

/* Prints the numbers still available and the target, nicely. */
static void show_numbers(const int *nums, int count, int target)
{
    printf("\n");
    set_color(C_NORMAL);
    printf("  Nombres : ");
    set_color(C_NUMBER);
    for (int i = 0; i < count; i++) printf("[%3d] ", nums[i]);
    set_color(C_NORMAL);
    printf("\n  Cible   : ");
    set_color(C_INFO);
    printf("%d\n", target);
    set_color(C_NORMAL);
}

/* [POINTEUR]
 * Looks for 'value' in nums, ignoring position 'skip'.
 * Returns its position, or -1 if it is not there.
 * ('skip' lets us find a second "5" when the player types "5 + 5"). */
static int find_number(const int *nums, int count, int value, int skip)
{
    for (int i = 0; i < count; i++) {
        if (i != skip && nums[i] == value) return i;
    }
    return -1;
}


/* ---------------------------------------------------------------------
 * 7. PLAYING BY HAND (MAIN MODE)
 *
 * The player types operations like "25 * 5". The program checks them,
 * updates the list of numbers, and gives points when the target is hit.
 * [POINTEUR] 'ranking' is a pointer to the ranking list (to add points).
 * --------------------------------------------------------------------- */
static void play_by_hand(Player **ranking, const char *player_name)
{
    /* --- variables of the game --- */
    int nums[MAX_NUMBERS];           /* the numbers currently available     */
    int count = MAX_NUMBERS;         /* how many numbers are left           */
    int target;                      /* the number to reach                 */
    int ops_used = 0;                /* operations the player has done      */
    int errors = 0;                  /* mistakes (bad format, forbidden...) */
    int hints = 0;                   /* hints used (each one costs points)  */
    int won = 0, gave_up = 0;        /* 1 = yes, 0 = no                     */
    Operation *mine = NULL;          /* [LISTE CHAINEE] the player's solution */
    char line[100];                  /* what the player types               */

    /* --- block A: short explanation of the game --- */
    print_title("LE COMPTE EST BON", C_TITLE);
    printf("  BUT : atteindre la CIBLE avec les nombres donnes.\n");
    printf("  Tapez une operation, par exemple :  25 * 5\n");
    printf("  Regles : chaque nombre 1 fois, pas de resultat\n");
    printf("           negatif, divisions exactes.\n");
    printf("  [h] indice (-10 pts)      [q] abandonner\n");
    printf("  Score : 30 pts, -10 par indice (minimum 5).\n");

    /* --- block B: prepare the puzzle --- */
    srand((unsigned) time(NULL));   /* mix the random generator (time = seed) */
    make_puzzle(nums, &target);     /* [POINTEUR] we pass the ADDRESSES */
    time_t start = time(NULL);      /* start of the chrono */

    /* --- block C: main loop, one turn per round --- */
    while (!won && !gave_up) {
        show_numbers(nums, count, target);
        printf("\n  > Votre operation : ");
        fflush(stdout);             /* make sure the text is shown before waiting */
        if (fgets(line, sizeof(line), stdin) == NULL) { gave_up = 1; break; }

        if (line[0] == 'q' || line[0] == 'Q') {
            /* C1: the player gives up */
            gave_up = 1;

        } else if (line[0] == 'h' || line[0] == 'H') {
            /* C2: the player asks for a hint: we call the solver and show
             * only its FIRST step. */
            Operation *hint = NULL;
            if (solve(nums, count, target, &hint) && hint != NULL) {
                set_color(C_INFO);
                printf("  [?] Indice : %d %c %d = %d   (-10 points)\n",
                       hint->a, hint->op, hint->b, hint->result);
                set_color(C_NORMAL);
                hints++;
            } else {
                set_color(C_BAD);
                printf("  [X] Plus de solution possible depuis cette position.\n");
                set_color(C_NORMAL);
            }
            free_solution(&hint);

        } else {
            /* C3: the player typed an operation like "25 * 5" */
            int a, b, res, i, j;
            char op;

            /* read the 3 parts: number, operator, number */
            if (sscanf(line, " %d %c %d", &a, &op, &b) != 3) {
                set_color(C_BAD);
                printf("  [X] Format invalide. Exemple : 25 * 5\n");
                set_color(C_NORMAL);
                errors++;
                continue;           /* go back to the top of the loop */
            }

            /* check that the player really HAS both numbers */
            i = find_number(nums, count, a, -1);
            j = (i < 0) ? -1 : find_number(nums, count, b, i);

            if (i < 0 || j < 0) {
                set_color(C_BAD);
                printf("  [X] Vous n'avez pas ces nombres (chacun ne s'utilise qu'une fois).\n");
                set_color(C_NORMAL);
                errors++;
            } else if (!apply(a, op, b, &res)) {
                set_color(C_BAD);
                printf("  [X] Operation interdite (negatif, division non exacte ou operateur inconnu).\n");
                set_color(C_NORMAL);
                errors++;
            } else {
                /* the operation is valid */
                set_color(C_GOOD);
                printf("  [+] %d %c %d = %d\n", a, op, b, res);
                set_color(C_NORMAL);
                push_back(&mine, a, op, b, res);    /* [LISTE CHAINEE] remember this step */
                ops_used++;

                /* remove the two numbers used, add the result */
                int next[MAX_NUMBERS];
                int n = 0;
                for (int m = 0; m < count; m++) {
                    if (m != i && m != j) next[n++] = nums[m];
                }
                next[n++] = res;
                for (int m = 0; m < n; m++) nums[m] = next[m];
                count = n;

                if (res == target) won = 1;                /* target reached! */
                else if (count < 2) gave_up = 1;           /* nothing left to combine */
            }
        }
    }

    /* --- block D: end of the game, show the result --- */
    int seconds = (int) difftime(time(NULL), start);       /* elapsed time */
    if (won) {
        print_title("VICTOIRE !", C_GOOD);
        set_color(C_GOOD);
        printf("  Bravo %s ! Cible %d atteinte en %d operations (%d s).\n",
               player_name, target, ops_used, seconds);
        set_color(C_NORMAL);
        printf("\n  Votre solution :\n");
        show_solution(mine);

        /* score: 30 points, minus 10 per hint, but never below 5 */
        int points = 30 - 10 * hints;
        if (points < 5) points = 5;
        printf("\n  Erreurs : %d  |  Indices : %d\n", errors, hints);
        set_color(C_GOOD);
        printf("  Score : +%d points (30 max, -10 par indice)\n", points);
        set_color(C_NORMAL);
        add_score(ranking, player_name, points);    /* update the ranking list */
    } else {
        print_title("PARTIE TERMINEE", C_BAD);
        printf("  Cible %d non atteinte. Courage, rejouez !\n", target);
    }
    free_solution(&mine);       /* give the memory back */
}


/* ---------------------------------------------------------------------
 * 8. BONUS: THE JUDGE
 *
 * The player writes their OWN C program that solves the puzzle. We
 * compile it, run it on several test cases, and check what it prints.
 * --------------------------------------------------------------------- */

/* [STRUCT] + [LISTE CHAINEE]
 * One test case = 6 numbers + a target. The test cases form a linked
 * list too (same idea as the Operation list): 'next' is a [POINTEUR]
 * to the following test case. */
typedef struct TestCase {
    int nums[MAX_NUMBERS];
    int target;
    struct TestCase *next;
} TestCase;

/* [LISTE CHAINEE] [POINTEUR]
 * Adds a test case at the end of the list. */
static void add_test(TestCase **head, const int *nums, int target)
{
    TestCase *node = malloc(sizeof(TestCase));
    if (node == NULL) return;
    for (int i = 0; i < MAX_NUMBERS; i++) node->nums[i] = nums[i];
    node->target = target;
    node->next = NULL;
    if (*head == NULL) {
        *head = node;
    } else {
        TestCase *cur = *head;
        while (cur->next != NULL) cur = cur->next;
        cur->next = node;
    }
}

/* [LISTE CHAINEE] [POINTEUR]
 * Frees the whole list of test cases. */
static void free_tests(TestCase **head)
{
    TestCase *cur = *head;
    while (cur != NULL) {
        TestCase *next = cur->next;
        free(cur);
        cur = next;
    }
    *head = NULL;
}

/* [LISTE CHAINEE]
 * Builds the 5 fixed test cases (each row = 6 numbers, then the target). */
static TestCase *build_tests(void)
{
    static const int data[5][MAX_NUMBERS + 1] = {
        { 2, 3, 5, 7, 10, 25,  133 },     /* the example of the project */
        { 1, 4, 6, 8, 9, 10,   231 },
        { 50, 75, 100, 2, 3, 4, 952 },
        { 5, 5, 7, 8, 25, 100, 444 },
        { 3, 6, 7, 9, 10, 75,  617 }
    };
    TestCase *list = NULL;
    for (int t = 0; t < 5; t++) add_test(&list, data[t], data[t][MAX_NUMBERS]);
    return list;
}

/* Reads what the player's program printed and replays it step by step,
 * exactly like play_by_hand does. Returns 1 if the target is reached with
 * only valid steps, otherwise 0 (and prints the reason). */
static int check_output(const TestCase *tc, const char *filename)
{
    FILE *f = fopen(filename, "r");
    char line[200];
    int nums[MAX_NUMBERS];
    int count = MAX_NUMBERS;
    int reached = 0, lineno = 0;

    if (f == NULL) { printf("    sortie illisible\n"); return 0; }
    for (int i = 0; i < MAX_NUMBERS; i++) nums[i] = tc->nums[i];
    /* the target might already be among the starting numbers */
    for (int i = 0; i < count; i++) if (nums[i] == tc->target) reached = 1;

    while (!reached && fgets(line, sizeof(line), f) != NULL) {
        int a, b, res, i, j;
        char op;
        lineno++;
        if (line[0] == '\n' || line[0] == '\r') continue;      /* empty line: ignore */
        if (sscanf(line, " %d %c %d", &a, &op, &b) != 3) {
            printf("    ligne %d : format invalide (attendu : a op b)\n", lineno);
            fclose(f); return 0;
        }
        i = find_number(nums, count, a, -1);
        j = (i < 0) ? -1 : find_number(nums, count, b, i);
        if (i < 0 || j < 0) {
            printf("    ligne %d : nombre indisponible (%d %c %d)\n", lineno, a, op, b);
            fclose(f); return 0;
        }
        if (!apply(a, op, b, &res)) {
            printf("    ligne %d : operation interdite (%d %c %d)\n", lineno, a, op, b);
            fclose(f); return 0;
        }
        int next[MAX_NUMBERS], n = 0;
        for (int m = 0; m < count; m++) if (m != i && m != j) next[n++] = nums[m];
        next[n++] = res;
        for (int m = 0; m < n; m++) nums[m] = next[m];
        count = n;
        if (res == tc->target) reached = 1;
    }
    fclose(f);
    if (!reached) printf("    la cible %d n'est pas atteinte\n", tc->target);
    return reached;
}

/* Runs the compiled program on ONE test case. Returns 1 if it passes.
 * How: we write the test in test_in.txt, run the program with that file
 * as input, and its output goes to test_out.txt. */
static int run_one_test(const TestCase *tc)
{
    FILE *in = fopen("test_in.txt", "w");
    if (in == NULL) { printf("    impossible d'ecrire test_in.txt\n"); return 0; }
    for (int i = 0; i < MAX_NUMBERS; i++) fprintf(in, "%d ", tc->nums[i]);
    fprintf(in, "\n%d\n", tc->target);
    fclose(in);

    remove("test_out.txt");
    if (system(RUN_CMD) != 0) {     /* system() runs a command line */
        printf("    le programme a plante ou depasse 3 secondes\n");
        return 0;
    }
    return check_output(tc, "test_out.txt");
}

/* Compiles the player's .c file with gcc. Returns 1 if it worked.
 * Compiler messages go to compile_log.txt, so we can show them if it fails. */
static int compile_submission(const char *path)
{
    char cmd[2 * MAX_PATH_LEN + 100];
    FILE *check = fopen(path, "r");
    if (check == NULL) {
        printf("Fichier introuvable : %s\n", path);
        return 0;
    }
    fclose(check);

    remove(EXE_FILE);               /* delete any old program first */
#ifdef _WIN32
    /* cmd.exe needs one extra pair of quotes around the whole command */
    snprintf(cmd, sizeof(cmd), "\"%s \"%s\" -o %s 2> compile_log.txt\"", COMPILER, path, EXE_FILE);
#else
    snprintf(cmd, sizeof(cmd), "%s \"%s\" -o %s 2> compile_log.txt", COMPILER, path, EXE_FILE);
#endif
    system(cmd);

    /* if the .exe now exists, the compilation worked */
    FILE *exe = fopen(EXE_FILE, "rb");
    if (exe == NULL) {
        set_color(C_BAD);
        printf("  [X] ERREUR DE COMPILATION. Messages du compilateur :\n");
        set_color(C_NORMAL);
        FILE *log = fopen("compile_log.txt", "r");
        char line[200];
        int n = 0;
        if (log != NULL) {
            while (n < 12 && fgets(line, sizeof(line), log) != NULL) { printf("  %s", line); n++; }
            fclose(log);
        }
        if (n == 0) printf("  (aucun message : verifiez que '%s' est installe et dans le PATH)\n", COMPILER);
        return 0;
    }
    fclose(exe);
    return 1;
}

/* The whole bonus mode: explains the mission, asks for the file path,
 * compiles, tests, and gives points if all tests pass. */
static void submit_c_file(Player **ranking, const char *player_name)
{
    char path[MAX_PATH_LEN];
    int attempts = 0;
    TestCase *tests = build_tests();            /* [LISTE CHAINEE] of test cases */
    int total = 0;
    for (const TestCase *t = tests; t != NULL; t = t->next) total++;   /* walk the list */

    print_title("BONUS : ECRIVEZ LE CODE", C_INFO);
    printf("  Ecrivez un programme C qui :\n");
    printf("   - lit 6 entiers puis la cible (entree standard)\n");
    printf("   - affiche une operation par ligne :  a op b\n");
    printf("     (exemple : 25 * 5) jusqu'a atteindre la cible\n");
    printf("  Regles : chaque nombre 1 fois, pas de negatif,\n");
    printf("           divisions exactes.\n");
    printf("  Test sur %d cas, 3 secondes maximum par cas.\n", total);

    for (;;) {      /* loop until the player succeeds or types 0 */
        printf("\n  > Chemin de votre fichier .c (0 = retour) : ");
        fflush(stdout);
        if (fgets(path, sizeof(path), stdin) == NULL) break;
        path[strcspn(path, "\r\n")] = '\0';     /* remove the Enter at the end */
        if (path[0] == '\0') continue;
        if (strcmp(path, "0") == 0) break;

        /* Windows "Copy as path" puts quotes around the path: remove them */
        size_t len = strlen(path);
        if (len >= 2 && path[0] == '"' && path[len - 1] == '"') {
            memmove(path, path + 1, len - 2);
            path[len - 2] = '\0';
        }
        if (strchr(path, '"') != NULL) { printf("  Chemin invalide (guillemets).\n"); continue; }

        FILE *exists = fopen(path, "r");
        if (exists == NULL) { printf("  Fichier introuvable : %s\n", path); continue; }
        fclose(exists);

        attempts++;                     /* only real files count as an attempt */
        printf("  Compilation...\n");
        if (!compile_submission(path)) continue;

        /* run every test case and count the successes */
        int passed = 0, n = 0;
        for (const TestCase *t = tests; t != NULL; t = t->next) {
            n++;
            printf("  Test %d/%d (cible %d) : ", n, total, t->target);
            fflush(stdout);
            if (run_one_test(t)) {
                set_color(C_GOOD);
                printf("OK\n");
                passed++;
            } else {
                set_color(C_BAD);
                printf("    -> ECHEC\n");
            }
            set_color(C_NORMAL);
        }

        printf("\n  Resultat : %d/%d tests reussis (tentative %d).\n", passed, total, attempts);
        if (passed == total) {
            /* 40 points on the first try, 5 fewer for each extra attempt */
            int points = 40 - 5 * (attempts - 1);
            if (points < 10) points = 10;
            print_title("BONUS REUSSI !", C_GOOD);
            set_color(C_GOOD);
            printf("  Bravo %s ! Score : +%d points (40 max, -5 par tentative en plus).\n", player_name, points);
            set_color(C_NORMAL);
            add_score(ranking, player_name, points);
            break;
        }
        printf("  Corrigez votre programme et soumettez-le a nouveau.\n");
    }
    free_tests(&tests);                 /* give the memory back */
}


/* ---------------------------------------------------------------------
 * 9. ENTRY POINT OF THIS CHALLENGE (called from main.c)
 * --------------------------------------------------------------------- */
void run_compte_est_bon(Player **ranking, const char *player_name)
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
    printf("  Voulez-vous ecrire un programme C qui resout\n");
    printf("  ce jeu ? Nous le testerons pour vous.\n");
    printf("\n  > Votre reponse (o/n) : ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) != NULL && (line[0] == 'o' || line[0] == 'O')) {
        submit_c_file(ranking, player_name);
    }
}
