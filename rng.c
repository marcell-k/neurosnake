#include "rng.h"

uint64_t rng_next(uint64_t *state) {
  // splitmix64: small, fast, deterministic, and works with any seed (incl. 0)
  uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

uint32_t rng_below(uint64_t *state, uint32_t bound) {
  if (bound == 0) {
    return 0;
  }
  return (uint32_t)(rng_next(state) >> 32) % bound;
}
