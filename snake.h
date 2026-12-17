#pragma once

#include "types.h"
#include <stddef.h>

struct Snake {
  Direction direction;
  int head;
  bool alive;
  int body_cords[NUM_INTERVALS];
  size_t body_count;
  int point;
};

void update_body(Board *board, Snake *snake, int old_head);
