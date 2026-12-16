#pragma once

#include "types.h"
#include <stdbool.h>

struct Board {
  Block blocks[WIDTH * WIDTH];
};

void init_board(Board *board, Snake *snake);
void step(int *counter, int *curr_interval_idx, int ch, Board *board,
          Snake *snake, bool is_sim);
void spawn_food(Board *board);
void is_collision(Board *board, Snake *snake);
bool hits_horizontal_wall(int old_head, Direction dir);
