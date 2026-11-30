# Concurrent Queue Framework

A C++20 learning project exploring single-producer/single-consumer queues. I built
an atomic ring buffer and a harness to compare it with Boost, Rigtorp, and
Moodycamel under continuous, slow-consumer, and bursty workloads.

The custom queue uses logical read/write counters, power-of-two storage, and
acquire/release ordering to publish items and release storage. Tests cover FIFO ordering, capacity,
wraparound, and concurrent transfers. The harness verifies every measured transfer
and measures throughput and p50/p99/p99.9 transfer latency across CPU placements.

## Results

On a Ryzen 7 3700X, the custom queue reached a median of **294 million transfers/s** under continuous traffic on separate physical cores with a requested capacity of 1,024, increasing to **317 million transfers/s** at a capacity of 16,384.

Performance varied considerably with workload, queue capacity and CPU placement. Under simulated consumer work, all four implementations achieved approximately 7 million transfers/s on separate cores.

Larger queue capacities improved continuous throughput for the custom implementation but were also associated with substantially higher transfer latency in the separate latency measurements.

These results represent measurements under the harness's retry policy and tested conditions, rather than universal performance rankings. Requested capacities are consistent across implementations, although actual allocated capacities may differ.

The charts below show the 2 December measurements with producer and consumer pinned
to separate physical cores, at a requested capacity of 1,024. Bars show medians
across five repetitions; error bars show observed min/max.

![Continuous throughput pinned to separate cores, capacity 1,024](benchmark-results/2026-12-02-ryzen-3700x/plots/baseline-throughput-cores-cap1024.png)

![Continuous p50, p99, and p99.9 latency pinned to separate cores, capacity 1,024](benchmark-results/2026-12-02-ryzen-3700x/plots/baseline-latency-cores-cap1024.png)

Throughput and latency are measured in separate runs. Transfer latency includes
waiting to enqueue and time in the queue.

- **8 October:** Initial benchmark readings.
- **21 October:** The queue now caches the opposite thread's index and uses bitmask indexing into power-of-two storage; the harness retry policy also changed.
- **2 December:** Fixed a small build bug by declaring the harness helpers before the template that calls them, then reran the benchmarks.

Custom continuous throughput pinned to separate cores, in **million transfers/second**:

| Requested capacity | 8 October | 21 October | 2 December |
|---|---:|---:|---:|
| 64 | 75.7 | 82.1 | 83.7 |
| 1,024 | 99.0 | 327.8 | 294.0 |
| 16,384 | 108.2 | 305.7 | 316.7 |

These snapshots compare complete runs rather than isolate individual optimisations;
the latest build fix does not itself explain the performance differences.

[Latest measurements and charts](benchmark-results/2026-12-02-ryzen-3700x/) ·
[21 October results](benchmark-results/2026-10-21-ryzen-3700x/) ·
[8 October measurements](benchmark-results/2026-10-08-ryzen-3700x/)

The harness counts retries per worker across the whole run. After
`clamp(capacity * 4, 32, 2048)` failed attempts, every subsequent failed attempt
yields; the counter does not reset after a successful transfer. Requested capacity
is shared across queues, but Moodycamel may reserve a larger actual capacity.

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
