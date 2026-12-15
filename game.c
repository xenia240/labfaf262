#include "game.h"
#include "highscore.h"
#include <stdlib.h>

static const float START_INTERVAL[DIFFICULTY_COUNT] = {0.18f, 0.10f};
static const char *DIFFICULTY_NAME[DIFFICULTY_COUNT] = {"Normal", "Fast"};

const char *game_difficulty_name(int d)
{
    return (d >= 0 && d < DIFFICULTY_COUNT) ? DIFFICULTY_NAME[d] : "?";
}

static float interval_for(const Game *g)
{
    float v = START_INTERVAL[g->difficulty] - (float)(g->foodsEaten / FOODS_PER_SPEEDUP) * SPEEDUP_STEP;
    return v < MIN_TICK_INTERVAL ? MIN_TICK_INTERVAL : v;
}

Game *game_create(int cols, int rows)
{
    Game *g = calloc(1, sizeof *g);
    if (!g) return NULL;
    g->cols = cols;
    g->rows = rows;
    g->food = food_create();
    if (!g->food) {
        free(g);
        return NULL;
    }
    g->snake = NULL;
    g->state = STATE_MENU;
    g->highScore = highscore_load(HIGHSCORE_FILE, cols * rows * SCORE_PER_FOOD);
    g->tickInterval = START_INTERVAL[0];
    return g;
}

static void save_high_score_if_record(Game *g)
{
    if (g->score > g->highScore) {
        g->highScore = g->score;
        g->newRecord = true;
        highscore_save(HIGHSCORE_FILE, g->highScore);
    }
}

void game_destroy(Game *g)
{
    if (!g) return;
    save_high_score_if_record(g);
    snake_destroy(g->snake);
    food_destroy(g->food);
    free(g);
}

bool game_reset(Game *g)
{
    snake_destroy(g->snake); /* free the old snake before building a new one */
    g->snake = NULL;

    Vec2i head = {g->cols / 2, g->rows / 2};
    g->snake = snake_create(head, DIR_RIGHT, 3);
    if (!g->snake) {
        g->state = STATE_MENU;
        return false;
    }

    g->score = 0;
    g->foodsEaten = 0;
    g->newRecord = false;
    g->accumulator = 0.0f;
    g->tickInterval = interval_for(g);
    food_place(g->food, g->snake, g->cols, g->rows);
    g->state = STATE_PLAYING;
    return true;
}

static void finish(Game *g, GameStateId endState)
{
    g->state = endState;
    save_high_score_if_record(g);
}

static void game_tick(Game *g)
{
    snake_apply_turn(g->snake);

    Vec2i head = g->snake->segments[0];
    Vec2i d = dir_delta(g->snake->dir);
    Vec2i next = {head.x + d.x, head.y + d.y};

    if (next.x < 0 || next.y < 0 || next.x >= g->cols || next.y >= g->rows) {
        finish(g, STATE_GAME_OVER); /* wall */
        return;
    }

    bool eat = g->food->active && vec2i_equal(next, g->food->pos);

    /* If not eating, the tail leaves its cell this tick, so it is safe to enter. */
    if (snake_occupies(g->snake, next, !eat)) {
        finish(g, STATE_GAME_OVER); /* self */
        return;
    }

    if (!snake_move(g->snake, next, eat)) {
        finish(g, STATE_GAME_OVER); /* out of memory */
        return;
    }

    if (eat) {
        g->score += SCORE_PER_FOOD;
        g->foodsEaten++;
        g->tickInterval = interval_for(g);
        if (!food_place(g->food, g->snake, g->cols, g->rows)) finish(g, STATE_WIN);
    }
}

void game_update(Game *g, float dt)
{
    if (g->state != STATE_PLAYING) return; /* pause/menu/end stop the simulation */
    if (dt > 0.1f) dt = 0.1f;              /* avoid a burst of ticks after a stall */

    g->accumulator += dt;
    while (g->state == STATE_PLAYING && g->accumulator >= g->tickInterval) {
        g->accumulator -= g->tickInterval;
        game_tick(g);
    }
}
