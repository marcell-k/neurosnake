#define _POSIX_C_SOURCE 200809L

#include "term.h"
#include "render.h"
#include "types.h"
#include <signal.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static struct termios orig_t;
static volatile sig_atomic_t raw_active = 0;

void disable_rawmode(void) {
  if (!raw_active) {
    return;
  }
  raw_active = 0;
  write_all(LEAVE_SCREEN, sizeof LEAVE_SCREEN - 1);
  tcsetattr(STDIN_FILENO, TCSANOW, &orig_t);
}

static void on_sigint(int sig) {
  (void)sig;
  disable_rawmode(); // write + tcsetattr are async-signal-safe
  _exit(130);
}

void enable_rawmode(void) {
  struct termios t;
  tcgetattr(STDIN_FILENO, &orig_t);
  t = orig_t;
  t.c_lflag &= ~(ICANON | ECHO);
  t.c_cc[VMIN] = 0;
  t.c_cc[VTIME] = 0;
  tcsetattr(STDIN_FILENO, TCSANOW, &t);
  write_all(ENTER_SCREEN, sizeof ENTER_SCREEN - 1);
  raw_active = 1;
  signal(SIGINT, on_sigint);
  atexit(disable_rawmode);
}

int term_read_key(void) {
  int key = 0;
  unsigned char c;
  while (read(STDIN_FILENO, &c, 1) > 0) {
    if (c == 'q') {
      return 'q';
    }
    if (c == 0x1b) { // ESC [ A/B/C/D = arrows
      unsigned char a = 0;
      unsigned char b = 0;
      if (read(STDIN_FILENO, &a, 1) == 1 && a == '[' &&
          read(STDIN_FILENO, &b, 1) == 1) {
        switch (b) {
        case 'A':
          key = 'k';
          break;
        case 'B':
          key = 'j';
          break;
        case 'C':
          key = 'l';
          break;
        case 'D':
          key = 'h';
          break;
        default:
          break;
        }
      }
      continue;
    }
    key = c;
  }
  return key;
}
