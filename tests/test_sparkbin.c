#include <stdio.h>
#include <math.h>
#include "../src/stats.h"
#include "../src/render.h"

static int failures = 0;
static int checks = 0;

#define OKF(cond, msg) do { checks++; if (!(cond)) { failures++; \
    printf("  FAIL: %s\n", msg); } } while (0)

static int close(double a, double b) { return fabs(a - b) < 1e-9; }

int main(void) {
    printf("sparkbin unit tests\n");

    /* stats on {1,2,3,4,5} */
    double a[] = {1,2,3,4,5};
    Stats s = stats_compute(a, 5);
    OKF(s.count == 5, "count == 5");
    OKF(close(s.min, 1), "min == 1");
    OKF(close(s.max, 5), "max == 5");
    OKF(close(s.sum, 15), "sum == 15");
    OKF(close(s.mean, 3), "mean == 3");
    OKF(close(s.median, 3), "median odd == 3");
    OKF(close(s.stddev, sqrt(2.0)), "stddev == sqrt(2)");

    /* median with even count */
    double b[] = {1,2,3,4};
    Stats s2 = stats_compute(b, 4);
    OKF(close(s2.median, 2.5), "median even == 2.5");

    /* stats does not mutate input */
    double u[] = {3,1,2};
    stats_compute(u, 3);
    OKF(u[0]==3 && u[1]==1 && u[2]==2, "input not mutated");

    /* empty */
    Stats se = stats_compute(NULL, 0);
    OKF(se.count == 0 && close(se.mean, 0), "empty stats zeroed");

    /* clamp01 */
    OKF(close(clamp01(-1), 0), "clamp01 low");
    OKF(close(clamp01(2), 1), "clamp01 high");
    OKF(close(clamp01(0.5), 0.5), "clamp01 mid");

    /* spark_level */
    OKF(spark_level(1, 1, 5) == 0, "spark min -> 0");
    OKF(spark_level(5, 1, 5) == 7, "spark max -> 7");
    OKF(spark_level(3, 1, 5) >= 3 && spark_level(3,1,5) <= 4, "spark mid ~ 3-4");
    OKF(spark_level(2, 2, 2) == 0, "spark flat -> 0");

    /* ramp_color endpoints */
    OKF(ramp_color(0.0) == 108, "ramp low = 108");
    OKF(ramp_color(1.0) == 167, "ramp high = 167");
    OKF(ramp_color(0.5) == 179, "ramp mid = 179");

    /* bar_eighths */
    OKF(bar_eighths(10, 0, 10, 20) == 160, "bar full = cells*8");
    OKF(bar_eighths(0, 0, 10, 20) == 0, "bar zero = 0");
    OKF(bar_eighths(5, 0, 10, 20) == 80, "bar half = 80");
    OKF(bar_eighths(1, 0, 0, 20) == 0, "bar degenerate range = 0");

    /* histogram */
    double h[] = {0,1,2,3};
    long counts[2];
    histogram(h, 4, 2, 0, 3, counts);
    OKF(counts[0] == 2 && counts[1] == 2, "histogram splits 2/2");
    long c1[1];
    histogram(h, 4, 1, 5, 5, c1);
    OKF(c1[0] == 4, "histogram degenerate range -> all in bin0");

    printf("\n%d checks, %d failures\n", checks, failures);
    if (failures) { printf("TESTS FAILED\n"); return 1; }
    printf("ALL TESTS PASSED\n");
    return 0;
}
