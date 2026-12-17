#ifndef RNG_H
#define RNG_H

#include <stdint.h>

uint64_t rng_next(uint64_t *state);

// Uniform in [0, bound). Requires bound > 0.
uint32_t rng_below(uint64_t *state, uint32_t bound);

#endif
