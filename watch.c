#include "eval.h"
#include "game.h"
#include "nn.h"
#include "render.h"
#include "term.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char **argv) {
  double theta[N_PARAMS];
  FILE *f = fopen("best_theta.bin", "rb");
  if (!f) {
    perror("fopen best_theta.bin");
    return 1;
  }
  if (fread(theta, sizeof(double), N_PARAMS, f) != N_PARAMS) {
    fprintf(stderr, "Failed to read %d weights\n", N_PARAMS);
    fclose(f);
    return 1;
  }
  fclose(f);

  uint64_t seed = argc > 1 ? strtoull(argv[1], NULL, 10) : (uint64_t)time(NULL);
  long delay = 80; // ms per step
  bool paused = false;
  bool quit = false;
  int games = 0;
  long total = 0;
  double x[INPUT_SIZE];

  enable_rawmode();
  while (!quit) {
    Game game;
    game_reset(&game, HARD, seed);

    for (;;) {
      int key = term_read_key();
      if (key == 'q') {
        quit = true;
        break;
      }
      if (key == 'n') {
        break;
      }
      if (key == ' ') {
        paused = !paused;
      } else if ((key == '+' || key == '=') && delay > 10) {
        delay /= 2;
      } else if (key == '-' && delay < 1000) {
        delay *= 2;
      }

      bool ended = false;
      if (!paused) {
        extract_features(&game, x);
        int action = nn_forward(theta, x);
        Direction dir = action_to_direction(game.snake.direction, action);
        ended = !game_step(&game, dir);
      }

      char status[128];
      snprintf(status, sizeof status,
               "%ld ms  %s   space:pause  +/-:speed  n:next seed  q:quit",
               delay, ended ? "GAME OVER" : paused ? "PAUSED" : "running");
      draw_game(&game, status);

      if (ended) {
        sleep_ms(800);
        break;
      }
      sleep_ms(paused ? 30 : delay);
    }

    if (quit) {
      break;
    }
    games++;
    total += game.snake.point;
    seed++;
  }
  disable_rawmode();

  printf("Games: %d, mean points: %.1f, stopped at seed %llu\n", games,
         games ? (double)total / games : 0.0, (unsigned long long)seed);
  return 0;
}
