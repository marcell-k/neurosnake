#include "snake.h"
#include "board.h"
#include "types.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

void update_body(Board *board, Snake *snake, int old_head) {
  if (snake->body_count > 0) {
    board->blocks[snake->body_cords[0]] = EMPTY;
    for (size_t i = 0; i < snake->body_count - 1; i++) {
      snake->body_cords[i] = snake->body_cords[i + 1];
    }
    snake->body_cords[snake->body_count - 1] = old_head;
  }
}
