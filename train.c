#include "cmaes.h"
#include "eval.h"
#include "game.h"
#include "nn.h"
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define N_GENS 300
#define LAMBDA 96 // default 4+3ln(n) ~ 22 too small for noisy fitness
#define INIT_SIGMA 0.5
#define TRAIN_SEED 89
#define VAL_SEED 1000
#define N_TRAIN 5
#define N_VAL 15
#define PATIENCE 100 // stop early
#define VAL_EVERY 5  // validation is quite expensive
#define MAX_THREADS 32

static double mean_score(const double *theta, int n, uint64_t base) {
  double total = 0.0;
  for (int i = 0; i < n; i++) {
    total += evaluate_episode(theta, HARD, base + (uint64_t)i);
  }
  return total / n;
}

static int cmp_double(const void *a, const void *b) {
  double x = *(const double *)a;
  double y = *(const double *)b;
  return (x > y) - (x < y);
}

// Mean and worst are reported for context.
static double validate_score(const double *theta, int n, uint64_t base,
                             double *mean_out, double *worst_out) {
  double scores[64];
  double total = 0.0;
  for (int i = 0; i < n; i++) {
    scores[i] = evaluate_episode(theta, HARD, base + (uint64_t)i);
    total += scores[i];
  }
  qsort(scores, (size_t)n, sizeof(double), cmp_double);
  *mean_out = total / n;
  *worst_out = scores[0];
  return scores[n / 2];
}

typedef struct {
  const double *x;
  double *fitness;
  size_t dim;
  int start;
  int end;
  uint64_t base;
} EvalJob;

// Each candidate is fully independent
static void *eval_worker(void *arg) {
  EvalJob *job = arg;
  for (int k = job->start; k < job->end; k++) {
    job->fitness[k] =
        mean_score(&job->x[(size_t)k * job->dim], N_TRAIN, job->base);
  }
  return NULL;
}

int main(int argc, char **argv) {
  int gens = argc > 1 ? atoi(argv[1]) : N_GENS;
  if (gens <= 0) {
    gens = N_GENS;
  }

  int lambda = argc > 2 ? atoi(argv[2]) : LAMBDA;
  if (lambda < 4) {
    lambda = LAMBDA;
  }

  CMAES es;
  cmaes_init(&es, N_PARAMS, INIT_SIGMA, TRAIN_SEED, lambda);

  double *x = malloc((size_t)es.lambda_ * es.dim * sizeof(double));
  double *y = malloc((size_t)es.lambda_ * es.dim * sizeof(double));
  double *fitness = malloc((size_t)es.lambda_ * sizeof(double));
  double best_theta[N_PARAMS] = {0};
  double best_val = -1e30;
  double best_mean = -1e30;
  int stale = 0;

  long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
  int nthreads = (ncpu > 0 ? (int)ncpu : 1);
  if (nthreads > es.lambda_) {
    nthreads = es.lambda_;
  }
  if (nthreads > MAX_THREADS) {
    nthreads = MAX_THREADS;
  }
  if (nthreads < 1) {
    nthreads = 1;
  }
  printf("Using %d thread(s), lambda %d\n", nthreads, es.lambda_);

  double val = 0.0;
  double val_mean = 0.0;
  double val_worst = 0.0;

  for (int gen = 0; gen < gens; gen++) {
    cmaes_ask(&es, x, y);
    uint64_t base = TRAIN_SEED + (uint64_t)gen * 1000;

    int chunk = (es.lambda_ + nthreads - 1) / nthreads;
    pthread_t tids[MAX_THREADS];
    EvalJob jobs[MAX_THREADS];
    int spawned = 0;
    for (int t = 0; t < nthreads; t++) {
      int start = t * chunk;
      int end = start + chunk;
      if (end > es.lambda_) {
        end = es.lambda_;
      }
      if (start >= end) {
        break;
      }
      jobs[t] = (EvalJob){x, fitness, es.dim, start, end, base};
      if (pthread_create(&tids[spawned], NULL, eval_worker, &jobs[t]) == 0) {
        spawned++;
      } else {
        eval_worker(&jobs[t]); // fall back to inline work
      }
    }
    for (int t = 0; t < spawned; t++) {
      pthread_join(tids[t], NULL);
    }

    double gen_best = -1e30;
    double gen_sum = 0.0;
    for (int k = 0; k < es.lambda_; k++) {
      gen_sum += fitness[k];
      if (fitness[k] > gen_best) {
        gen_best = fitness[k];
      }
    }

    cmaes_tell(&es, y, fitness);

    // Validate the updated mean on a held-out set and keep the best one.
    // Median is robust to a few unlucky seeds; mean breaks ties.
    if (gen % VAL_EVERY == 0) {
      val = validate_score(es.mean, N_VAL, VAL_SEED, &val_mean, &val_worst);
      if (val > best_val + 1e-9 ||
          (val > best_val - 1e-9 && val_mean > best_mean)) {
        best_val = val;
        best_mean = val_mean;
        stale = 0;
        memcpy(best_theta, es.mean, N_PARAMS * sizeof(double));
      } else {
        stale += VAL_EVERY;
      }
    }

    if (gen % 25 == 0) {
      printf("gen %3d | best %6.1f | avg %6.1f | sigma %.4f | val %6.1f | "
             "mean %6.1f | worst %6.1f | best val %6.1f | stale %2d\n",
             gen, gen_best, gen_sum / es.lambda_, es.sigma, val, val_mean,
             val_worst, best_val, stale);
      fflush(stdout);
    }

    if (PATIENCE > 0 && stale >= PATIENCE) {
      printf("No validation improvement for %d generations, stopping at "
             "gen %d.\n",
             PATIENCE, gen);
      break;
    }
  }

  FILE *f = fopen("best_theta.bin", "wb");
  if (f) {
    fwrite(best_theta, sizeof(double), N_PARAMS, f);
    fclose(f);
    printf("Saved best_theta (median %.1f, mean %.1f) to best_theta.bin\n",
           best_val, best_mean);
  } else {
    perror("fopen");
  }

  free(x);
  free(y);
  free(fitness);
  free_cmaes(&es);
  return 0;
}
