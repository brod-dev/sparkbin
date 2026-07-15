#include "render.h"

int spark_level(double v, double min, double max) {
    if (max <= min) return 0;
    double t = (v - min) / (max - min);
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    int lvl = (int)(t * 7.999);
    if (lvl > 7) lvl = 7;
    return lvl;
}

int ramp_color(double t) {
    /* Earthy sequential ramp: sage -> olive -> sand -> clay -> brick. */
    static const int stops[5] = {108, 143, 179, 173, 167};
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    int i = (int)(t * 4.999);
    if (i > 4) i = 4;
    return stops[i];
}

int bar_eighths(double v, double min, double max, int cells) {
    double lo = (min >= 0) ? 0.0 : min;
    double hi = (max <= 0) ? 0.0 : max;
    double range = hi - lo;
    if (range <= 0 || cells <= 0) return 0;
    double frac = (v - lo) / range;
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    int e = (int)(frac * cells * 8 + 0.5);
    if (e > cells * 8) e = cells * 8;
    return e;
}

void histogram(const double *v, size_t n, int bins, double min, double max, long *counts) {
    for (int i = 0; i < bins; i++) counts[i] = 0;
    if (bins <= 0) return;
    if (max <= min) {
        counts[0] = (long)n;
        return;
    }
    double w = (max - min) / bins;
    for (size_t i = 0; i < n; i++) {
        int b = (int)((v[i] - min) / w);
        if (b < 0) b = 0;
        if (b >= bins) b = bins - 1;
        counts[b]++;
    }
}
