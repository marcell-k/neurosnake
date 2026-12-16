#include "board.h"
#include "snake.h"
#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static uint32_t rng_next(Game *game) {
  // splitmix64: small, fast, deterministic, and works with any seed (incl. 0)
  uint64_t z = (game->rng += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return (uint32_t)((z ^ (z >> 31)) >> 32);
}

static int rng_below(Game *game, int bound) {
  return (int)(rng_next(game) % (uint32_t)bound);
}

// --- init board ---
void game_reset(Game *game, Difficulty difficulty, uint64_t seed) {
  Game g = {0};
  g.difficulty = difficulty;
  g.rng = seed;

  for (int i = 0; i < NUM_INTERVALS; i++) {
    g.intervals[i] = rng_below(&g, 5) + 1;
  }

  int head = rng_below(&g, WIDTH * WIDTH);
  if (head % WIDTH == WIDTH - 1) { /* on the right side push back one*/
    head--;
  }
  for (int i = 0; i < WIDTH * WIDTH; i++) {
    g.board.blocks[i] = EMPTY;
  }
  g.board.blocks[head] = HEAD;

  g.snake.direction = RIGHT;
  g.snake.head = head;
  g.snake.alive = true;
  g.snake.body_count = 0;
  g.snake.point = 0;

  int walls = 0;
  while (walls < (int)difficulty) {
    int idx = rng_below(&g, WIDTH * WIDTH);
    if (g.board.blocks[idx] == EMPTY) {
      g.board.blocks[idx] = WALL;
      walls++;
    }
  }

  *game = g;
}

// --- spawn ---
static void spawn_food(Board *board, Game *game) {
  int free = 0;
  for (int i = 0; i < WIDTH * WIDTH; i++) {
    if (board->blocks[i] == EMPTY) {
      free++;
    }
  }
  if (free == 0) {
    return;
  }

  int idx;
  do {
    idx = rng_below(game, WIDTH * WIDTH);
  } while (board->blocks[idx] != EMPTY);
  board->blocks[idx] = FOOD;
}

// --- game step ---
bool game_step(Game *game, Direction direction) {
  Board *board = &game->board;
  Snake *snake = &game->snake;

  if (!snake->alive) {
    return false;
  }

  if (game->counter == game->intervals[game->interval_idx]) {
    spawn_food(board, game);
    game->interval_idx = (game->interval_idx + 1) % NUM_INTERVALS;
    game->counter = 0;
  }

  int old_head = snake->head;
  board->blocks[old_head] = EMPTY;
  snake->direction = direction;

  int new_head = old_head;
  switch (direction) {
  case UP:
    new_head -= WIDTH;
    break;
  case DOWN:
    new_head += WIDTH;
    break;
  case LEFT:
    new_head -= 1;
    break;
  case RIGHT:
    new_head += 1;
    break;
  }

  bool horizontal_wrap = (direction == LEFT && old_head % WIDTH == 0) ||
                         (direction == RIGHT && old_head % WIDTH == WIDTH - 1);
  bool out_of_bounds = new_head < 0 || new_head >= WIDTH * WIDTH;

  if (horizontal_wrap || out_of_bounds || board->blocks[new_head] == WALL) {
    snake->alive = false;
    return false;
  }

  int tail = snake->body_count > 0 ? snake->body_cords[0] : -1;
  Block cell = board->blocks[new_head];

  if (cell == BODY && new_head != tail) {
    snake->alive = false;
    return false;
  }

  if (cell == FOOD) {
    snake->point += 100;
    if (snake->body_count < 20) {
      snake->body_cords[snake->body_count] = old_head;
      snake->body_count += 1;
      board->blocks[old_head] = BODY;
    } else {
      update_body(board, snake, old_head);
    }
  } else if (cell == EMPTY || new_head == tail) {
    update_body(board, snake, old_head);
  }

  snake->head = new_head;
  board->blocks[new_head] = HEAD;
  game->counter++;
  snake->point++;
  return true;
}
