# Concurrent Queue Framework

A C++20 learning project exploring single-producer/single-consumer queues. I built
an atomic ring buffer and a harness to compare it with Boost, Rigtorp, and
Moodycamel under continuous, slow-consumer, and bursty workloads.

The custom queue uses a spare slot to distinguish full from empty and acquire/release
ordering to publish items and release storage. Tests cover FIFO ordering, capacity,
wraparound, and concurrent transfers. The harness verifies every measured transfer
and measures throughput and p50/p99/p99.9 transfer latency across CPU placements.

## Results

On a Ryzen 7 3700X, the custom queue reached a median **328 million transfers/s**
under continuous traffic on separate cores (requested capacity 1,024). Rigtorp
reached 318 million/s; with simulated consumer work, all four were around 7 million/s.

![Continuous throughput on separate cores, capacity 1,024](benchmark-results/2026-10-21-ryzen-3700x/plots/baseline-throughput-cores-cap1024.png)

[Results and full measurements →](benchmark-results/2026-10-21-ryzen-3700x/RESULTS.md)

These are measurements of the queues under this harness's retry policy and tested
conditions. They illustrate how workload and placement affect the comparison.

## Build and test

Requires a C++20 compiler and standard library with `std::jthread` support,
CMake 3.20+, Git, and internet access for the first
configuration. On macOS, install the Xcode Command Line Tools (`xcode-select --install`)
and install CMake and Git if needed.

CMake downloads the project libraries into the build directory automatically;
a system Boost installation is not required. Versions are defined in
[`cmake/Dependencies.cmake`](cmake/Dependencies.cmake):

| Library | Pinned version |
| --- | --- |
| Boost | 1.85.0 archive, verified with SHA-256 |
| Rigtorp SPSCQueue | Commit `1053918dbd251fbff69b24ef27fa5d51c29ec2af` |
| Moodycamel readerwriterqueue | Commit `6867b56452352acf077fccd5f6cc7e3a8cfde0fb` |
| Catch2 | 3.5.2, pinned to its release commit |

Thread support comes from the platform toolchain and is detected by CMake.
Commit dependency declarations and pins, not downloaded sources or build outputs.
To update a library, change its pin (and archive checksum, if applicable), then
build and run the tests from a fresh build directory.

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j 2
ctest --test-dir build-release --output-on-failure
```

If your Apple toolchain reports that `std::jthread` is missing, use a compiler
and standard library that support it. For example, with Homebrew GCC 15 installed:

```sh
cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-15
cmake --build build-gcc -j 2
ctest --test-dir build-gcc --output-on-failure
```

Use a separate build directory when changing compilers.

## Run benchmarks

```sh
# Standard matrix: workloads, measurement modes, placements, and selected capacities
python3 tools/run_benchmark_matrix.py

# One focused comparison
./build-release/benchmarks --workload consumer --mode throughput \
  --items 10000000 --repetitions 5 --warmup 1000000 \
  --affinity cores --output results/consumer-cores

./build-release/benchmarks --help
```

The matrix requires Python 3, Linux, and available SMT sibling threads. It runs
480 measurements sequentially in about 7 minutes on this machine. Each new
`results/matrix-.../` directory contains:

- `raw/`: one CSV per configuration, retaining every measured repetition.
- `throughput_summary.csv` and `latency_summary.csv`: medians, observed min/max,
  run durations, and retries per item. Units are named in the columns.
- `metadata.json`: commands, machine/build details, source version, and run status.

Use `--dry-run` to inspect commands or `--summarize results/matrix-...` to recreate
summaries from saved raw CSVs. Build again after changing C++ source; the runner
uses the existing executable.

### Plot latency and throughput

Set up the optional Matplotlib dependency in a local virtual environment:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r tools/requirements-plot.txt

# Run the matrix and generate charts after measurements finish
.venv/bin/python tools/run_benchmark_matrix.py --plot

# Regenerate summaries and charts for a saved matrix without running benchmarks
.venv/bin/python tools/run_benchmark_matrix.py --summarize results/matrix-... --plot
```

The plotting function reads `throughput_summary.csv` and `latency_summary.csv`
and saves one PNG per configuration under that matrix's `plots/` directory.
Charts compare queues using throughput in millions of items/second and p50,
p99, and p99.9 latency in microseconds.

The C++ executable exports data as CSV; its `--output` chooses the prefix, not a format.
For individual runs, `--affinity none` works without CPU pinning. Reusing an
executable output prefix replaces its CSV; the matrix creates a fresh directory.
