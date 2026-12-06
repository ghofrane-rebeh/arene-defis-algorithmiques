/* =====================================================================
 *  robots.c - the "Course de Robots" challenge (shortest path in a maze)
 *
 *  SECTIONS OF THIS FILE
 *    1. Includes and constants
 *    2. Screen helpers (colors, titles)
 *    3. The mazes (data)
 *    4. The queue (file) - used by the search
 *    5. The stack (pile) - used to rebuild the path
 *    6. Geometry and the shortest-path search
 *    7. Checking the player's moves and drawing the maze
 *    8. Playing by hand (MAIN MODE: gives points)
 *    9. Bonus: the judge that tests the player's own C program
 *   10. Entry point of this challenge (called from main.c)
 *
 *  REQUIRED ELEMENTS - WHERE TO FIND THEM (search for the [TAGS])
 *    [STRUCT]          Maze, QNode, Queue, SNode
 *    [LISTE CHAINEE]   the queue and the stack are both built from
 *                      nodes linked by pointers
 *    [FILE]            the queue: enqueue / dequeue (section 4),
 *                      used by the breadth-first search (section 6)
 *    [PILE]            the stack: push_move / pop_move (section 5),
 *                      used to put the path back in the right order
 *    [POINTEUR]        Queue *q, SNode **top, int *r, const Maze *m ...
 *    Not used in this file: tree.
 * ===================================================================== */


/* ---------------------------------------------------------------------
 * 1. INCLUDES AND CONSTANTS
 * --------------------------------------------------------------------- */
#include <stdio.h>      /* printf, fgets, fopen ...                      */
#include <stdlib.h>     /* malloc, free, rand                            */
#include <string.h>     /* strlen, strcpy                                */
#include <time.h>       /* time() : used to mix the random numbers       */
#include <ctype.h>      /* toupper : turns 'e' into 'E'                  */
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows    */
#endif
#include "robots.h"     /* our own header                                */
#include "judge.h"      /* helpers to compile and run the player's code  */

#define MAX_SIDE 10     /* a maze is at most 10 x 10                     */
#define MAX_MOVES 200   /* longest path we store                         */
#define BOX_WIDTH 46    /* width of the title boxes on screen            */


/* ---------------------------------------------------------------------
 * 2. SCREEN HELPERS (colors and title boxes)
 * --------------------------------------------------------------------- */

