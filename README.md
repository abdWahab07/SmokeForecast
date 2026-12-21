# SmogCast — Phase 1

A 48-hour PM2.5 dispersion baseline for the CC425 CCP-1 project.

This repository currently contains the **serial Phase 1** work:

- problem formulation
- decomposition design
- serial stencil baseline
- measurement methodology
- analytical performance model

OpenMP, MPI and CUDA are designed in the Phase 1 notes and are scheduled for later phases.

## Dataset warning

The course brief requires the instructor-supplied synthetic generator. That generator was not present when this Phase 1 tree was written.

`scripts/generate_standin.py` creates a clearly labeled **STAND-IN** dataset for development. It is not real Lahore air-quality data.

## Model

Each cell is updated with the brief's explicit stencil:

- 5-point diffusion with \(K = 50\,\mathrm{m}^2/\mathrm{s}\)
- first-order upwind advection
- decay \(\lambda = 1.0 \times 10^{-5}\,\mathrm{s}^{-1}\) (stated assumption)
- local emissions from traffic, industry/kilns and eastern crop burning

The program uses double buffering. Every hour it writes district statistics, population-weighted exposure, threshold counts and the top-20 hotspots.

## Build

On this Windows machine a direct MinGW build script is provided:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/compile_direct.ps1
```

CMake is also described in `CMakeLists.txt`:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build.ps1
```

On Linux:

```bash
bash scripts/build.sh
```

## Generate stand-in data

```powershell
py -3 scripts/generate_standin.py --tier S --members 16
py -3 scripts/generate_standin.py --tier M --members 16
```

## Run the serial baseline

```powershell
.\build\smogcast.exe --mode serial --tier S --data data/standin/S --out results/csv/serial_S --members 1 --reps 3
.\build\test_serial.exe
```

## Phase 1 documents

- `docs/problem_formulation.md`
- `docs/decomposition_design.md`
- `docs/measurement_methodology.md`
- `docs/performance_analysis.md`
- `docs/phase1_submission.md`

## AI usage disclosure

An AI assistant was used to:

- inspect the empty workspace and the CC425 CCP brief
- explain the stencil, double buffering, halo width and Foster's decomposition
- suggest C++ module structure, tests and Phase 1 documentation
- help install a local MinGW toolchain after the machine had no C++ compiler

The submitted code and documents must be read and explainable by the student in the oral defense. AI assistance is disclosed here and is not presented as unaided original authorship.

No benchmark table in this Phase 1 pack was fabricated. Forecast timings are reported only after an actual serial run.
