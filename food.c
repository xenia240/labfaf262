#include "food.h"
#include <stdlib.h>

Food *food_create(void) { return calloc(1, sizeof(Food)); }

void food_destroy(Food *f) { free(f); }

bool food_place(Food *f, const Snake *s, int cols, int rows)
{
    int freeCells = cols * rows - s->length;
    if (freeCells <= 0) {
        f->active = false;
        return false;
    }

    int target = rand() % freeCells; /* index among FREE cells only */
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            Vec2i p = {x, y};
            if (snake_occupies(s, p, false)) continue;
            if (target-- == 0) {
                f->pos = p;
                f->active = true;
                return true;
            }
        }
    }
    f->active = false;
    return false;
}
