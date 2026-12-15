#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "game.h"
#include "input.h"
#include "render.h"

#define DEFAULT_COLS 20
#define DEFAULT_ROWS 20

/* Usage: snake [cols rows]   (5..40). A tiny board, e.g. "snake 5 4", is the
   test mode for reaching the full-board win quickly; it uses the same logic. */
int main(int argc, char **argv)
{
    int cols = DEFAULT_COLS, rows = DEFAULT_ROWS;
    if (argc == 3) {
        int c = atoi(argv[1]), r = atoi(argv[2]);
        if (c >= 5 && c <= 40 && r >= 4 && r <= 40) {
            cols = c;
            rows = r;
        } else {
            printf("Grid must be 5..40 columns and 4..40 rows; using defaults.\n");
        }
    }

    srand((unsigned)time(NULL));

    Game *game = game_create(cols, rows);
    if (!game) {
        fprintf(stderr, "Out of memory\n");
        return 1;
    }

    int winW = cols * CELL_SIZE + 2 * FRAME_SIZE;
    if (winW < MIN_WINDOW_WIDTH) winW = MIN_WINDOW_WIDTH;
    int winH = rows * CELL_SIZE + HUD_HEIGHT + FRAME_SIZE;
    if (winH < 520) winH = 520;

    InitWindow(winW, winH, "Snake");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        input_update(game);
        game_update(game, GetFrameTime());
        render_draw(game);
    }

    CloseWindow();
    game_destroy(game);
    return 0;
}