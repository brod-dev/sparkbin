<p align="center">
  <img src="logo.svg" width="96" height="96" alt="sparkbin logo">
</p>

<h1 align="center">sparkbin</h1>

<p align="center">Turn a stream of numbers into a chart, right in your terminal.</p>

<p align="center">
  <img src="screenshot.png" alt="sparkbin rendering a sparkline, histogram and stats for API latencies" width="820">
</p>

## What it is

`sparkbin` is a tiny, single-binary command-line tool that reads numbers from a
file or a pipe and draws them — as a one-line sparkline, a horizontal bar chart,
an auto-binned histogram, or a compact stats summary. No runtime, no config, no
network. Just pipe numbers in and get a picture out.

It's built to live in a pipeline:

```sh
seq 1 30 | sparkbin
awk '{print $9}' access.log | sparkbin --hist
kubectl top pods --no-headers | awk '{print $3}' | tr -d 'm' | sparkbin --bars
```

## Who it's for

Developers, SREs, and data-minded people who spend their day in a terminal and
want a fast visual read on a column of numbers — response times, build
durations, row counts, benchmark results — without opening a notebook or a
spreadsheet.

## Features

- **Four views, freely combined** — `--spark`, `--bars`, `--hist`, `--stats`.
- **Functional color** — bars and blocks are tinted along a sequential
  earthy ramp (low → high), so magnitude reads at a glance. Histogram bars are
  shaded by bucket density.
- **Sub-cell precision** — bars use eighth-block glyphs for smooth lengths.
- **Smart defaults** — histogram bin count is chosen automatically from the
  sample size; override with `--bins`.
- **Pipe-aware** — color turns itself off when output isn't a terminal, so
  redirected output stays clean. Force it either way with `--color` / `--no-color`.
- **Forgiving input** — whitespace- or comma-separated, and non-numeric tokens
  are skipped, so messy `awk`/`cut` output just works.
- **Zero dependencies** — one C11 source tree, links only against libm.

## Build & run

Requires a C compiler and `make`.

```sh
make          # builds ./bin/sparkbin
make test     # builds and runs the unit tests
```

Then use it:

```sh
./bin/sparkbin --help
seq 1 50 | ./bin/sparkbin --bars --width 30
```

Copy `bin/sparkbin` anywhere on your `PATH` to install.

## Usage

```
sparkbin [OPTIONS] [FILE]
cat data.txt | sparkbin [OPTIONS]

VIEWS (combine freely; default is --spark --stats)
  -s, --spark        one-line sparkline
  -b, --bars         horizontal bar per value
  -H, --hist         auto-binned histogram
  -S, --stats        summary statistics

OPTIONS
  -w, --width N      chart width in cells (default 40)
  -n, --bins N       histogram bins (default: auto)
  -t, --title STR    heading shown above the output
      --sort         sort values ascending before charting
      --color        force ANSI color on
      --no-color     disable ANSI color
  -h, --help         show this help
  -v, --version      show version
```

## License

MIT — see [LICENSE](LICENSE).
