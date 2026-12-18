#include "cmaes.h"
#include "rng.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

static void calculate_weights(double *weights, double mu, size_t length) {
  double total = 0.0;
  for (size_t i = 0; i < length; i++) {
    double value = log(mu + 0.5) - log((double)i + 1);
    weights[i] = value;
    total += value;
  }

  for (size_t i = 0; i < length; i++) {
    weights[i] /= total;
  }
}

static double *alloc_vector(size_t size) {
  double *ptr = calloc(size, sizeof(double));
  assert(ptr != NULL);
  return ptr;
}

void free_cmaes(CMAES *es) {
  free(es->weights);
  free(es->mean);
  free(es->C);
  free(es->p_sigma);
  free(es->p_c);
}

void cmaes_init(CMAES *es, size_t dim, double sigma, uint64_t seed,
                int lambda) {
  es->dim = dim;
  double d = (double)dim; // dimension cast to double for calculation
  es->lambda_ = lambda > 0 ? lambda : 4 + (int)(3 * log(d));
  es->mu = es->lambda_ / 2;
  es->weights = alloc_vector(es->mu);
  calculate_weights(es->weights, es->mu, es->mu);

  double weights_sum = 0.0;
  for (size_t i = 0; i < (size_t)es->mu; i++) {
    weights_sum += pow(es->weights[i], 2.0);
  }
  es->mu_eff = 1 / weights_sum;
  es->mean = alloc_vector(dim);
  es->C = alloc_vector(dim);
  for (size_t i = 0; i < dim; i++) {
    es->C[i] = 1.0;
  }
  es->sigma = sigma;

  // step-size adaptation (CSA) constants
  es->c_sigma = (es->mu_eff + 2.0) / (d + es->mu_eff + 5);
  double v = sqrt((es->mu_eff - 1.0) / (d + 1.0)) - 1.0;
  v = v > 0.0 ? v : 0.0;
  es->d_sigma = 1 + 2 * v + es->c_sigma;
  es->chi_n = sqrt(d) * (1.0 - 1 / (4.0 * d) + 1.0 / (21.0 * pow(d, 2)));

  // covariance adaptation constants
  es->c_c = (4 + es->mu_eff / dim) / (dim + 4 + 2 * es->mu_eff / dim);
  // sep-CMA-ES (Ros & Hansen 2008): diagonal C has only n params to learn,
  // so both rates scale by (n+2)/3.
  double sep = (d + 2.0) / 3.0;
  es->c_1 = fmin(1.0, sep * 2 / (pow(d + 1.3, 2) + es->mu_eff));
  double p1 = 1.0 - es->c_1;
  double p2 = sep * 2.0 * (es->mu_eff - 2.0 + 1.0 / es->mu_eff) /
              (pow(d + 2.0, 2) + es->mu_eff);
  es->c_mu = p1 < p2 ? p1 : p2;
  es->p_sigma = alloc_vector(dim);
  es->p_c = alloc_vector(dim);
  es->generation = 0;

  es->rng = seed;
}

static double randn(uint64_t *rng) {
  double u1 = (double)(rng_next(rng) >> 11) * 0x1.0p-53;
  double u2 = (double)(rng_next(rng) >> 11) * 0x1.0p-53;
  if (u1 < 1e-12) {
    u1 = 1e-12;
  }
  return sqrt(-2.0 * log(u1)) * cos(2 * M_PI * u2);
}

void cmaes_ask(CMAES *es, double *x, double *y) {
  size_t lambda = (size_t)es->lambda_;
  for (size_t i = 0; i < lambda; i++) {
    for (size_t j = 0; j < es->dim; j++) {
      double z = randn(&es->rng); // z_k ~ N(0, I), same draw order as before
      y[i * es->dim + j] = sqrt(es->C[j]) * z;
      x[i * es->dim + j] = es->mean[j] + es->sigma * y[i * es->dim + j];
    }
  }
}

static void sort_indices_desc(size_t *idx, const double *fitness, size_t n) {
  for (size_t i = 0; i < n; i++) {
    idx[i] = i;
  }
  for (size_t i = 0; i < n; i++) {
    size_t key = idx[i];
    double key_fit = fitness[key];
    size_t j = i;
    while (j > 0 && fitness[idx[j - 1]] < key_fit) {
      idx[j] = idx[j - 1];
      j--;
    }
    idx[j] = key;
  }
}

void cmaes_tell(CMAES *es, const double *y, const double *fitness) {
  size_t idx[es->lambda_];
  sort_indices_desc(idx, fitness, (size_t)es->lambda_);

  // 1. Weighted average step (y_w) and mean update
  double y_w[es->dim];
  for (size_t j = 0; j < es->dim; j++) {
    y_w[j] = 0.0;
    for (size_t i = 0; i < (size_t)es->mu; i++) {
      y_w[j] += es->weights[i] * y[idx[i] * es->dim + j];
    }
    es->mean[j] += es->sigma * y_w[j];
  }

  // 2. Step-size evolution path (p_sigma) and sigma update
  double cs_scale = sqrt(es->c_sigma * (2.0 - es->c_sigma) * es->mu_eff);
  double norm_sq = 0.0;
  for (size_t j = 0; j < es->dim; j++) {
    es->p_sigma[j] = (1.0 - es->c_sigma) * es->p_sigma[j] +
                     cs_scale * (y_w[j] / sqrt(es->C[j]));
    norm_sq += es->p_sigma[j] * es->p_sigma[j];
  }
  double norm = sqrt(norm_sq);
  es->sigma *= exp((es->c_sigma / es->d_sigma) * (norm / es->chi_n - 1.0));

  // 3. Covariance evolution path (p_c) and diagonal C update
  double cc_scale = sqrt(es->c_c * (2.0 - es->c_c) * es->mu_eff);
  for (size_t j = 0; j < es->dim; j++) {
    es->p_c[j] = (1.0 - es->c_c) * es->p_c[j] + cc_scale * y_w[j];

    double rank_mu = 0.0;
    for (size_t i = 0; i < (size_t)es->mu; i++) {
      double yij = y[idx[i] * es->dim + j];
      rank_mu += es->weights[i] * yij * yij;
    }

    es->C[j] = (1.0 - es->c_1 - es->c_mu) * es->C[j] +
               es->c_1 * (es->p_c[j] * es->p_c[j]) + es->c_mu * rank_mu;
  }

  es->generation++;
}
