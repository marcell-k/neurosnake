#pragma once

#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  Direction direction;
  int head;
  bool alive;
  int body_cords[NUM_INTERVALS];
  size_t body_count;
  int point;
} Snake;

typedef struct {
  Block blocks[WIDTH * WIDTH];
} Board;

typedef struct {
  int cords[NUM_INTERVALS];
  size_t length;
} Food;

typedef enum { EASY = 10, MEDIUM = 23, HARD = 60 } Difficulty;

typedef struct {
  Board board;
  Snake snake;
  Difficulty difficulty;
  int counter;
  int steps;
  int since_food; // steps since last meal, see HUNGER_LIMIT
  int interval_idx;
  int intervals[NUM_INTERVALS];
  Food food;
  uint64_t rng;
  uint64_t seed; // original seed, for HUD
} Game;

// Start a fresh episode with a deterministic seed
void game_reset(Game *game, Difficulty difficulty, uint64_t seed);
// Advance one tick in the given direction. Returns false when the snake dies
// or MAX_STEPS is reached.
bool game_step(Game *game, Direction direction);
