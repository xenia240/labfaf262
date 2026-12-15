#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "food.h"
#include "game.h"
#include "highscore.h"
#include "snake.h"

static bool float_eq(float a, float b) { return fabsf(a - b) < 1e-5f; }

static void advance_one_tick(Game *g)
{
    float needed = g->tickInterval - g->accumulator + 0.0005f;
    if (needed < 0.001f) needed = 0.001f;
    while (needed > 0.0f && g->state == STATE_PLAYING) {
        float dt = needed > 0.05f ? 0.05f : needed;
        game_update(g, dt);
        needed -= dt;
    }
}

static void test_turns_and_180_block(void)
{
    Snake *s = snake_create((Vec2i){5, 5}, DIR_RIGHT, 3);
    assert(s != NULL);

    /* Direct reversal and repeat of current direction are rejected. */
    assert(!snake_queue_turn(s, DIR_LEFT));
    assert(!snake_queue_turn(s, DIR_RIGHT));

    /* Two rapid perpendicular turns queue cleanly; 3rd turn exceeds capacity 2. */
    assert(snake_queue_turn(s, DIR_UP));
    assert(snake_queue_turn(s, DIR_LEFT));
    assert(!snake_queue_turn(s, DIR_DOWN));

    snake_apply_turn(s);
    assert(s->dir == DIR_UP);
    snake_apply_turn(s);
    assert(s->dir == DIR_LEFT);
    snake_apply_turn(s);
    assert(s->dir == DIR_LEFT);

    /* Simultaneous UP + DOWN between ticks cannot sneak in a 180 reversal. */
    assert(snake_queue_turn(s, DIR_UP));
    assert(!snake_queue_turn(s, DIR_DOWN));
    snake_destroy(s);
}

static void test_growth_and_realloc(void)
{
    Snake *s = snake_create((Vec2i){10, 10}, DIR_RIGHT, 3);
    assert(s != NULL);
    assert(s->capacity == SNAKE_INITIAL_CAPACITY);
    assert(s->length == 3);

    int prevCap = s->capacity;
    bool doubled4 = false, doubled8 = false;
    for (int step = 1; step <= 14; step++) {
        Vec2i next = {10 + step, 10};
        assert(snake_move(s, next, true));
        assert(s->length == 3 + step);
        if (s->capacity > prevCap) {
            assert(s->capacity == prevCap * 2);
            if (prevCap == 4) doubled4 = true;
            if (prevCap == 8) doubled8 = true;
            prevCap = s->capacity;
        }
        /* Verify contiguous head-to-tail order after every move/realloc. */
        for (int i = 0; i < s->length; i++) {
            assert(s->segments[i].x == next.x - i);
            assert(s->segments[i].y == 10);
        }
    }
    assert(doubled4 && doubled8);
    snake_destroy(s);
}

static void run_wall_case(int cols, int rows, Vec2i head, Direction dir)
{
    Game *g = game_create(cols, rows);
    assert(g != NULL);
    assert(game_reset(g));

    snake_destroy(g->snake);
    g->snake = snake_create(head, dir, 3);
    assert(g->snake != NULL);

    /* Ensure food isn't on the wall step. */
    g->food->active = false;
    advance_one_tick(g);
    assert(g->state == STATE_GAME_OVER);
    game_destroy(g);
}

static void test_wall_collisions(void)
{
    /* Wait: snake_create places body opposite to dir, so ensure body fits in 8x8. */
    run_wall_case(8, 8, (Vec2i){4, 0}, DIR_UP);    /* top wall */
    run_wall_case(8, 8, (Vec2i){4, 7}, DIR_DOWN);  /* bottom wall */
    run_wall_case(8, 8, (Vec2i){0, 4}, DIR_LEFT);  /* left wall */
    run_wall_case(8, 8, (Vec2i){7, 4}, DIR_RIGHT); /* right wall */
}

