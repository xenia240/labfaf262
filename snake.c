#include "snake.h"
#include <stdlib.h>
#include <string.h>

Snake *snake_create(Vec2i head, Direction dir, int length)
{
    Snake *s = malloc(sizeof *s);
    if (!s) return NULL;

    s->capacity = SNAKE_INITIAL_CAPACITY;
    while (s->capacity < length) s->capacity *= 2;

    s->segments = malloc((size_t)s->capacity * sizeof(Vec2i));
    if (!s->segments) {
        free(s);
        return NULL;
    }

    Vec2i d = dir_delta(dir);
    for (int i = 0; i < length; i++) {
        s->segments[i].x = head.x - d.x * i;
        s->segments[i].y = head.y - d.y * i;
    }
    s->length = length;
    s->dir = dir;
    s->turnCount = 0;
    return s;
}

void snake_destroy(Snake *s)
{
    if (!s) return;
    free(s->segments);
    free(s);
}

bool snake_queue_turn(Snake *s, Direction d)
{
    Direction ref = s->turnCount > 0 ? s->turnQueue[s->turnCount - 1] : s->dir;
    if (d == ref || dir_opposite(d, ref)) return false;
    if (s->turnCount >= TURN_QUEUE_SIZE) return false;
    s->turnQueue[s->turnCount++] = d;
    return true;
}

void snake_apply_turn(Snake *s)
{
    if (s->turnCount == 0) return;
    s->dir = s->turnQueue[0];
    for (int i = 1; i < s->turnCount; i++) s->turnQueue[i - 1] = s->turnQueue[i];
    s->turnCount--;
}

bool snake_move(Snake *s, Vec2i newHead, bool grow)
{
    if (grow) {
        if (s->length == s->capacity) {
            int newCap = s->capacity * 2;
            Vec2i *tmp = realloc(s->segments, (size_t)newCap * sizeof(Vec2i));
            if (!tmp) return false; /* old block is still valid */
            s->segments = tmp;
            s->capacity = newCap;
        }
        memmove(&s->segments[1], &s->segments[0], (size_t)s->length * sizeof(Vec2i));
        s->length++;
    } else {
        memmove(&s->segments[1], &s->segments[0], (size_t)(s->length - 1) * sizeof(Vec2i));
    }
    s->segments[0] = newHead;
    return true;
}

bool snake_occupies(const Snake *s, Vec2i p, bool ignoreTail)
{
    int n = s->length - (ignoreTail ? 1 : 0);
    for (int i = 0; i < n; i++)
        if (vec2i_equal(s->segments[i], p)) return true;
    return false;
}