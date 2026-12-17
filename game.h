#pragma once

#include "snake.h"
#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct Board {
  Block blocks[WIDTH * WIDTH];
} Board;

typedef struct Food {
  int cords[NUM_INTERVALS];
  size_t length;
} Food;

typedef enum { EASY = 10, MEDIUM = 23, HARD = 40 } Difficulty;

typedef struct {
  Board board;
  Snake snake;
  Difficulty difficulty;
  int counter;
  int steps;
  int interval_idx;
  int intervals[NUM_INTERVALS];
  Food food;
  uint64_t rng;
} Game;

// Start a fresh episode with a deterministic seed
void game_reset(Game *game, Difficulty difficulty, uint64_t seed);
// Advance one tick in the given direction. Returns false when the snake dies.
bool game_step(Game *game, Direction direction, int max_step);
