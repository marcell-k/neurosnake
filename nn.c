#include "nn.h"
#include <math.h>

static double activate(double v) {
#if USE_RELU
  return v > 0.0 ? v : 0.0;
#else
  return tanh(v);
#endif
}

// out = act(w * in + b). w is (n_out x n_in), row-major.
static void layer(const double *w, const double *b, const double *in, int n_in,
                  double *out, int n_out) {
  for (int i = 0; i < n_out; i++) {
    double sum = b[i];
    for (int j = 0; j < n_in; j++) {
      sum += w[i * n_in + j] * in[j];
    }
    out[i] = activate(sum);
  }
}

int nn_forward(const double *theta, const double *x) {
  const double *w1 = theta;
  const double *b1 = w1 + HIDDEN_SIZE * INPUT_SIZE;
  double h1[HIDDEN_SIZE];
  layer(w1, b1, x, INPUT_SIZE, h1, HIDDEN_SIZE);

  const double *in = h1;
  const double *next = b1 + HIDDEN_SIZE;
#if HIDDEN2_SIZE > 0
  double h2[HIDDEN2_SIZE];
  layer(next, next + HIDDEN2_SIZE * HIDDEN_SIZE, in, HIDDEN_SIZE, h2,
        HIDDEN2_SIZE);
  in = h2;
  next += HIDDEN2_SIZE * HIDDEN_SIZE + HIDDEN2_SIZE;
#endif

  const double *wo = next;
  const double *bo = wo + N_ACTIONS * LAST_SIZE;
  int best = 0;
  double best_score = 0;
  for (int k = 0; k < N_ACTIONS; k++) {
    double score = bo[k];
    for (int i = 0; i < LAST_SIZE; i++) {
      score += wo[k * LAST_SIZE + i] * in[i];
    }
    if (k == 0 || score > best_score) {
      best_score = score;
      best = k;
    }
  }
  return best;
}