/* The colors we use. Each name says WHEN we use it. */
enum {
    C_NORMAL,   /* plain text (default console color) */
    C_TITLE,    /* titles, boxes, maze walls -> cyan   */
    C_GOOD,     /* success, the robot's route -> green  */
    C_BAD,      /* errors, failures           -> red    */
    C_INFO,     /* info, start S and end E    -> yellow */
    C_NUMBER    /* bright white (not used here) */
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
 * 3. THE MAZES
 * --------------------------------------------------------------------- */

/* [STRUCT]
 * A maze: '#' wall, '.' free, 'S' start, 'E' end.
 * 'grid' is an array of pointers to text lines (one per row). */
typedef struct {
    int rows, cols;
    const char *grid[MAX_SIDE];     /* [POINTEUR] each row is a pointer to a text */
} Maze;

static const Maze MAZES[5] = {
    { 5, 5, { "S....",
              ".###.",
              "...#.",
              ".#...",
              "...#E" } },
    { 6, 6, { "S.#...",
              ".#..#.",
              ".#.##.",
              "...#..",
              ".#...#",
              ".#.#.E" } },
    { 3, 7, { "S......",
              ".......",
              "......E" } },
    { 7, 7, { "S.....#",
              "#####.#",
              "......#",
              ".#####.",
              ".....#.",
              "####.#.",
              "E....#." } },
    { 8, 8, { "S....#..",
              "....#.#.",
              ".#..#.#.",
              ".###.#..",
              "...#....",
              "#.....##",
              "....#...",
              ".......E" } }
};


/* ---------------------------------------------------------------------
 * 4. THE QUEUE (FILE): first in, first out. Used by the search.
 *
 * [FILE] A queue works like a line at a shop: the first person who
 * arrives is the first one served. We add at the REAR and take from the
 * FRONT. [LISTE CHAINEE] It is built from nodes linked by pointers.
 * --------------------------------------------------------------------- */

/* [STRUCT] One node of the queue = one cell of the maze (row, column). */
typedef struct QNode {
    int r, c;
    struct QNode *next;     /* [POINTEUR] the node behind this one */
} QNode;

/* [STRUCT] The queue itself: a pointer to the front and one to the rear. */
typedef struct {
    QNode *front;       /* where we take elements out */
    QNode *rear;        /* where we put elements in */
} Queue;

/* [FILE] [POINTEUR]
 * enqueue = add a cell at the REAR of the queue. */
static void enqueue(Queue *q, int r, int c)
{
    QNode *node = malloc(sizeof(QNode));            /* ask for memory */
    if (node == NULL) return;
    node->r = r; node->c = c; node->next = NULL;
    if (q->rear == NULL) q->front = node;           /* queue was empty */
    else q->rear->next = node;                      /* attach behind the last one */
    q->rear = node;
}

/* [FILE] [POINTEUR]
 * dequeue = take the cell at the FRONT. The cell is written into *r and *c
 * (pointers to the caller's variables). Returns 0 if the queue is empty. */
static int dequeue(Queue *q, int *r, int *c)
{
    if (q->front == NULL) return 0;                 /* empty */
    QNode *old = q->front;
    *r = old->r; *c = old->c;
    q->front = old->next;                           /* the next one becomes the front */
    if (q->front == NULL) q->rear = NULL;
    free(old);                                      /* give the memory back */
    return 1;
}


/* ---------------------------------------------------------------------
 * 5. THE STACK (PILE): last in, first out. Rebuilds the path.
 *
 * [PILE] A stack works like a pile of plates: we add and remove only at
 * the TOP. We use it to reverse the moves: the search finds them from
 * the end back to the start, and the stack gives them back start-first.
 * --------------------------------------------------------------------- */

/* [STRUCT] + [LISTE CHAINEE] One node of the stack = one move (N, S, E, O). */
typedef struct SNode {
    char move;
    struct SNode *next;     /* [POINTEUR] the node below */
} SNode;

/* [PILE] [POINTEUR]
 * push_move = put a move on TOP of the stack. 'top' is a pointer to the
 * pointer to the top node (two stars **) because it must CHANGE the top. */
static void push_move(SNode **top, char move)
{
    SNode *node = malloc(sizeof(SNode));
    if (node == NULL) return;
    node->move = move;
    node->next = *top;      /* the old top goes under the new one */
    *top = node;            /* the new node becomes the top */
}

/* [PILE] [POINTEUR]
 * pop_move = remove the top move and give it through *move.
 * Returns 0 if the stack is empty. */
static int pop_move(SNode **top, char *move)
{
    if (*top == NULL) return 0;
    SNode *old = *top;
    *move = old->move;
    *top = old->next;
    free(old);
    return 1;
}


/* ---------------------------------------------------------------------
 * 6. GEOMETRY AND THE SHORTEST-PATH SEARCH
 * --------------------------------------------------------------------- */

/* The 4 directions: N (up), S (down), E (right), O (left).
 * DR = change of row, DC = change of column, DIR = the letter. */
static const int DR[4] = { -1, 1, 0, 0 };
static const int DC[4] = { 0, 0, 1, -1 };
static const char DIR[4] = { 'N', 'S', 'E', 'O' };

/* Returns the index (0..3) of a move letter, or -1 if it is not N S E O. */
static int direction_index(char move)
{
    for (int i = 0; i < 4; i++) if (DIR[i] == move) return i;
    return -1;
}

/* [POINTEUR] Finds the cell containing 'what' ('S' or 'E'); writes its
 * position into *r and *c. */
static void find_cell(const Maze *m, char what, int *r, int *c)
{
    for (int i = 0; i < m->rows; i++)
        for (int j = 0; j < m->cols; j++)
            if (m->grid[i][j] == what) { *r = i; *c = j; }
}

/* Breadth-first search: finds the SHORTEST path. Returns its length (or -1)
 * and writes the moves in 'path'.
 * Idea: explore the maze in circles around S, using the [FILE] (queue):
 * cells close to S are served before cells far from S. Each cell
 * remembers the move used to arrive there. Then we walk back from E to S
 * and use the [PILE] (stack) to turn the moves around. */
static int shortest_path(const Maze *m, char *path)
{
    int dist[MAX_SIDE][MAX_SIDE], from[MAX_SIDE][MAX_SIDE];
    int sr = 0, sc = 0, er = 0, ec = 0;
    Queue q = { NULL, NULL };           /* [FILE] empty queue */

    find_cell(m, 'S', &sr, &sc);
    find_cell(m, 'E', &er, &ec);
    for (int i = 0; i < m->rows; i++)
        for (int j = 0; j < m->cols; j++) dist[i][j] = -1;    /* -1 = not visited */

    dist[sr][sc] = 0;
    enqueue(&q, sr, sc);                /* [FILE] start from S */
    int r, c;
    while (dequeue(&q, &r, &c)) {       /* [FILE] take the next cell in line */
        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d], nc = c + DC[d];
            if (nr < 0 || nc < 0 || nr >= m->rows || nc >= m->cols) continue;  /* outside */
            if (m->grid[nr][nc] == '#' || dist[nr][nc] != -1) continue;        /* wall / seen */
            dist[nr][nc] = dist[r][c] + 1;
            from[nr][nc] = d;                   /* the move used to arrive here */
            enqueue(&q, nr, nc);                /* [FILE] it will be served later */
        }
    }
    while (dequeue(&q, &r, &c)) { }             /* empty the queue (free memory) */

    if (dist[er][ec] == -1) return -1;          /* E cannot be reached */

    /* walk back from E to S pushing the moves: the stack reverses their order */
    SNode *stack = NULL;                        /* [PILE] empty stack */
    r = er; c = ec;
    while (r != sr || c != sc) {
        int d = from[r][c];
        push_move(&stack, DIR[d]);              /* [PILE] last move goes in first */
        r -= DR[d];
        c -= DC[d];
    }
    int n = 0;
    char mv;
    while (pop_move(&stack, &mv)) path[n++] = mv;   /* [PILE] first move comes out first */
    path[n] = '\0';
    return n;
}


