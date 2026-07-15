#ifndef STATS_H
#define STATS_H
#include <stddef.h>

typedef struct {
    size_t count;
    double min, max, sum, mean, median, stddev;
} Stats;

/* Compute summary statistics. Operates on a private copy, so v is not modified. */
Stats stats_compute(const double *v, size_t n);

int cmp_double(const void *a, const void *b);
double clamp01(double x);

#endif
