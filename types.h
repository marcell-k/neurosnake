#ifndef TYPES_H

#define TYPES_H
#define WIDTH 20
#define NUM_INTERVALS 50
// Hard cap on an episode so a snake that loops forever cannot stall training.
#define MAX_STEPS 1000
// Starve after this many steps without eating. Kills loopers early.
#define HUNGER_LIMIT 150

#include <stdbool.h>

typedef enum { EMPTY, FOOD, WALL, BODY, HEAD } Block;
typedef enum { UP, RIGHT, DOWN, LEFT } Direction;

// Terminal escape sequences.
#define ENTER_SCREEN "\x1b[?1049h\x1b[2J\x1b[H\x1b[?25l" // alt screen + clear + home + hide cursor
#define LEAVE_SCREEN "\x1b[?1049l\x1b[?25h"              // leave alt screen + show cursor
#define CLEAR_SCREEN "\x1b[2J\x1b[H"

#endif
