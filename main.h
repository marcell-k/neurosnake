#pragma once

#include "types.h"

extern int counter;
extern int intervals[NUM_INTERVALS];
extern int curr_interval_idx;

void disable_rawmode(void);
void enable_rawmode(void);
