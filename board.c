#include "board.h"
#include "main.h"
#include "render.h"
#include "snake.h"
#include "types.h"
#include <stdio.h>
#include <stdlib.h>

// --- init board ---
void init_board(Board *board, Snake *snake) {
  Board b = {};
  Snake s = {.direction = RIGHT, .head = 23, .alive = true};

  for (size_t row = 0; row < WIDTH; row++) {
    for (size_t col = 0; col < WIDTH; col++) {
      b.blocks[row * WIDTH + col] = EMPTY;
    }
  }

  b.blocks[23] = HEAD;

  // b.blocks[28] = WALL;
  // b.blocks[40] = WALL;
  // b.blocks[41] = WALL;
  *board = b;
  *snake = s;
}

// --- collision detection ---
void is_collision(Board *board, Snake *snake) {
  if (snake->head < 0 || snake->head >= (int)(WIDTH * WIDTH) ||
      board->blocks[snake->head] == WALL) {
    disable_rawmode();
    exit(1);
  }
}

bool hits_horizontal_wall(int old_head, Direction dir) {
  if (dir == LEFT && old_head % (int)WIDTH == 0) {
    return true;
  }
  if (dir == RIGHT && old_head % (int)WIDTH == (int)WIDTH - 1) {
    return true;
  }
  return false;
}

// --- spawn ---
void spawn_food(Board *board) {
  int free = 0;
  for (int i = 0; i < WIDTH * WIDTH; i++) {
    if (board->blocks[i] == EMPTY) {
      free += 1;
    }
  }
  if (free == 0) {
    return;
  }
  int idx = rand() % (WIDTH * WIDTH);
  while (board->blocks[idx] != EMPTY) {
    idx = rand() % (WIDTH * WIDTH);
  }

  if (board->blocks[idx] == EMPTY) {
    board->blocks[idx] = FOOD;
  }
}

// --- game step ---

void _step(int *counter, int *curr_interval_idx, int ch, Board *board,
           Snake *snake) {
  if (*counter == intervals[*curr_interval_idx]) {
    spawn_food(board);
    *curr_interval_idx = (*curr_interval_idx + 1) % NUM_INTERVALS;
    *counter = 0;
  }

  board->blocks[snake->head] = EMPTY;
  switch (ch) {
  case 'k':
    snake->direction = UP;
    break;
  case 'j':
    snake->direction = DOWN;
    break;
  case 'l':
    snake->direction = RIGHT;
    break;
  case 'h':
    snake->direction = LEFT;
    break;
  }
  if (hits_horizontal_wall(snake->head, snake->direction)) {
    disable_rawmode();
    exit(1);
  }

  int old_head = snake->head;
  switch (snake->direction) {
  case UP:
    snake->head -= WIDTH;
    break;
  case DOWN:
    snake->head += WIDTH;
    break;
  case LEFT:
    snake->head -= 1;
    break;
  case RIGHT:
    snake->head += 1;
    break;
  }

  is_collision(board, snake);
  if (board->blocks[snake->head] != FOOD && snake->body_count > 0 &&
      snake->head == snake->body_cords[0]) {
    board->blocks[snake->body_cords[0]] = EMPTY;
  }

  switch (board->blocks[snake->head]) {
  case FOOD:
    if (snake->body_count < 20) {
      snake->body_cords[snake->body_count] = old_head;
      snake->body_count += 1;
    } else {
      update_body(board, snake, old_head);
    }
    break;
  case WALL:
  case BODY:
    disable_rawmode();
    exit(1);
    break;
  case EMPTY:
    update_body(board, snake, old_head);
    break;
  case HEAD:
    break;
  }

  board->blocks[snake->head] = HEAD;
  *counter += 1;
}

void step(int *counter, int *curr_interval_idx, int ch, Board *board,
          Snake *snake, bool is_sim) {
  _step(counter, curr_interval_idx, ch, board, snake);
  if (!is_sim) {
    draw_board(board, snake);
  }
}
