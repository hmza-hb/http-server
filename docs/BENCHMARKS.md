# Benchmarks

Phase 6 measures **loopback HTTP throughput** with [wrk](https://github.com/wg/wrk). Numbers live only in `docs/results/`; this page describes how to reproduce them.

## Run

Build release, install `wrk` and `python3-matplotlib`, then:

```bash
scripts/bench/run_throughput.sh build/release/osweb
scripts/bench/plot_throughput.py
```

Environment overrides:

| Variable | Default | Meaning |
| --- | --- | --- |
| `OSWEB_BENCH_PORT` | `19090` | Listen port |
| `OSWEB_BENCH_THREADS` | `4` | `--threads` for `pool` |
| `OSWEB_BENCH_SEC` | `10` | wrk duration per mode |

Outputs:

- `docs/results/throughput.csv` — append-only log (`single` and `pool` per run)
- `docs/results/charts/throughput_modes.png` — bar chart of the latest row per mode

## Method

- Bind `127.0.0.1`, document root `www`, target `/index.html`
- wrk: `-t2 -c32 -d<duration>s`
- Compare `single` (one thread serves accepts) vs `pool` (worker threads + queue)

Report the CSV rows and chart in submissions; do not quote req/s in prose unless it appears in `throughput.csv`.