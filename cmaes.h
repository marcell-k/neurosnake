#pragma once

#include <stddef.h>
#include <stdint.h>

// Covariance matrix adaptation evolution strategy.

typedef struct CMAES {
  size_t dim;
  int lambda_;     // population size
  int mu;          // nmb of parents
  double *weights; // (mu, )
  double mu_eff;   // `1/sum(weights^2)`
  double *mean;    // (dim, )
  double *C;       // covariance matrix, (dim, dim)
  double sigma;    // step size

  // step - size adaptation(CSA) constants
  double c_sigma;
  double d_sigma; // E||N(0, I)||, standard approximation
  double chi_n;

  // covariance adaptation constants
  double c_c;
  double c_1;
  double c_mu;
  double *p_sigma; // evolution path for sigma
  double *p_c;     // evolution path for C
  size_t generation;

  uint64_t rng;
} CMAES;

void free_cmaes(CMAES *es);
// lambda <= 0: default 4 + 3 ln(n).
void cmaes_init(CMAES *es, size_t n, double sigma, uint64_t seed, int lambda);
void cmaes_tell(CMAES *es, const double *y, const double *fitness);
// Sample `lambda_` candidates from `N(mean, sigma^2 * C)`.
void cmaes_ask(CMAES *es, double *x, double *y);
