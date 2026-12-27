# Local Search for Maximum Cut

A C++17 comparison of best-improvement single-vertex flips, ε-threshold flips, a Kernighan–Lin (KL) neighborhood, and sequential greedy for undirected graphs with positive integer edge weights.

![Nine Gset instances compared by cut quality and solve time](docs/figures/gset_quality_time.svg)

KL yielded the highest median cut on all nine selected Gset graphs, reaching **98.01–99.09%** of the published reference cuts. Sequential greedy had the shortest median solve time on all nine instances in both timing batches. The ε = 0.10 method matched single flip's median cut on six instances. The [report](docs/report.pdf) explains the experimental design, the four-vertex KL example, and the greedy 2-approximation proof.

## Build and check

Run from the repository root with `g++` or a compatible C++17 compiler.

```sh
mkdir -p build
g++ -std=c++17 -O2 src/maxcut.cpp src/benchmark.cpp -o build/maxcut
g++ -std=c++17 -O2 -Isrc src/maxcut.cpp tests/smoke.cpp -o build/maxcut_smoke
./build/maxcut_smoke
```

The smoke checks exercise the `6 → 5 → 10` KL trial prefix, the greedy order example, and ε = 0 equivalence on deterministic starts. For Windows, use `build/maxcut.exe` and `build/maxcut_smoke.exe` as the output paths.

## Reproduce the nine-graph comparison

Use Python 3 and a C++17 compiler. The fetch script retrieves the nine inputs from the Stanford Gset archive and checks them against the digests used for the experiment. Results from these commands go to `reproduced_gset/`.

```sh
python -m pip install -r requirements.txt
python scripts/fetch_gset.py
python scripts/run_gset.py
python scripts/analyze_gset.py
```

The comparison uses five shared starting partitions for the search methods and five seeded orders for greedy. Each input has three serial timed repetitions per solver. We take the median of the three repetitions and then the median across the five starts or orders. Graph loading and input preparation are outside the measured interval. Reported percentages use published feasible cuts as denominators. Absolute runtime depends on the machine and compiler.

The original benchmark includes seeded synthetic graphs, an ε sweep, edge-weight controls, and three Gset instances. Generate the edge lists with `python scripts/generate_data.py`, then run `python scripts/run_experiments.py` and `python scripts/run_experiments.py --bonus`. The original inputs and counts are indexed by `data/manifest.csv`. Edge lists start with `n m`, followed by `u v weight` rows using one-based vertex IDs.

## Results and sources

- [`results/gset_summary.csv`](results/gset_summary.csv) provides the per-graph cut and solve-time medians. Both sets of raw timing measurements are included in `results/`.
- [`data/gset_references.csv`](data/gset_references.csv) lists the source URL, normalization value, and checksum for each instance. G24 uses the original BLS value of 13,337. The report documents the 13,377 value from ICLR 2025 and the effect of either denominator.
- [`docs/report.md`](docs/report.md) is the text version of the report. The chart source data and vector figures are available in `results/` and `docs/figures/`.

Benchmark references are drawn from the [Stanford Gset collection](https://web.stanford.edu/~yyye/yyye/Gset/), [Acikalin et al., ICLR 2025, Table 12](https://proceedings.iclr.cc/paper_files/paper/2025/file/e944bacecce6b06374ac39b260348db0-Paper-Conference.pdf#page=19), and [Benlic and Hao, BLS, Table 2](https://leria-info.univ-angers.fr/~jinkao.hao/papers/BenlicHaoMaxCut2012.pdf#page=13).
