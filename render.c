#include "render.h"
#include "raylib.h"
#include <stddef.h>

static void centered(const char *text, int y, int size, Color c)
{
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, c);
}

static void draw_menu(const Game *g)
{
    ClearBackground((Color){20, 24, 28, 255});
    centered("SNAKE", 80, 60, GREEN);
    centered("Choose starting speed (1/2 or Up/Down):", 190, 20, RAYWHITE);
    for (int i = 0; i < DIFFICULTY_COUNT; i++) {
        const char *label = TextFormat("%s %d. %s", i == g->difficulty ? ">" : " ", i + 1, game_difficulty_name(i));
        centered(label, 230 + i * 32, 26, i == g->difficulty ? YELLOW : GRAY);
    }
    centered("Controls: Arrow keys / WASD = move,  P = pause,  Esc = quit", 340, 18, RAYWHITE);
    centered("Press ENTER to start", 400, 26, GREEN);
    centered(TextFormat("Best score: %d", g->highScore), 450, 20, GOLD);
}

static void overlay(const char *title, Color c, const char *l1, const char *l2)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
    int mid = GetScreenHeight() / 2;
    centered(title, mid - 60, 40, c);
    if (l1) centered(l1, mid, 22, RAYWHITE);
    if (l2) centered(l2, mid + 34, 20, LIGHTGRAY);
}

void render_draw(const Game *g)
{
    BeginDrawing();
    if (g->state == STATE_MENU) {
        draw_menu(g);
        EndDrawing();
        return;
    }

    ClearBackground((Color){20, 24, 28, 255});
    int ox = (GetScreenWidth() - g->cols * CELL_SIZE) / 2;
    int oy = HUD_HEIGHT;

    /* HUD */
    DrawText(TextFormat("Score: %d", g->score), 12, 12, 26, RAYWHITE);
    DrawText(TextFormat("Best: %d", g->highScore), GetScreenWidth() / 2 - 40, 14, 22, GOLD);
    const char *spd = TextFormat("%.1f moves/s", 1.0f / g->tickInterval);
    DrawText(spd, GetScreenWidth() - MeasureText(spd, 20) - 12, 16, 20, SKYBLUE);

    /* Board */
    for (int y = 0; y < g->rows; y++)
        for (int x = 0; x < g->cols; x++)
            DrawRectangle(ox + x * CELL_SIZE, oy + y * CELL_SIZE, CELL_SIZE, CELL_SIZE,
                          ((x + y) % 2) ? (Color){34, 40, 46, 255} : (Color){40, 47, 54, 255});

    if (g->food->active)
        DrawRectangle(ox + g->food->pos.x * CELL_SIZE + 4, oy + g->food->pos.y * CELL_SIZE + 4,
                      CELL_SIZE - 8, CELL_SIZE - 8, RED);

    if (g->snake) {
        for (int i = g->snake->length - 1; i >= 0; i--) {
            Vec2i p = g->snake->segments[i];
            DrawRectangle(ox + p.x * CELL_SIZE + 1, oy + p.y * CELL_SIZE + 1, CELL_SIZE - 2, CELL_SIZE - 2,
                          i == 0 ? LIME : DARKGREEN);
        }
    }

    switch (g->state) {
        case STATE_PAUSED:
            overlay("PAUSED", YELLOW, "Press P to resume", NULL);
            break;
        case STATE_GAME_OVER:
            overlay("GAME OVER", RED, TextFormat("Score: %d%s", g->score, g->newRecord ? "  - NEW HIGH SCORE!" : ""),
                    "R / Enter = restart    M = menu");
            break;
        case STATE_WIN:
            overlay("YOU WIN!", GOLD, TextFormat("Board full! Score: %d%s", g->score, g->newRecord ? "  - NEW HIGH SCORE!" : ""),
                    "R / Enter = restart    M = menu");
            break;
        default:
            break;
    }
    EndDrawing();
}
