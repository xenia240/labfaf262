#ifndef FOOD_H
#define FOOD_H

#include "common.h"
#include "snake.h"

typedef struct {
    Vec2i pos;
    bool active;
} Food;

Food *food_create(void);
void food_destroy(Food *f);
/* Picks a uniformly random free cell. Returns false (food inactive) if the
   grid is full, which means the player has won. Never loops forever. */
bool food_place(Food *f, const Snake *s, int cols, int rows);

#endif
