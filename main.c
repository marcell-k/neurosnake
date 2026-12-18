#include "game.h"
#include "render.h"
#include "term.h"
#include "types.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static bool key_to_direction(int key, Direction *out) {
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
  while (true) {
    int ch = term_read_key();
    if (ch == 'q') {
      break;
    }

    Direction dir = game.snake.direction;
    Direction want = dir;
    // Ignore 180° reversal: head would hit neck.
    if (key_to_direction(ch, &want) && (Direction)((want + 2) % 4) != dir) {
      dir = want;
    }

    bool res = game_step(&game, dir);
    draw_game(&game, "hjkl / arrows: move   q: quit");
    if (!res) {
      break;
    }
    sleep_ms(150);
  }
  disable_rawmode();
  printf("Achieved points: %d (seed %llu)\n", game.snake.point,
         (unsigned long long)seed);
  return 0;
}
