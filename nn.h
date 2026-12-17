#ifndef NN_H
#define NN_H

#define INPUT_SIZE 31
#define HIDDEN_SIZE 12
#define N_ACTIONS 3
#define N_PARAMS                                                               \
  (HIDDEN_SIZE * INPUT_SIZE + HIDDEN_SIZE + N_ACTIONS * HIDDEN_SIZE + N_ACTIONS)

// theta layout: w1 (hidden x input), b1, w2 (actions x hidden), b2.
// Returns action index.
int nn_forward(const double *theta, const double *x);

#endif
