#include "highscore.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int highscore_load(const char *path, int maxValid)
{
    FILE *f = fopen(path, "r");
    if (!f) return 0;

    char buf[64];
    if (!fgets(buf, sizeof buf, f)) {
        fclose(f);
        return 0;
    }
    fclose(f);

    char *end = NULL;
    errno = 0;
    long v = strtol(buf, &end, 10);
    if (end == buf || errno != 0 || v < 0 || v > maxValid) return 0;
    while (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r') end++;
    if (*end != '\0') return 0; /* trailing garbage */
    return (int)v;
}

bool highscore_save(const char *path, int score)
{
    FILE *f = fopen(path, "w");
    if (!f) return false;
    bool ok = fprintf(f, "%d\n", score) > 0;
    if (fclose(f) != 0) ok = false;
    return ok;
}