static void test_self_collision_and_vacating_tail(void)
{
    Game *g = game_create(6, 6);
    assert(g != NULL);
    assert(game_reset(g));

    /* Curled 2x2 snake (length 4): moving DOWN into old tail (2,3) must succeed. */
    snake_destroy(g->snake);
    g->snake = snake_create((Vec2i){2, 2}, DIR_DOWN, 4);
    assert(g->snake != NULL);
    g->snake->segments[0] = (Vec2i){2, 2};
    g->snake->segments[1] = (Vec2i){3, 2};
    g->snake->segments[2] = (Vec2i){3, 3};
    g->snake->segments[3] = (Vec2i){2, 3};
    g->food->pos = (Vec2i){0, 0};
    g->food->active = true;

    advance_one_tick(g);
    assert(g->state == STATE_PLAYING);
    assert(vec2i_equal(g->snake->segments[0], (Vec2i){2, 3}));

    /* Now force a collision into non-tail body segment (length 5). */
    assert(snake_move(g->snake, (Vec2i){2, 2}, true));
    /* Segments: (2,2)->(2,3)->(3,2)... wait: set an explicit U-shape hitting segment 2. */
    g->snake->segments[0] = (Vec2i){2, 2};
    g->snake->segments[1] = (Vec2i){3, 2};
    g->snake->segments[2] = (Vec2i){3, 3};
    g->snake->segments[3] = (Vec2i){2, 3};
    g->snake->segments[4] = (Vec2i){1, 3};
    g->snake->dir = DIR_RIGHT;
    g->snake->turnCount = 0;
    /* Head at (2,2) turning DOWN hits (2,3), which is segment[3], NOT the tail! */
    assert(snake_queue_turn(g->snake, DIR_DOWN));
    advance_one_tick(g);
    assert(g->state == STATE_GAME_OVER);

    game_destroy(g);
}

static void test_food_and_full_board_win(void)
{
    Game *g = game_create(5, 4); /* 20 cells */
    assert(g != NULL);
    assert(game_reset(g));

    /* Fill 19 cells in a snake-like serpentine path, leaving (4,3) free. */
    snake_destroy(g->snake);
    g->snake = snake_create((Vec2i){3, 3}, DIR_RIGHT, 19);
    assert(g->snake != NULL);
    int idx = 18;
    for (int y = 0; y < 4; y++) {
        if (y % 2 == 0) {
            for (int x = 4; x >= 0; x--) g->snake->segments[idx--] = (Vec2i){x, y};
        } else {
            for (int x = 0; x < 5; x++) {
                if (y == 3 && x == 4) continue; /* leave (4,3) as the single free cell */
                g->snake->segments[idx--] = (Vec2i){x, y};
            }
        }
    }
    /* Head is segments[0] = (3,3) moving RIGHT toward (4,3). */
    assert(vec2i_equal(g->snake->segments[0], (Vec2i){3, 3}));
    g->snake->dir = DIR_RIGHT;
    g->snake->turnCount = 0;

    assert(food_place(g->food, g->snake, g->cols, g->rows));
    assert(g->food->active);
    assert(vec2i_equal(g->food->pos, (Vec2i){4, 3}));

    int prevScore = g->score;
    advance_one_tick(g);
    assert(g->state == STATE_WIN);
    assert(g->snake->length == 20);
    assert(g->score == prevScore + SCORE_PER_FOOD);
    assert(!g->food->active);

    game_destroy(g);
}

static void test_pause_speed_and_restart(void)
{
    Game *g = game_create(20, 20);
    assert(g != NULL);

    /* Normal speed = 0.18f */
    g->difficulty = 0;
    assert(game_reset(g));
    assert(float_eq(g->tickInterval, 0.18f));
    Vec2i startHead = g->snake->segments[0];

    /* Pause freezes simulation regardless of dt. */
    g->state = STATE_PAUSED;
    game_update(g, 1.0f);
    assert(vec2i_equal(g->snake->segments[0], startHead));

    /* Resume and eat 36 foods to test speedup every 3 foods and 0.05s cap. */
    g->state = STATE_PLAYING;
    for (int i = 0; i < 36; i++) {
        Vec2i h = g->snake->segments[0];
        if (h.x >= 18) {
            /* Keep looping safely inside the 20x20 grid. */
            snake_destroy(g->snake);
            g->snake = snake_create((Vec2i){5, 10}, DIR_RIGHT, 3);
            assert(g->snake != NULL);
            h = g->snake->segments[0];
        }
        g->food->pos = (Vec2i){h.x + 1, h.y};
        g->food->active = true;
        advance_one_tick(g);
        assert(g->state == STATE_PLAYING);
    }
    assert(float_eq(g->tickInterval, MIN_TICK_INTERVAL));

    /* Switch to Fast (0.10f) and restart; score, length, and speed must reset. */
    g->difficulty = 1;
    assert(game_reset(g));
    assert(g->state == STATE_PLAYING);
    assert(g->score == 0);
    assert(g->foodsEaten == 0);
    assert(g->snake->length == 3);
    assert(float_eq(g->tickInterval, 0.10f));

    game_destroy(g);
}

