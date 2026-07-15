#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include "stats.h"
#include "render.h"

#define VERSION "1.0.0"

static const char *BLOCKS[8] = {
    "▁","▂","▃","▄","▅","▆","▇","█"
};
/* eighth-cell partials, index 0..8 */
static const char *PARTIAL[9] = {
    " ","▏","▎","▍","▌","▋","▊","▉","█"
};

static int use_color = 1;

static void col_on(int code) { if (use_color) printf("\x1b[38;5;%dm", code); }
static void col_off(void)    { if (use_color) printf("\x1b[0m"); }

static void banner(FILE *f) {
    fprintf(f,
      "  ▁▃▅▇  sparkbin  v%s\n"
      "  turn a stream of numbers into a chart, right in your terminal\n", VERSION);
}

static void usage(FILE *f) {
    banner(f);
    fprintf(f,
      "\nUSAGE\n"
      "  sparkbin [OPTIONS] [FILE]\n"
      "  cat data.txt | sparkbin [OPTIONS]\n"
      "\nReads whitespace- or comma-separated numbers from FILE or stdin.\n"
      "\nVIEWS (combine freely; default is --spark --stats)\n"
      "  -s, --spark        one-line sparkline\n"
      "  -b, --bars         horizontal bar per value\n"
      "  -H, --hist         auto-binned histogram\n"
      "  -S, --stats        summary statistics\n"
      "\nOPTIONS\n"
      "  -w, --width N      chart width in cells (default 40)\n"
      "  -n, --bins N       histogram bins (default: auto)\n"
      "  -t, --title STR    heading shown above the output\n"
      "      --sort         sort values ascending before charting\n"
      "      --color        force ANSI color on\n"
      "      --no-color     disable ANSI color\n"
      "  -h, --help         show this help\n"
      "  -v, --version      show version\n"
      "\nEXAMPLES\n"
      "  seq 1 20 | sparkbin --bars\n"
      "  sparkbin --hist --bins 8 latencies.txt\n");
}

/* Parse all numbers out of a text buffer. Returns malloc'd array; sets *out_n. */
static double *parse_numbers(const char *buf, size_t *out_n) {
    size_t cap = 64, n = 0;
    double *v = (double *)malloc(cap * sizeof(double));
    const char *p = buf;
    while (*p) {
        while (*p && !(isdigit((unsigned char)*p) || *p=='-' || *p=='+' || *p=='.')) p++;
        if (!*p) break;
        char *end;
        double d = strtod(p, &end);
        if (end == p) { p++; continue; }
        if (n == cap) { cap *= 2; v = (double *)realloc(v, cap * sizeof(double)); }
        v[n++] = d;
        p = end;
    }
    *out_n = n;
    return v;
}

static char *read_stream(FILE *f) {
    size_t cap = 4096, len = 0;
    char *buf = (char *)malloc(cap);
    size_t r;
    while ((r = fread(buf + len, 1, cap - len, f)) > 0) {
        len += r;
        if (len == cap) { cap *= 2; buf = (char *)realloc(buf, cap); }
    }
    buf[len] = '\0';
    return buf;
}

static void fmt_num(char *dst, size_t sz, double x) {
    if (x == (long long)x && x < 1e15 && x > -1e15)
        snprintf(dst, sz, "%lld", (long long)x);
    else
        snprintf(dst, sz, "%.4g", x);
}

static void render_spark(const double *v, size_t n, double mn, double mx) {
    for (size_t i = 0; i < n; i++) {
        int lvl = spark_level(v[i], mn, mx);
        double t = (mx > mn) ? (v[i]-mn)/(mx-mn) : 0.0;
        col_on(ramp_color(t));
        fputs(BLOCKS[lvl], stdout);
        col_off();
    }
    putchar('\n');
}

static void render_bars(const double *v, size_t n, double mn, double mx, int width) {
    char lbl[32];
    int lblw = 0;
    for (size_t i = 0; i < n; i++) {
        fmt_num(lbl, sizeof lbl, v[i]);
        int L = (int)strlen(lbl);
        if (L > lblw) lblw = L;
    }
    for (size_t i = 0; i < n; i++) {
        fmt_num(lbl, sizeof lbl, v[i]);
        printf("%*s │ ", lblw, lbl);
        int e = bar_eighths(v[i], mn, mx, width);
        int full = e / 8, rem = e % 8;
        double t = (mx > mn) ? (v[i]-mn)/(mx-mn) : 0.0;
        col_on(ramp_color(t));
        for (int k = 0; k < full; k++) fputs(PARTIAL[8], stdout);
        if (rem) fputs(PARTIAL[rem], stdout);
        col_off();
        putchar('\n');
    }
}

