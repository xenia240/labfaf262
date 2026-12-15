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
        centered(label, 230 + i * 32, 26, i == g->difficulty ? PINK : GRAY);
    }
    centered("Controls: Arrow keys / WASD = move,  P = pause,  Esc = quit", 340, 18, RAYWHITE);
    centered("Press ENTER to start", 400, 26, GREEN);
    centered(TextFormat("Best score: %d", g->highScore), 450, 20, PINK);
}

static void overlay(const char *title, Color c, const char *l1, const char *l2)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
    int mid = GetScreenHeight() / 2;
    centered(title, mid - 60, 40, c);
    if (l1) centered(l1, mid, 22, RAYWHITE);
    if (l2) centered(l2, mid + 34, 20, LIGHTGRAY);
}

static Color lerp_color(Color a, Color b, float t)
{
    Color c;
    c.r = (unsigned char)(a.r + (b.r - a.r) * t);
    c.g = (unsigned char)(a.g + (b.g - a.g) * t);
    c.b = (unsigned char)(a.b + (b.b - a.b) * t);
    c.a = 255;
    return c;
}

/* Apple drawn from simple shapes inside the cell at pixel position (px, py). */
static void draw_apple(int px, int py)
{
    int cx = px + CELL_SIZE / 2;
    int cy = py + CELL_SIZE / 2 + 2;
    int r = CELL_SIZE / 2 - 5;

    DrawCircle(cx - 4, cy, (float)r - 1, (Color){210, 20, 30, 255});     /* left lobe */
    DrawCircle(cx + 4, cy, (float)r - 1, (Color){210, 20, 30, 255});     /* right lobe */
    DrawCircle(cx, cy + 1, (float)r, (Color){225, 30, 40, 255});         /* body */
    DrawCircle(cx - 4, cy - 3, 3, (Color){255, 140, 140, 255});          /* shine */
    DrawRectangle(cx - 1, py + 2, 3, 6, (Color){110, 70, 30, 255});      /* stem */
    DrawEllipse(cx + 6, py + 6, 5, 3, (Color){60, 180, 60, 255});        /* leaf */
}

/* Pineapple: golden body with a diamond pattern and a spiky green crown. */
static void draw_pineapple(int px, int py)
{
    int cx = px + CELL_SIZE / 2;
    int cy = py + CELL_SIZE / 2 + 4;
    Color leaf = {40, 160, 60, 255};
    Color leafDark = {20, 120, 45, 255};
    Color dot = {190, 110, 20, 255};

    /* crown (three leaves) */
    DrawTriangle((Vector2){(float)cx, (float)py}, (Vector2){(float)cx - 4, (float)py + 9}, (Vector2){(float)cx + 4, (float)py + 9}, leaf);
    DrawTriangle((Vector2){(float)cx - 6, (float)py + 2}, (Vector2){(float)cx - 8, (float)py + 10}, (Vector2){(float)cx - 1, (float)py + 9}, leafDark);
    DrawTriangle((Vector2){(float)cx + 6, (float)py + 2}, (Vector2){(float)cx + 1, (float)py + 9}, (Vector2){(float)cx + 8, (float)py + 10}, leafDark);

    /* body */
    DrawEllipse(cx, cy, 9, 11, (Color){245, 190, 40, 255});
    DrawEllipse(cx - 3, cy - 2, 3, 6, (Color){255, 220, 110, 255});      /* highlight */

    /* diamond pattern dots */
    DrawCircle(cx, cy - 5, 1.5f, dot);
    DrawCircle(cx - 4, cy - 1, 1.5f, dot);
    DrawCircle(cx + 4, cy - 1, 1.5f, dot);
    DrawCircle(cx, cy + 3, 1.5f, dot);
    DrawCircle(cx - 4, cy + 7, 1.5f, dot);
    DrawCircle(cx + 4, cy + 7, 1.5f, dot);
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

    /* Bordeaux frame around the board */
    DrawRectangle(ox - FRAME_SIZE, oy - FRAME_SIZE, g->cols * CELL_SIZE + 2 * FRAME_SIZE,
                  g->rows * CELL_SIZE + 2 * FRAME_SIZE, (Color){109, 14, 36, 255});

    /* Board: pink checkerboard */
    for (int y = 0; y < g->rows; y++)
        for (int x = 0; x < g->cols; x++)
            DrawRectangle(ox + x * CELL_SIZE, oy + y * CELL_SIZE, CELL_SIZE, CELL_SIZE,
                          ((x + y) % 2) ? (Color){255, 182, 205, 255} : (Color){255, 164, 195, 255});

    if (g->food->active)
    {
        int fx = ox + g->food->pos.x * CELL_SIZE;
        int fy = oy + g->food->pos.y * CELL_SIZE;
        if (g->foodsEaten % 2 == 0) draw_pineapple(fx, fy); /* 1st, 3rd, 5th ... */
        else draw_apple(fx, fy);                            /* 2nd, 4th, 6th ... */
    }

    /* Snake: colour gradient from a bright green head to a dark green tail.
       The gradient stretches along the whole body as the snake grows. */
    if (g->snake) {
        Color headC = {120, 255, 90, 255};
        Color tailC = {0, 90, 60, 255};
        int n = g->snake->length;
        for (int i = n - 1; i >= 0; i--) {
            Vec2i p = g->snake->segments[i];
            float t = (n > 1) ? (float)i / (float)(n - 1) : 0.0f;
            DrawRectangle(ox + p.x * CELL_SIZE + 1, oy + p.y * CELL_SIZE + 1, CELL_SIZE - 2, CELL_SIZE - 2,
                          lerp_color(headC, tailC, t));
        }
    }

    switch (g->state) {
        case STATE_PAUSED:
            overlay("PAUSED", YELLOW, "P = resume    R = restart    M = menu", NULL);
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