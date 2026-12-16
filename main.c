#include "board.h"
#include "snake.h"
#include "types.h"
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

int counter = 0;
int intervals[NUM_INTERVALS];
int curr_interval_idx = 0;

struct termios orig_t;
static const char ENTER_SCREEN[] =
    "\x1b[?1049h\x1b[?25l"; // alt screen + hide cursor
static const char LEAVE_SCREEN[] =
    "\x1b[?1049l\x1b[?25h"; // leave alt screen + show cursor

void disable_rawmode() {
  write(STDOUT_FILENO, LEAVE_SCREEN, sizeof LEAVE_SCREEN - 1);
  tcsetattr(STDIN_FILENO, TCSANOW, &orig_t);
}

void enable_rawmode() {
  struct termios t;
  tcgetattr(STDIN_FILENO, &orig_t);
  t = orig_t;
  t.c_lflag &= ~(ICANON | ECHO);
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &t);
  write(STDOUT_FILENO, ENTER_SCREEN, sizeof ENTER_SCREEN - 1);
  atexit(disable_rawmode);
}

int main() {
  srand(89);
  Board board;
  Snake snake;
  bool is_sim = false;
  init_board(&board, &snake);

  for (int i = 0; i < NUM_INTERVALS; i++) {
    intervals[i] = rand() % 5 + 1;
  }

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
    step(&counter, &curr_interval_idx, ch, &board, &snake, is_sim);
    usleep(150000);
  }
}