/* ---------------------------------------------------------------------
 * 7. CHECKING THE PLAYER'S MOVES AND DRAWING THE MAZE
 * --------------------------------------------------------------------- */

/* Checks the player's moves, one by one. Returns the number of moves needed
 * to reach E, or -1 (with a message). 'shown' receives the maze drawn with
 * the route ('*' on every cell the robot crossed). */
static int check_moves(const Maze *m, const char *moves, char shown[MAX_SIDE][MAX_SIDE + 1])
{
    int r = 0, c = 0, steps = 0;
    find_cell(m, 'S', &r, &c);
    for (int i = 0; i < m->rows; i++) strcpy(shown[i], m->grid[i]);

    for (int i = 0; moves[i] != '\0'; i++) {
        if (moves[i] == ' ' || moves[i] == '\n' || moves[i] == '\r') continue;
        int d = direction_index(moves[i]);
        if (d < 0) {
            set_color(C_BAD);
            printf("    [X] caractere invalide '%c' (seulement N, S, E, O)\n", moves[i]);
            set_color(C_NORMAL);
            return -1;
        }
        r += DR[d]; c += DC[d]; steps++;
        if (r < 0 || c < 0 || r >= m->rows || c >= m->cols) {
            set_color(C_BAD);
            printf("    [X] mouvement %d : le robot sort de la grille\n", steps);
            set_color(C_NORMAL);
            return -1;
        }
        if (m->grid[r][c] == '#') {
            set_color(C_BAD);
            printf("    [X] mouvement %d : le robot rentre dans un mur\n", steps);
            set_color(C_NORMAL);
            return -1;
        }
        if (m->grid[r][c] == 'E') return steps;
        if (m->grid[r][c] == '.') shown[r][c] = '*';
    }
    set_color(C_BAD);
    printf("    [X] le robot n'est pas arrive a E\n");
    set_color(C_NORMAL);
    return -1;
}

