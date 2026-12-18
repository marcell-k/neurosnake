#include "game.h"
#include "rng.h"
#include "types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void spawn_food(Board *board, Game *game);

static void update_body(Board *board, Snake *snake, int old_head) {
  if (snake->body_count > 0) {
    board->blocks[snake->body_cords[0]] = EMPTY;
    for (size_t i = 0; i < snake->body_count - 1; i++) {
      snake->body_cords[i] = snake->body_cords[i + 1];
    }
    snake->body_cords[snake->body_count - 1] = old_head;
    board->blocks[old_head] = BODY;
  }
}

static bool remove_food(Food *food, int target) {
  for (size_t i = 0; i < food->length; i++) {
    if (food->cords[i] == target) {
      size_t remaining = food->length - i - 1;
      if (remaining > 0) {
        memmove(&food->cords[i], &food->cords[i + 1],
                remaining * sizeof(food->cords[0]));
      }
      food->length--;
      return true;
    }
  }
  return false;
}

// --- init board ---
void game_reset(Game *game, Difficulty difficulty, uint64_t seed) {
  Game g = {0};
  g.difficulty = difficulty;
  g.rng = seed;
  g.seed = seed;

  for (int i = 0; i < NUM_INTERVALS; i++) {
    g.intervals[i] = rng_below(&g.rng, 5) + 1;
  }

  int head = rng_below(&g.rng, WIDTH * WIDTH);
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
  g.counter = 0;
  g.steps = 0;
  g.interval_idx = 0;
  g.food.length = 0;

  int walls = 0;
  while (walls < (int)difficulty) {
    int idx = rng_below(&g.rng, WIDTH * WIDTH);
    if (g.board.blocks[idx] == EMPTY) {
      g.board.blocks[idx] = WALL;
      walls++;
    }
  }

  *game = g;
  spawn_food(&game->board, game);
}

// --- spawn ---
static void spawn_food(Board *board, Game *game) {
  int free = 0;
  for (int i = 0; i < WIDTH * WIDTH; i++) {
    if (board->blocks[i] == EMPTY) {
      free++;
    }
  }
  if (free == 0 || game->food.length >= NUM_INTERVALS) {
    return;
  }

  int idx;
  do {
    idx = rng_below(&game->rng, WIDTH * WIDTH);
  } while (board->blocks[idx] != EMPTY);
  board->blocks[idx] = FOOD;
  game->food.cords[game->food.length] = idx;
  game->food.length++;
}

// --- game step ---
bool game_step(Game *game, Direction direction) {
  Board *board = &game->board;
  Snake *snake = &game->snake;

  if (!snake->alive || game->steps >= MAX_STEPS) {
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
    remove_food(&game->food, new_head);
    if (snake->body_count < NUM_INTERVALS) {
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
  game->steps++;
  if (cell == FOOD) {
    game->since_food = 0;
  } else if (++game->since_food >= HUNGER_LIMIT) {
    snake->alive = false; // starved, same -50 death penalty in eval
    return false;
  }
  return true;
}
