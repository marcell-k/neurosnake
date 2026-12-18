#pragma once

void enable_rawmode(void);
void disable_rawmode(void);
// Drain pending input, return last key, 0 if none. 'q' wins immediately.
// Arrow keys map to k/j/l/h.
int term_read_key(void);
