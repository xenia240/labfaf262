#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>

/* Returns the saved score, or 0 if the file is missing, empty, malformed,
   negative, or larger than maxValid. */
int highscore_load(const char *path, int maxValid);
bool highscore_save(const char *path, int score);

#endif
