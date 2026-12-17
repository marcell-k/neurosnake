#include "game.h"
#include "nn.h"
#include "types.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

// Cap for the flood-fill features. Anything at or above this counts as "safe".
#define FLOOD_CAP 64

Direction action_to_direction(Direction current, int action) {
  assert(action == 0 || action == 1 || action == 2);
  switch (action) {
  case 0: // straight
    return current;
  case 1: // left
    return (Direction)(current + 3) % 4;
  }
  return (Direction)(current + 1) % 4; // right
}

// Forward and right unit vectors for the current heading. All spatial features
// are expressed in this frame, which matches the relative actions.
static void heading_vectors(Direction dir, int *fx, int *fy, int *rx, int *ry) {
  switch (dir) {
  case UP:
    *fx = 0;
    *fy = -1;
    *rx = 1;
    *ry = 0;
    break;
  case RIGHT:
    *fx = 1;
    *fy = 0;
    *rx = 0;
    *ry = 1;
    break;
  case DOWN:
    *fx = 0;
    *fy = 1;
    *rx = -1;
    *ry = 0;
    break;
  case LEFT:
    *fx = -1;
    *fy = 0;
    *rx = 0;
    *ry = -1;
    break;
  }
}

// Distance in cells from the head until a wall or the body is hit.
static int cast_ray(const Game *game, int dx, int dy) {
  int x = game->snake.head % WIDTH;
  int y = game->snake.head / WIDTH;
  int dist = 0;
  while (true) {
    x += dx;
    y += dy;
    if (x < 0 || x >= WIDTH || y < 0 || y >= WIDTH) {
      break;
    }
    Block cell = game->board.blocks[y * WIDTH + x];
    if (cell == WALL || cell == BODY) {
      break;
    }
    dist++;
  }
  return dist;
}

// Value of one local-grid cell: blocked, food, or free.
static double cell_value(const Game *game, int x, int y) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= WIDTH) {
    return 1.0; // outside the board acts like a wall
  }
  switch (game->board.blocks[y * WIDTH + x]) {
  case WALL:
  case BODY:
    return 1.0;
  case FOOD:
    return -1.0;
  default: // EMPTY or the head itself
    return 0.0;
  }
}

// Number of free cells reachable from `start`, capped at `cap`. Body and walls
// block, so a small value means the snake is about to trap itself.
static int reachable_area(const Game *game, int start, int cap) {
  static const int dx[4] = {0, 0, -1, 1};
  static const int dy[4] = {-1, 1, 0, 0};
  bool seen[WIDTH * WIDTH] = {false};
  int queue[WIDTH * WIDTH];
  int head = 0;
  int tail = 0;
  int count = 0;

  seen[start] = true;
  queue[tail++] = start;
  while (head < tail && count < cap) {
    int pos = queue[head++];
    count++;
    int x = pos % WIDTH;
    int y = pos / WIDTH;
    for (int i = 0; i < 4; i++) {
      int nx = x + dx[i];
      int ny = y + dy[i];
      if (nx < 0 || nx >= WIDTH || ny < 0 || ny >= WIDTH) {
        continue;
      }
      int nb = ny * WIDTH + nx;
      if (seen[nb]) {
        continue;
      }
      Block cell = game->board.blocks[nb];
      if (cell == WALL || cell == BODY || cell == HEAD) {
        continue;
      }
      seen[nb] = true;
      queue[tail++] = nb;
    }
  }
  return count;
}

// Cell the head would move into, or -1 if that move is blocked.
static int step_target(const Game *game, Direction dir) {
  int x = game->snake.head % WIDTH;
  int y = game->snake.head / WIDTH;
  switch (dir) {
  case UP:
    y--;
    break;
  case DOWN:
    y++;
    break;
  case LEFT:
    x--;
    break;
  case RIGHT:
    x++;
    break;
  }
  if (x < 0 || x >= WIDTH || y < 0 || y >= WIDTH) {
    return -1;
  }
  Block cell = game->board.blocks[y * WIDTH + x];
  if (cell == WALL || cell == BODY) {
    return -1;
  }
  return y * WIDTH + x;
}

static double distance_between(int x, int y) {
  int horizontal_diff = abs(x % WIDTH - y % WIDTH);
  int vertical_diff = abs(x / WIDTH - y / WIDTH);
  return (double)(horizontal_diff + vertical_diff);
}

