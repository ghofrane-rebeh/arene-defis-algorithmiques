#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "judge.h"

/* ---- how to compile and run a submitted program, per operating system ---- */
#define COMPILER "gcc"             /* if gcc is not in your PATH, put its full path here */
#ifdef _WIN32
  #define EXE_FILE   "soumission.exe"
  #define RUN_CMD    "soumission.exe < test_in.txt > test_out.txt"
#else
  #define EXE_FILE   "soumission"
  #define RUN_CMD    "timeout 3 ./soumission < test_in.txt > test_out.txt"   /* 3 s limit */
#endif

int judge_ask_path(char *path)
{
    for (;;) {
        printf("\nChemin de votre fichier .c (0 = retour) : ");
        fflush(stdout);
        if (fgets(path, JUDGE_PATH_LEN, stdin) == NULL) return 0;
        path[strcspn(path, "\r\n")] = '\0';
        if (path[0] == '\0') continue;
        if (strcmp(path, "0") == 0) return 0;

        /* Windows "Copy as path" puts quotes around the path: remove them */
        size_t len = strlen(path);
        if (len >= 2 && path[0] == '"' && path[len - 1] == '"') {
            memmove(path, path + 1, len - 2);
            path[len - 2] = '\0';
        }
        if (strchr(path, '"') != NULL) {
            printf("Chemin invalide (guillemets).\n");
            continue;
        }
        FILE *f = fopen(path, "r");
        if (f == NULL) {
            printf("Fichier introuvable : %s\n", path);
            continue;
        }
        fclose(f);
        return 1;
    }
}

int judge_compile(const char *path)
{
    char cmd[2 * JUDGE_PATH_LEN + 100];

    printf("Compilation...\n");
    remove(EXE_FILE);
#ifdef _WIN32
    /* cmd.exe needs one extra pair of quotes around the whole command */
    snprintf(cmd, sizeof(cmd), "\"%s \"%s\" -o %s 2> compile_log.txt\"", COMPILER, path, EXE_FILE);
#else
    snprintf(cmd, sizeof(cmd), "%s \"%s\" -o %s 2> compile_log.txt", COMPILER, path, EXE_FILE);
#endif
    system(cmd);

    FILE *exe = fopen(EXE_FILE, "rb");
    if (exe == NULL) {
        printf("ERREUR DE COMPILATION. Messages du compilateur :\n");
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

int judge_run(void)
{
    remove("test_out.txt");
    return system(RUN_CMD) == 0;
}