static void test_highscore_file(void)
{
    const char *tmp = "test_highscore_tmp.txt";
    remove(tmp);

    assert(highscore_load(tmp, 4000) == 0); /* missing */
    assert(highscore_save(tmp, 120));
    assert(highscore_load(tmp, 4000) == 120);
    assert(highscore_load(tmp, 100) == 0); /* exceeds maxValid */

    const char *badInputs[] = {"", "abc\n", "-50\n", "120abc\n", "120\tbad\n", "999999999999999999999\n"};
    for (size_t i = 0; i < sizeof(badInputs) / sizeof(badInputs[0]); i++) {
        FILE *f = fopen(tmp, "w");
        assert(f != NULL);
        fputs(badInputs[i], f);
        fclose(f);
        assert(highscore_load(tmp, 4000) == 0);
    }

    FILE *wsFile = fopen(tmp, "w");
    assert(wsFile != NULL);
    fputs("250\t \r\n", wsFile);
    fclose(wsFile);
    assert(highscore_load(tmp, 4000) == 250);

    remove(tmp);
}

static void test_save_highscore_on_exit(void)
{
    remove(HIGHSCORE_FILE);

    Game *g = game_create(10, 10);
    assert(g != NULL);
    assert(g->highScore == 0);
    assert(game_reset(g));

    Vec2i h = g->snake->segments[0];
    g->food->pos = (Vec2i){h.x + 1, h.y};
    g->food->active = true;
    advance_one_tick(g);
    assert(g->state == STATE_PLAYING);
    assert(g->score == SCORE_PER_FOOD);

    /* Exiting mid-game via game_destroy() must persist the new record. */
    game_destroy(g);
    assert(highscore_load(HIGHSCORE_FILE, 100 * SCORE_PER_FOOD) == SCORE_PER_FOOD);

    /* A subsequent lower score on exit must not overwrite the saved record. */
    g = game_create(10, 10);
    assert(g != NULL);
    assert(g->highScore == SCORE_PER_FOOD);
    assert(game_reset(g));
    game_destroy(g);
    assert(highscore_load(HIGHSCORE_FILE, 100 * SCORE_PER_FOOD) == SCORE_PER_FOOD);

    remove(HIGHSCORE_FILE);
}

static void test_random_games_stress(void)
{
    srand(42);
    Game *g = game_create(6, 5);
    assert(g != NULL);

    for (int round = 0; round < 50; round++) {
        g->difficulty = round % DIFFICULTY_COUNT;
        assert(game_reset(g));
        int ticks = 0;
        while (g->state == STATE_PLAYING && ticks < 2000) {
            Direction d = (Direction)(rand() % 4);
            snake_queue_turn(g->snake, d);
            advance_one_tick(g);
            if (g->food->active) {
                assert(g->food->pos.x >= 0 && g->food->pos.x < g->cols);
                assert(g->food->pos.y >= 0 && g->food->pos.y < g->rows);
                assert(!snake_occupies(g->snake, g->food->pos, false));
            }
            ticks++;
        }
    }
    game_destroy(g);
}

int main(void)
{
    /* Preserve existing highscore.txt if the user already has one. */
    FILE *orig = fopen(HIGHSCORE_FILE, "r");
    char saved[64] = {0};
    bool hadFile = false;
    if (orig) {
        hadFile = fgets(saved, sizeof saved, orig) != NULL;
        fclose(orig);
    }

    test_turns_and_180_block();
    test_growth_and_realloc();
    test_wall_collisions();
    test_self_collision_and_vacating_tail();
    test_food_and_full_board_win();
    test_pause_speed_and_restart();
    test_highscore_file();
    test_save_highscore_on_exit();
    test_random_games_stress();

    if (hadFile) {
        FILE *restore = fopen(HIGHSCORE_FILE, "w");
        if (restore) {
            fputs(saved, restore);
            fclose(restore);
        }
    } else {
        remove(HIGHSCORE_FILE);
    }

    printf("All logic tests passed.\n");
    return 0;
}
