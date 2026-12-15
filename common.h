#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>

typedef struct {
    int x;
    int y;
} Vec2i;

typedef enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT } Direction;

static inline bool vec2i_equal(Vec2i a, Vec2i b) { return a.x == b.x && a.y == b.y; }

static inline Vec2i dir_delta(Direction d)
{
    Vec2i v = {0, 0};
    switch (d) {
        case DIR_UP:    v.y = -1; break;
        case DIR_DOWN:  v.y = 1;  break;
        case DIR_LEFT:  v.x = -1; break;
        case DIR_RIGHT: v.x = 1;  break;
    }
    return v;
}

static inline bool dir_opposite(Direction a, Direction b) { return ((int)a + 2) % 4 == (int)b; }

#endif
