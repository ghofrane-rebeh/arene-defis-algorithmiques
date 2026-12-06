/* judge.h - shared tools of the automatic judge:
 * ask for a .c file, compile it, run it on a test input. */
#ifndef JUDGE_H
#define JUDGE_H

#define JUDGE_PATH_LEN 260

/* Ask the player for the path of a .c file (loops until the file exists).
 * Returns 1 if 'path' contains a valid file, 0 if the player goes back. */
int judge_ask_path(char *path);

/* Compile the player's file. Returns 1 if it worked, else shows the errors. */
int judge_compile(const char *path);

/* Run the compiled program with test_in.txt as input; its output goes to
 * test_out.txt. Returns 1 if it ended normally within 3 seconds. */
int judge_run(void);

#endif
