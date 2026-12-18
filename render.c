
#include "render.h"
#include "game.h"
#include "types.h"
#include <errno.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define _POSIX_C_SOURCE 200809L
#define FRAME_CAP (WIDTH * WIDTH * 16 + 512)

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

void draw_game(const Game *game, const char *status) {
  const Board *board = &game->board;
  frame_len = 0;
  append("\x1b[H"); // cursor home only — no full-screen clear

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

  // HUD. \x1b[K clears leftovers from a longer previous line.
  char hud[160];
  snprintf(hud, sizeof hud, "score %d  len %zu  step %d  seed %" PRIu64 "\x1b[K\n",
           game->snake.point, game->snake.body_count + 1, game->steps,
           game->seed);
  append(hud);
  append(status ? status : "");
  append("\x1b[K\n");
  write_all(frame, frame_len);
}

void write_all(const char *buf, size_t len) {
  while (len > 0) {
    ssize_t n = write(STDOUT_FILENO, buf, len);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      return;
    }
    buf += n;
    len -= (size_t)n;
  }
}

void sleep_ms(long ms) {
  struct timespec ts = {.tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L};
  while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
  }
}
