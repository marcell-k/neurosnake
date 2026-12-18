#pragma once

#include "game.h"

// status: extra HUD line, may be NULL.
void draw_game(const Game *game, const char *status);
// Write whole buffer to stdout. Retries on short write and EINTR.
void write_all(const char *buf, size_t len);
void sleep_ms(long ms);
