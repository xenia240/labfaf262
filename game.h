#ifndef GAME_H
#define GAME_H

#include "common.h"
#include "food.h"
#include "snake.h"

#define SCORE_PER_FOOD 10
#define FOODS_PER_SPEEDUP 3
#define SPEEDUP_STEP 0.012f
#define MIN_TICK_INTERVAL 0.05f
#define DIFFICULTY_COUNT 2
#define HIGHSCORE_FILE "highscore.txt"

typedef enum { STATE_MENU, STATE_PLAYING, STATE_PAUSED, STATE_GAME_OVER, STATE_WIN } GameStateId;

typedef struct {
    int cols, rows;
    Snake *snake;
    Food *food;
    GameStateId state;
    int score;
    int highScore;
    bool newRecord;
    int foodsEaten;
    int difficulty;        /* index into the starting-speed table */
    float tickInterval;    /* seconds per move */
    float accumulator;     /* time carried between ticks */
} Game;

Game *game_create(int cols, int rows);
void game_destroy(Game *g);
/* Frees and recreates snake/food and resets score, length and speed. */
bool game_reset(Game *g);
/* Advances the simulation by dt seconds (does nothing unless PLAYING). */
void game_update(Game *g, float dt);
const char *game_difficulty_name(int difficulty);

#endif
