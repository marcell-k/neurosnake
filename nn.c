#include "nn.h"
#include <math.h>

int nn_forward(const double *theta, const double *x) {
  const double *w1 = theta;
  const double *b1 = w1 + HIDDEN_SIZE * INPUT_SIZE;
  const double *w2 = b1 + HIDDEN_SIZE;
  const double *b2 = w2 + N_ACTIONS * HIDDEN_SIZE;

  double hidden[HIDDEN_SIZE];
  for (int i = 0; i < HIDDEN_SIZE; i++) {
    double sum = b1[i];
    for (int j = 0; j < INPUT_SIZE; j++)
      sum += w1[i * INPUT_SIZE + j] * x[j];
    hidden[i] = tanh(sum);
  }

  int best = 0;
  double best_score = 0;
  for (int k = 0; k < N_ACTIONS; k++) {
    double score = b2[k];
    for (int i = 0; i < HIDDEN_SIZE; i++)
      score += w2[k * HIDDEN_SIZE + i] * hidden[i];
    if (k == 0 || score > best_score) {
      best_score = score;
      best = k;
    }
  }
  return best;
}
