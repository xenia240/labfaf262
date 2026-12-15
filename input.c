#include "input.h"
#include "raylib.h"

void input_update(Game *g)
{
    switch (g->state) {
        case STATE_MENU:
            if (IsKeyPressed(KEY_ONE)) g->difficulty = 0;
            if (IsKeyPressed(KEY_TWO)) g->difficulty = 1;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
                g->difficulty = (g->difficulty + 1) % DIFFICULTY_COUNT;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) game_reset(g);
            break;

        case STATE_PLAYING:
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))    snake_queue_turn(g->snake, DIR_UP);
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))  snake_queue_turn(g->snake, DIR_DOWN);
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))  snake_queue_turn(g->snake, DIR_LEFT);
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) snake_queue_turn(g->snake, DIR_RIGHT);
            if (IsKeyPressed(KEY_P)) g->state = STATE_PAUSED;
            break;

        case STATE_PAUSED:
            if (IsKeyPressed(KEY_P)) g->state = STATE_PLAYING;
            if (IsKeyPressed(KEY_R)) game_reset(g);
            if (IsKeyPressed(KEY_M)) g->state = STATE_MENU;
            break;

        case STATE_GAME_OVER:
        case STATE_WIN:
            if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) game_reset(g);
            if (IsKeyPressed(KEY_M)) g->state = STATE_MENU;
            break;
    }
}
