#ifndef TYPES_H

#define TYPES_H
#define WIDTH 20
#define NUM_INTERVALS 50
// Hard cap on an episode so a snake that loops forever cannot stall training.
#define MAX_STEPS 1000

#include <stdbool.h>

typedef enum { EMPTY, FOOD, WALL, BODY, HEAD } Block;
typedef enum { UP, RIGHT, DOWN, LEFT } Direction;

typedef struct Board Board;
typedef struct Snake Snake;

#endif
