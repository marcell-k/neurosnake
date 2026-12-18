#ifndef NN_H
#define NN_H

#define INPUT_SIZE 34
#define HIDDEN_SIZE 12
// Second hidden layer. 0 = off (baseline). Override: -DHIDDEN2_SIZE=8
#ifndef HIDDEN2_SIZE
#define HIDDEN2_SIZE 0
#endif
// 1 = relu, 0 = tanh. Override: -DUSE_RELU=1
#ifndef USE_RELU
#define USE_RELU 0
#endif
#define N_ACTIONS 3
#define LAST_SIZE (HIDDEN2_SIZE > 0 ? HIDDEN2_SIZE : HIDDEN_SIZE)
#define N_PARAMS                                                               \
  (HIDDEN_SIZE * INPUT_SIZE + HIDDEN_SIZE + HIDDEN2_SIZE * HIDDEN_SIZE +       \
   HIDDEN2_SIZE + N_ACTIONS * LAST_SIZE + N_ACTIONS)

// theta layout: w1 (hidden x input), b1, [wh (hidden2 x hidden), bh],
// wo (actions x last), bo.
// Returns action index.
int nn_forward(const double *theta, const double *x);

#endif
