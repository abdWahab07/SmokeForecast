# SmogCast Phase 1 submission pack

Course: CC425 Concurrent Computing, CCP-1  
Phase: 1 — Analyze and baseline  
Activities: A1.1, A1.2, A1.3, A1.4

## Deliverables

| Activity | File |
|---|---|
| A1.1 Problem formulation | `docs/problem_formulation.md` |
| A1.2 Decomposition design | `docs/decomposition_design.md` |
| A1.3 Serial baseline and methodology | serial sources + `docs/measurement_methodology.md` |
| A1.4 Characterization model | `docs/performance_analysis.md` |

## Serial baseline map

| Requirement | Where it is implemented |
|---|---|
| Load input | `src/data_loader.cpp` |
| Validate input | `validate_scenario()` |
| Preprocessing / source assembly | `src/forecasting.cpp` |
| Forecasting stencil | `src/serial.cpp` |
| 48-hour integration | `run_serial_forecast()` |
| Hourly reductions | `src/reductions.cpp` |
| CSV output | `write_forecast_csv()` |
| Timing | `include/timer.hpp` and `src/main.cpp` |
| Invalid / missing data | exceptions in the loader and `main` |
| Unit checks | `tests/test_serial.cpp` |

## Dataset status

The instructor generator was not in the workspace. `scripts/generate_standin.py` writes a **STAND-IN** synthetic dataset. It is labeled in `meta.txt`. It is not real Lahore data and not the official course data.

Official A1.3 reference matching remains blocked until the instructor files and reference output are available.

## Assumptions the viva should mention

1. Double buffering is required because the stencil reads old neighbours.
2. Halo width is 1.
3. \(\lambda\), the exact upwind formula, and boundary inflow values were not fully numbered in the brief, so they are stated assumptions.
4. Step counts use the brief wind bound so they match the published table.
5. OpenMP, MPI and CUDA are designed in A1.2 and implemented in later phases.

## How to explain the stencil in one minute

For each cell, read the old centre and four neighbours. Compute diffusion from the 5-point Laplacian, subtract upwind advection, subtract decay, add the local emission, then write the new value into the second array. After the whole grid is updated, swap the arrays and start the next step.
