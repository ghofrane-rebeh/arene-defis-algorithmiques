#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
  #include <windows.h>  /* needed to change the text color on Windows */
#endif
#include "scores.h"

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

/* ---------- the ranking (linked list) ---------- */

void add_score(Player **head, const char *name, int score)
{
    /* If the player is already in the list, remove his node and add his
     * old points: the ranking shows the TOTAL of each player. */
    Player *prev = NULL;
    for (Player *p = *head; p != NULL; prev = p, p = p->next) {
        if (strcmp(p->name, name) == 0) {
            score += p->score;
            if (prev == NULL) *head = p->next;      /* it was the first node */
            else prev->next = p->next;              /* skip it */
            free(p);
            break;
        }
    }

    /* 1. create the new node in memory */
    Player *node = malloc(sizeof(Player));
    if (node == NULL) {                 /* malloc can fail: always check */
        set_color(C_BAD);
        printf("  [X] Erreur : memoire insuffisante\n");
        set_color(C_NORMAL);
        return;
    }
    strncpy(node->name, name, NAME_MAX_LEN - 1);
    node->name[NAME_MAX_LEN - 1] = '\0';
    node->score = score;

    /* 2. find where it goes: walk until the next node has a lower score */
    if (*head == NULL || score > (*head)->score) {
        node->next = *head;             /* insert at the front */
        *head = node;
    } else {
        Player *cur = *head;
        while (cur->next != NULL && cur->next->score >= score) {
            cur = cur->next;            /* move one node forward */
        }
        node->next = cur->next;         /* 3. link the new node in the middle/end */
        cur->next = node;
    }
}

void show_ranking(const Player *head)
{
    int rank = 1;
    print_title("CLASSEMENT", C_TITLE);
    if (head == NULL) {
        printf("  (aucun score pour le moment)\n");
        return;
    }
    for (const Player *p = head; p != NULL && rank <= 10; p = p->next) {
        printf("  ");
        set_color(C_INFO);
        printf("%2d.", rank++);              /* rank in yellow */
        set_color(C_NUMBER);
        printf(" %-15s", p->name);           /* name in bright white */
        set_color(C_GOOD);
        printf(" %4d pts\n", p->score);      /* points in green */
        set_color(C_NORMAL);
    }
}

void free_ranking(Player **head)
{
    Player *cur = *head;
    while (cur != NULL) {
        Player *next = cur->next;       /* save it BEFORE freeing cur */
        free(cur);
        cur = next;
    }
    *head = NULL;
}

/* Write the ranking in a text file: one line "name score" per player. */
void save_ranking(const Player *head, const char *filename)
{
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        set_color(C_BAD);
        printf("  [X] Impossible de sauvegarder le classement.\n");
        set_color(C_NORMAL);
        return;
    }
    for (const Player *p = head; p != NULL; p = p->next) {
        fprintf(f, "%s %d\n", p->name, p->score);
    }
    fclose(f);
}

/* Read the file written by save_ranking. A missing file is not an error. */
void load_ranking(Player **head, const char *filename)
{
    FILE *f = fopen(filename, "r");
    char name[NAME_MAX_LEN];
    int score;
    if (f == NULL) return;
    while (fscanf(f, "%29s %d", name, &score) == 2) {
        add_score(head, name, score);
    }
    fclose(f);
}