// Three closest foods, expressed as forward/right offsets plus normalised
// distance. Missing foods are encoded as zeros.
static void closest_foods(const Game *game, int fx, int fy, int rx, int ry,
                          double *out) {
  double best_d[3] = {1e9, 1e9, 1e9};
  int best_i[3] = {-1, -1, -1};
  int head = game->snake.head;

  for (size_t i = 0; i < game->food.length; i++) {
    double d = distance_between(head, game->food.cords[i]);
    for (int slot = 0; slot < 3; slot++) {
      if (d < best_d[slot]) {
        for (int t = 2; t > slot; t--) {
          best_d[t] = best_d[t - 1];
          best_i[t] = best_i[t - 1];
        }
        best_d[slot] = d;
        best_i[slot] = (int)i;
        break;
      }
    }
  }

  int hx = head % WIDTH;
  int hy = head / WIDTH;
  for (int slot = 0; slot < 3; slot++) {
    out[slot * 3 + 0] = 0.0;
    out[slot * 3 + 1] = 0.0;
    out[slot * 3 + 2] = 0.0;
    if (best_i[slot] < 0) {
      continue;
    }
    int pos = game->food.cords[best_i[slot]];
    int dx = pos % WIDTH - hx;
    int dy = pos / WIDTH - hy;
    out[slot * 3 + 0] = (double)(dx * fx + dy * fy) / (WIDTH - 1);
    out[slot * 3 + 1] = (double)(dx * rx + dy * ry) / (WIDTH - 1);
    out[slot * 3 + 2] = best_d[slot] / (2.0 * (WIDTH - 1));
  }
}

void extract_features(const Game *game, double *x) {
  int fx, fy, rx, ry;
  heading_vectors(game->snake.direction, &fx, &fy, &rx, &ry);

  // 0-7: eight rays in the snake's frame: forward, forward-right, right, ...
  static const int rf[8] = {1, 1, 0, -1, -1, -1, 0, 1};
  static const int rr[8] = {0, 1, 1, 1, 0, -1, -1, -1};
  for (int i = 0; i < 8; i++) {
    int dx = rf[i] * fx + rr[i] * rx;
    int dy = rf[i] * fy + rr[i] * ry;
    x[i] = 1.0 / (cast_ray(game, dx, dy) + 1.0);
  }

  // 8-16: 3x3 local grid around the head, forward/right frame.
  int k = 8;
  int hx = game->snake.head % WIDTH;
  int hy = game->snake.head / WIDTH;
  static const int gf[3] = {1, 0, -1};
  static const int gr[3] = {-1, 0, 1};
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      int dx = gf[i] * fx + gr[j] * rx;
      int dy = gf[i] * fy + gr[j] * ry;
      x[k++] = cell_value(game, hx + dx, hy + dy);
    }
  }

  // 17-25: three closest foods (forward, right, distance each).
  closest_foods(game, fx, fy, rx, ry, &x[k]);
  k += 9;

  // 26-29: reachable free area now, and after each of the three moves.
  x[k++] =
      (double)reachable_area(game, game->snake.head, FLOOD_CAP) / FLOOD_CAP;
  for (int action = 0; action < 3; action++) {
    Direction dir = action_to_direction(game->snake.direction, action);
    int next = step_target(game, dir);
    x[k++] = next < 0
                 ? 0.0
                 : (double)reachable_area(game, next, FLOOD_CAP) / FLOOD_CAP;
  }

  // 30: bias.
  x[k++] = 1.0;

  assert(k == INPUT_SIZE);
}

double evaluate_episode(const double *theta, Difficulty diff, uint64_t seed) {
  Game game;
  game_reset(&game, diff, seed);
  double x[INPUT_SIZE];
  double start_dist =
      game.food.length ? distance_between(game.snake.head, game.food.cords[0])
                       : 0.0;
  for (size_t i = 1; i < game.food.length; i++) {
    double d = distance_between(game.snake.head, game.food.cords[i]);
    if (d < start_dist) {
      start_dist = d;
    }
  }

  while (game.snake.alive && game.snake.point < 2000) {
    extract_features(&game, x);
    int action = nn_forward(theta, x);

    Direction direction = action_to_direction(game.snake.direction, action);
    if (!game_step(&game, direction, 2000)) {
      break;
    }
  }

  double score = (double)game.snake.point;

  // Dying is worse than surviving, but food still dominates.
  if (!game.snake.alive) {
    score -= 50.0;
  }

  // Small potential-based nudge: ending closer to food is better. Signed so it
  // cannot be farmed by oscillating back and forth.
  if (game.food.length) {
    double end_dist = distance_between(game.snake.head, game.food.cords[0]);
    for (size_t i = 1; i < game.food.length; i++) {
      double d = distance_between(game.snake.head, game.food.cords[i]);
      if (d < end_dist) {
        end_dist = d;
      }
    }
    score += 0.5 * (start_dist - end_dist);
  }

  return score;
}