static void render_hist(const double *v, size_t n, double mn, double mx, int bins, int width) {
    long *counts = (long *)calloc(bins, sizeof(long));
    histogram(v, n, bins, mn, mx, counts);
    long cmax = 0;
    for (int i = 0; i < bins; i++) if (counts[i] > cmax) cmax = counts[i];
    double w = (mx > mn) ? (mx - mn) / bins : 0.0;
    char a[32], b[32];
    int edgew = 0;
    for (int i = 0; i <= bins; i++) {
        fmt_num(a, sizeof a, mn + w * i);
        int L = (int)strlen(a);
        if (L > edgew) edgew = L;
    }
    for (int i = 0; i < bins; i++) {
        fmt_num(a, sizeof a, mn + w * i);
        fmt_num(b, sizeof b, mn + w * (i + 1));
        printf("%*s–%-*s │ ", edgew, a, edgew, b);
        int e = (cmax > 0) ? bar_eighths((double)counts[i], 0, (double)cmax, width) : 0;
        int full = e / 8, rem = e % 8;
        double t = (cmax > 0) ? (double)counts[i] / (double)cmax : 0.0;
        col_on(ramp_color(t));
        for (int k = 0; k < full; k++) fputs(PARTIAL[8], stdout);
        if (rem) fputs(PARTIAL[rem], stdout);
        col_off();
        printf("  %ld\n", counts[i]);
    }
    free(counts);
}

static void render_stats(Stats s) {
    char buf[32];
    const char *labels[] = {"count","min","max","mean","median","stddev","sum"};
    double vals[]        = {(double)s.count, s.min, s.max, s.mean, s.median, s.stddev, s.sum};
    for (int i = 0; i < 7; i++) {
        if (i == 0) snprintf(buf, sizeof buf, "%zu", s.count);
        else fmt_num(buf, sizeof buf, vals[i]);
        col_on(240);
        printf("  %-7s", labels[i]);
        col_off();
        printf("%s\n", buf);
    }
}

int main(int argc, char **argv) {
    int want_spark = 0, want_bars = 0, want_hist = 0, want_stats = 0;
    int width = 40, bins = 0, do_sort = 0, force_color = 0, force_nocolor = 0;
    const char *title = NULL, *file = NULL;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a,"-h")||!strcmp(a,"--help")) { usage(stdout); return 0; }
        else if (!strcmp(a,"-v")||!strcmp(a,"--version")) { banner(stdout); return 0; }
        else if (!strcmp(a,"-s")||!strcmp(a,"--spark")) want_spark = 1;
        else if (!strcmp(a,"-b")||!strcmp(a,"--bars")) want_bars = 1;
        else if (!strcmp(a,"-H")||!strcmp(a,"--hist")) want_hist = 1;
        else if (!strcmp(a,"-S")||!strcmp(a,"--stats")) want_stats = 1;
        else if (!strcmp(a,"--sort")) do_sort = 1;
        else if (!strcmp(a,"--color")) force_color = 1;
        else if (!strcmp(a,"--no-color")) force_nocolor = 1;
        else if (!strcmp(a,"-w")||!strcmp(a,"--width")) { if (++i<argc) width = atoi(argv[i]); }
        else if (!strcmp(a,"-n")||!strcmp(a,"--bins")) { if (++i<argc) bins = atoi(argv[i]); }
        else if (!strcmp(a,"-t")||!strcmp(a,"--title")) { if (++i<argc) title = argv[i]; }
        else if (a[0]=='-' && a[1]) { fprintf(stderr,"sparkbin: unknown option '%s'\n", a); return 2; }
        else file = a;
    }

    if (width < 1) width = 1;
    if (width > 200) width = 200;

    if (!want_spark && !want_bars && !want_hist && !want_stats) {
        want_spark = 1; want_stats = 1;
    }

    use_color = isatty(fileno(stdout));
    if (force_color) use_color = 1;
    if (force_nocolor) use_color = 0;

    FILE *in = stdin;
    if (file) {
        in = fopen(file, "r");
        if (!in) { fprintf(stderr, "sparkbin: cannot open '%s'\n", file); return 1; }
    }
    char *raw = read_stream(in);
    if (file) fclose(in);

    size_t n;
    double *v = parse_numbers(raw, &n);
    free(raw);

    if (n == 0) {
        fprintf(stderr, "sparkbin: no numbers found. Try 'sparkbin --help'.\n");
        free(v);
        return 1;
    }

    if (do_sort) qsort(v, n, sizeof(double), cmp_double);

    Stats s = stats_compute(v, n);
    double mn = s.min, mx = s.max;

    if (bins <= 0) {
        /* Freedman-ish default: ~sqrt(n), clamped. */
        int b = 1; while (b*b < (int)n) b++;
        bins = b; if (bins < 3) bins = 3; if (bins > 20) bins = 20;
    }

    if (title) {
        col_on(179);
        printf("%s\n", title);
        col_off();
        for (size_t i = 0; i < strlen(title); i++) putchar('-');
        putchar('\n');
    }

    int first = 1;
    if (want_spark) { render_spark(v, n, mn, mx); first = 0; }
    if (want_bars)  { if (!first) putchar('\n'); render_bars(v, n, mn, mx, width); first = 0; }
    if (want_hist)  { if (!first) putchar('\n'); render_hist(v, n, mn, mx, bins, width); first = 0; }
    if (want_stats) { if (!first) putchar('\n'); render_stats(s); }

    free(v);
    return 0;
}
