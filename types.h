#ifndef TYPES_H

#define TYPES_H
#define WIDTH 20
#define NUM_INTERVALS 20

#include <stdbool.h>

typedef enum { EMPTY, FOOD, WALL, BODY, HEAD } Block;
typedef enum { UP, DOWN, RIGHT, LEFT } Direction;

typedef struct Board Board;
typedef struct Snake Snake;

#endif
