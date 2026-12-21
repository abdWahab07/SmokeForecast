# A1.3 Measurement methodology

## Baseline program

The serial baseline is `smogcast --mode serial`. It:

1. loads and validates the dataset
2. integrates 48 hours with double buffering
3. reduces the field every simulated hour
4. writes CSV products
5. records wall-clock times

## Timed region

Every reported time uses `std::chrono::steady_clock` (wall clock).

| Name | What is included |
|---|---|
| `load_s` | reading and validating all input files |
| `compute_s` | boundary updates + stencil steps for the requested members |
| `reduce_s` | hourly district, exposure, threshold and hotspot reductions |
| `write_s` | writing CSV output |
| `total_s` | sum of the four parts above |

R1 cares about the full product, so `total_s` is the deadline number. Characterization also reports the split so the serial fraction can be estimated.

Input generation is **not** included in the forecast timing.

## Repetitions and reported statistic

Each experiment is repeated. The rubric asks for repetitions with the **minimum** reported, because the minimum is the least disturbed by background load. Mean, min, max and standard deviation are also stored when several repetitions exist.

Phase 1 development runs use 3 repetitions unless a run is too long; that choice is written next to the numbers.

## Platform and compiler flags

Recorded with every result table:

- CPU, RAM, OS
- compiler name and version
- flags: Release `-O2`
- dataset label
- tier, member count, repetition count

## Correctness checks before timing

1. `test_serial` must pass: published step counts, uniform-field decay, diffusion, upwind direction, double buffering, reduction.
2. A second serial run with the same inputs must reproduce the same CSV values.
3. Official A1.3 still requires a match against the **instructor reference**. That comparison is pending until the official data arrive.

## Dataset rule

Stand-in timings characterize the **program**, not official Lahore conditions. They are labeled `STAND-IN` in `meta.txt` and in the result tables.

## What is not claimed

No OpenMP, MPI or CUDA timing is reported in Phase 1. No number in the result files was typed by hand.
