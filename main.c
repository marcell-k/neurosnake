#include "game.h"
#include "render.h"
#include "types.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

struct termios orig_t;
static bool raw_active = false;
static const char ENTER_SCREEN[] =
    "\x1b[?1049h\x1b[2J\x1b[H\x1b[?25l"; // alt screen + clear + home + hide
                                         // cursor
static const char LEAVE_SCREEN[] =
    "\x1b[?1049l\x1b[?25h"; // leave alt screen + show cursor

void disable_rawmode(void) {
  if (!raw_active) {
    return;
  }
  raw_active = false;
  write(STDOUT_FILENO, LEAVE_SCREEN, sizeof LEAVE_SCREEN - 1);
  tcsetattr(STDIN_FILENO, TCSANOW, &orig_t);
}

void enable_rawmode(void) {
  struct termios t;
  tcgetattr(STDIN_FILENO, &orig_t);
  t = orig_t;
  t.c_lflag &= ~(ICANON | ECHO);
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &t);
  write(STDOUT_FILENO, ENTER_SCREEN, sizeof ENTER_SCREEN - 1);
  raw_active = true;
  atexit(disable_rawmode);
}

static bool key_to_direction(char key, Direction *out) {
  switch (key) {
  case 'k':
    *out = UP;
    return true;
  case 'j':
    *out = DOWN;
    return true;
  case 'l':
    *out = RIGHT;
    return true;
  case 'h':
    *out = LEFT;
    return true;
  default:
    return false;
  }
}

int main(int argc, char **argv) {
  uint64_t seed = argc > 1 ? strtoull(argv[1], NULL, 10) : (uint64_t)time(NULL);
  Game game;
  game_reset(&game, HARD, seed);

  enable_rawmode();
  bool quit = false;
  while (!quit) {
    char ch = '\0', tmp;
    // Drain all pending input; keep the most recent key, but 'q' always wins
    while (read(STDIN_FILENO, &tmp, 1) > 0) {
      if (tmp == 'q') {
        quit = true;
        break;
      }
      ch = tmp;
    }
    if (quit) {
      break;
    }

    Direction dir = game.snake.direction;
    key_to_direction(ch, &dir);

    bool res = game_step(&game, dir, 2000);
    draw_game(&game);
    if (!res) {
      break;
    }
    usleep(150000);
  }
  disable_rawmode();
  printf("Achived points: %d\n", game.snake.point);
  return 0;
}
