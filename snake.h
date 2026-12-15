#ifndef SNAKE_H
#define SNAKE_H

#include "common.h"

#define SNAKE_INITIAL_CAPACITY 4
#define TURN_QUEUE_SIZE 2

typedef struct {
    Vec2i *segments;   /* heap array, segments[0] is the head */
    int length;        /* active segments */
    int capacity;      /* allocated segments */
    Direction dir;     /* direction used by the last move */
    Direction turnQueue[TURN_QUEUE_SIZE]; /* buffered turns between ticks */
    int turnCount;
} Snake;

Snake *snake_create(Vec2i head, Direction dir, int length);
void snake_destroy(Snake *s);

/* Buffers a turn. Ignores repeats and 180-degree reversals (relative to the
   last buffered turn, so rapid key presses can't sneak a reversal in). */
bool snake_queue_turn(Snake *s, Direction d);
/* Applies one buffered turn (if any) to s->dir. Call once per tick. */
void snake_apply_turn(Snake *s);
/* Moves the head to newHead; body follows. If grow, length increases by 1
   (capacity doubles via realloc when full). Returns false on alloc failure. */
bool snake_move(Snake *s, Vec2i newHead, bool grow);
/* Is p on the snake? ignoreTail skips the last segment (it is about to move). */
bool snake_occupies(const Snake *s, Vec2i p, bool ignoreTail);

#endif
