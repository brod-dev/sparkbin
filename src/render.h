#ifndef RENDER_H
#define RENDER_H
#include <stddef.h>

/* Sparkline block level 0..7 for a value within [min,max]. */
int spark_level(double v, double min, double max);

/* Map normalized t in [0,1] to an xterm-256 color code on the brand ramp. */
int ramp_color(double t);

/* Length of a horizontal bar, measured in eighth-cells, for a bar of
   `cells` full cells. Non-negative data anchors at zero. */
int bar_eighths(double v, double min, double max, int cells);

/* Bin values into `bins` buckets over [min,max]; fills counts[bins]. */
void histogram(const double *v, size_t n, int bins, double min, double max, long *counts);

#endif
