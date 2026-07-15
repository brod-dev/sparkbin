#include "stats.h"
#include <stdlib.h>
#include <math.h>

int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

double clamp01(double x) {
    if (x < 0.0) return 0.0;
    if (x > 1.0) return 1.0;
    return x;
}

Stats stats_compute(const double *v, size_t n) {
    Stats s;
    s.count = n;
    if (n == 0) {
        s.min = s.max = s.sum = s.mean = s.median = s.stddev = 0.0;
        return s;
    }
    double *c = (double *)malloc(n * sizeof(double));
    for (size_t i = 0; i < n; i++) c[i] = v[i];
    qsort(c, n, sizeof(double), cmp_double);

    s.min = c[0];
    s.max = c[n - 1];
    double sum = 0.0;
    for (size_t i = 0; i < n; i++) sum += c[i];
    s.sum = sum;
    s.mean = sum / (double)n;
    if (n % 2) s.median = c[n / 2];
    else s.median = (c[n / 2 - 1] + c[n / 2]) / 2.0;

    double sq = 0.0;
    for (size_t i = 0; i < n; i++) {
        double d = c[i] - s.mean;
        sq += d * d;
    }
    s.stddev = sqrt(sq / (double)n);
    free(c);
    return s;
}
