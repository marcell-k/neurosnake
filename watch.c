#include "eval.h"
#include "game.h"
#include "nn.h"
#include "render.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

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
  Game game;
  game_reset(&game, HARD, seed);

  // Clear the terminal once before the first frame so old shell output is gone
  // and the board starts at the top of the screen.
  static const char CLEAR[] = "\x1b[2J\x1b[H";
  write(STDOUT_FILENO, CLEAR, sizeof CLEAR - 1);

  double x[INPUT_SIZE];
  while (game.snake.alive && game.snake.point < 5000) {
    extract_features(&game, x);
    int action = nn_forward(theta, x);
    Direction dir = action_to_direction(game.snake.direction, action);
    bool alive = game_step(&game, dir, 5000);
    draw_game(&game);
    if (!alive) {
      break;
    }
    usleep(80000);
  }

  printf("Achieved points: %d\n", game.snake.point);
  return 0;
}
