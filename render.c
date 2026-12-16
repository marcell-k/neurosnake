#include "board.h"
#include "snake.h"
#include "types.h"
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#define FRAME_CAP (WIDTH * WIDTH * 16 + 256)

static char frame[FRAME_CAP];
static size_t frame_len;

static void append(const char *s) {
  size_t n = strlen(s);
  if (frame_len + n >= FRAME_CAP) {
    return; // never overflow;
  }
  memcpy(frame + frame_len, s, n);
  frame_len += n;
}

void draw_board(Board *board, Snake *snake) {
  frame_len = 0;
  append("\x1b[H"); // cursor home only — no full-screen clear

  for (size_t i = 0; i < snake->body_count; i++) {
    board->blocks[snake->body_cords[i]] = BODY;
  }

  // Top border
  append("\x1b[90m╭");
  for (size_t col = 0; col < WIDTH; col++) {
    append("──");
  }
  append("╮\x1b[0m\n");

  // Rows
  for (size_t row = 0; row < WIDTH; row++) {
    append("\x1b[90m│\x1b[0m");
    for (size_t col = 0; col < WIDTH; col++) {
      switch (board->blocks[row * WIDTH + col]) {
      case EMPTY:
        append("\x1b[90m· \x1b[0m");
        break;
      case BODY:
        append("\x1b[94m▓▓\x1b[0m");
        break;
      case HEAD:
        append("\x1b[93m██\x1b[0m");
        break;
      case FOOD:
        append("\x1b[31m● \x1b[0m");
        break;
      case WALL:
        append("\x1b[90m▒▒\x1b[0m");
        break;
      }
    }
    append("\x1b[90m│\x1b[0m\n");
  }

  // Bottom border
  append("\x1b[90m╰");
  for (size_t col = 0; col < WIDTH; col++) {
    append("──");
  }
  append("╯\x1b[0m\n");
  write(STDOUT_FILENO, frame, frame_len);
}
