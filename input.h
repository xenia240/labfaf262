#ifndef INPUT_H
#define INPUT_H

#include "game.h"

/* Reads the keyboard and changes game state / queues turns. No drawing here. */
void input_update(Game *g);

#endif
