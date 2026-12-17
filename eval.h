#include "game.h"
#include "types.h"

Direction action_to_direction(Direction current, int action);
void extract_features(const Game *game, double *x);
double evaluate_episode(const double *theta, Difficulty diff, uint64_t seed);