/* Draws the maze in color: walls cyan, route green, S and E yellow. */
static void print_maze(char shown[MAX_SIDE][MAX_SIDE + 1], int rows)
{
    for (int i = 0; i < rows; i++) {
        printf("      ");
        for (int j = 0; shown[i][j] != '\0'; j++) {
            char ch = shown[i][j];
            if (ch == '#') set_color(C_TITLE);
            else if (ch == '*') set_color(C_GOOD);
            else if (ch == 'S' || ch == 'E') set_color(C_INFO);
            else set_color(C_NORMAL);
            printf("%c ", ch);          /* a space after each cell: squarer look */
        }
        set_color(C_NORMAL);
        printf("\n");
    }
}


/* ---------------------------------------------------------------------
 * 8. PLAYING BY HAND (MAIN MODE)
 *
 * A random maze is drawn. The player types the whole path (for example
 * EESSE), the program checks it. Points depend on how short the path is
 * compared to the best one found by the search.
 * [POINTEUR] 'ranking' is a pointer to the ranking list (to add points).
 * --------------------------------------------------------------------- */
static void play_by_hand(Player **ranking, const char *player_name)
{
    /* --- variables of the game --- */
    char line[200];                         /* what the player types        */
    char best[MAX_MOVES];                   /* the best path (from the search) */
    char shown[MAX_SIDE][MAX_SIDE + 1];     /* the maze drawn with the route */
    int steps = -1;                         /* moves used; -1 = not arrived  */
    int gave_up = 0;

    /* --- block A: short explanation of the game --- */
    print_title("COURSE DE ROBOTS", C_TITLE);
    printf("  Guidez le robot de S (depart) a E (arrivee).\n");
    printf("  Tapez tous les mouvements d'un coup, par exemple : EESSE\n");
    printf("  N = haut   S = bas   E = droite   O = gauche\n");
    printf("  Pas de mur, et ne sortez pas de la grille.\n");
    printf("  Plus votre chemin est court, plus vous gagnez.\n");
    printf("  [q] abandonner      Score : 30 pts max (minimum 5).\n");

    /* --- block B: pick a maze and compute the best path --- */
    srand((unsigned) time(NULL));
    const Maze *m = &MAZES[rand() % 5];     /* [POINTEUR] points to one maze */
    int optimal = shortest_path(m, best);   /* uses the [FILE] and the [PILE] */

    /* --- block C: main loop, one attempt per round --- */
    while (steps < 0 && !gave_up) {
        for (int i = 0; i < m->rows; i++) strcpy(shown[i], m->grid[i]);
        printf("\n");
        print_maze(shown, m->rows);
        printf("\n  > Vos mouvements : ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        if (line[0] == 'q' || line[0] == 'Q') { gave_up = 1; break; }
        if (line[0] == '\n' || line[0] == '\r') continue;     /* empty line: ask again */

        for (int i = 0; line[i] != '\0'; i++)                 /* 'e' -> 'E' */
            line[i] = (char) toupper((unsigned char) line[i]);

        steps = check_moves(m, line, shown);
        if (steps < 0) {                    /* failed: show how far the robot went */
            printf("\n");
            print_maze(shown, m->rows);
            printf("  Essayez encore !\n");
        }
    }

    /* --- block D: end of the game, show the result --- */
    if (steps >= 0) {
        /* score: 30 points scaled by (best length / your length), minimum 5 */
        int points = (int) (30.0 * optimal / steps + 0.5);
        if (points < 5) points = 5;
        printf("\n");
        print_maze(shown, m->rows);
        print_title("VICTOIRE !", C_GOOD);
        set_color(C_GOOD);
        printf("  Bravo %s ! Arrive en %d mouvements.\n", player_name, steps);
        set_color(C_NORMAL);
        if (steps == optimal) printf("  C'est le chemin le plus court possible !\n");
        else printf("  Le plus court faisait %d mouvements : %s\n", optimal, best);
        set_color(C_GOOD);
        printf("  Score : +%d points (30 max)\n", points);
        set_color(C_NORMAL);
        add_score(ranking, player_name, points);        /* update the ranking list */
    } else {
        print_title("PARTIE TERMINEE", C_BAD);
        printf("  Un chemin le plus court faisait %d mouvements :\n", optimal);
        printf("  %s\n", best);
        printf("  Courage, rejouez !\n");
    }
}


/* ---------------------------------------------------------------------
 * 9. BONUS: THE JUDGE
 *
 * The player submits a C program that finds the shortest path. We run it
 * on 5 mazes and compare its path with the best one from our search.
 * --------------------------------------------------------------------- */
static void submit_c_file(Player **ranking, const char *player_name)
{
    char path[JUDGE_PATH_LEN];

    print_title("BONUS : ECRIVEZ LE CODE", C_INFO);
    printf("  Ecrivez un programme C qui trouve le plus court chemin.\n");
    printf("  Il lit : une ligne 'R C' (lignes, colonnes), puis R\n");
    printf("  lignes de grille (# mur, . libre, S depart, E arrivee).\n");
    printf("  Il affiche les mouvements sur une ligne :\n");
    printf("  N (haut), S (bas), E (droite), O (gauche).\n");
    printf("  Exemple : EESSE\n");
    printf("  Plus votre chemin est court, plus vous avez de\n");
    printf("  points (50 max).\n");

    while (judge_ask_path(path)) {
        if (!judge_compile(path)) continue;

        double ratio_sum = 0;
        int valid = 0;
        for (int t = 0; t < 5; t++) {
            const Maze *m = &MAZES[t];
            char best[MAX_MOVES], moves[MAX_MOVES * 4] = "";
            char shown[MAX_SIDE][MAX_SIDE + 1];
            int optimal = shortest_path(m, best);

            /* write the maze in test_in.txt: it becomes the player's input */
            FILE *in = fopen("test_in.txt", "w");
            if (in == NULL) break;
            fprintf(in, "%d %d\n", m->rows, m->cols);
            for (int i = 0; i < m->rows; i++) fprintf(in, "%s\n", m->grid[i]);
            fclose(in);

            printf("  Labyrinthe %d/5 (chemin optimal : %d mouvements) : ", t + 1, optimal);
            fflush(stdout);
            if (!judge_run()) {
                set_color(C_BAD);
                printf("\n    le programme a plante ou depasse 3 secondes\n    -> ECHEC\n");
                set_color(C_NORMAL);
                continue;
            }
            FILE *out = fopen("test_out.txt", "r");
            if (out != NULL) {
                size_t len = fread(moves, 1, sizeof(moves) - 1, out);
                moves[len] = '\0';
                fclose(out);
            }
            int steps = check_moves(m, moves, shown);
            if (steps < 0) {
                set_color(C_BAD);
                printf("    -> ECHEC\n");
                set_color(C_NORMAL);
                continue;
            }
            double ratio = (double) optimal / steps;
            set_color(C_GOOD);
            printf("%d mouvements %s\n", steps, steps == optimal ? "(optimal !)" : "(trop long)");
            set_color(C_NORMAL);
            print_maze(shown, m->rows);
            ratio_sum += ratio;
            valid++;
        }

        printf("\n  Resultat : %d/5 labyrinthes resolus.\n", valid);
        if (valid == 5) {
            int points = (int) (50 * ratio_sum / 5 + 0.5);
            if (points < 10) points = 10;
            print_title("BONUS REUSSI !", C_GOOD);
            set_color(C_GOOD);
            printf("  Bravo %s ! Score : +%d points (50 max)\n", player_name, points);
            set_color(C_NORMAL);
            add_score(ranking, player_name, points);
            break;
        }
        printf("  Corrigez votre programme et soumettez-le a nouveau.\n");
    }
}


/* ---------------------------------------------------------------------
 * 10. ENTRY POINT OF THIS CHALLENGE (called from main.c)
 * --------------------------------------------------------------------- */
void run_course_robots(Player **ranking, const char *player_name)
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
    printf("  Voulez-vous ecrire un programme C qui trouve\n");
    printf("  le plus court chemin ? Nous le testerons pour vous.\n");
    printf("\n  > Votre reponse (o/n) : ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) != NULL && (line[0] == 'o' || line[0] == 'O')) {
        submit_c_file(ranking, player_name);
    }
}
