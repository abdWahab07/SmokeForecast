# A1.4 Baseline characterization and performance model

This note is the Phase 1 performance model. It uses the brief's work table and the serial program structure. It does **not** contain invented wall-clock timings.

## Work table verification

The brief fixes \(K = 50\,\mathrm{m}^2/\mathrm{s}\) and \(|u|,|v| \le 3\,\mathrm{m}/\mathrm{s}\). The stable step is

\[
\Delta t \le 0.9 \Big/ \left(\frac{6}{\Delta x} + \frac{4K}{\Delta x^2}\right).
\]

The serial code then chooses the smallest integer number of steps that fills each hour and still respects that bound.

| Tier | \(\Delta x\) | Grid | Steps / hour | Steps / 48 h | Cell updates / member | Brief value |
|---|---|---|---|---|---|---|
| S | 1 km | 120 × 120 | 25 | 1,200 | \(1.728 \times 10^7\) | \(1.7 \times 10^7\) |
| M | 250 m | 480 × 480 | 109 | 5,232 | \(1.205 \times 10^9\) | \(1.2 \times 10^9\) |
| L | 100 m | 1,200 × 1,200 | 320 | 15,360 | \(2.212 \times 10^{10}\) | \(2.2 \times 10^{10}\) |
| XL | 50 m | 2,400 × 2,400 | 800 | 38,400 | \(2.212 \times 10^{11}\) | \(2.2 \times 10^{11}\) |

Halving \(\Delta x\) from 100 m to 50 m multiplies cell count by 4 and step count by 2.5, so work grows by about 10, matching the brief.

## Memory model

One haloed double field uses \((n_x+2)(n_y+2) \times 8\) bytes.

| Tier | One interior field (brief) | Serial working set, order of magnitude |
|---|---|---|
| S | 0.1 MB | a few MB: two concentration buffers, sources, mask, population |
| M | 1.8 MB | tens of MB, plus 48 hourly crop-emission fields if all kept in RAM |
| L | 11.5 MB | hundreds of MB if hourly sources stay resident |
| XL | 46 MB | about 1 GB or more with two buffers and hourly sources |

The stencil is memory-heavy: each cell reads five concentration values and one source value, then writes one result. Arithmetic intensity is low, so later platforms are expected to be limited by memory bandwidth more than by peak FLOP rate. That is a prediction, not a measured roofline.

## Serial computation and communication model

Serial SmogCast has no message passing. The cost of one member is approximately

\[
T \approx T_{\text{load}} + N_{\text{steps}} \cdot T_{\text{stencil}} + 48 \cdot T_{\text{reduce}} + T_{\text{write}}.
\]

\(T_{\text{stencil}}\) grows with \(n_x n_y\). \(T_{\text{reduce}}\) also grows with the grid, but it runs only 48 times, while the stencil runs thousands of times. For tiers M and above, the stencil should dominate. Load and write matter more on tier S.

Ensemble members are independent. For \(E\) members, compute and reduce scale about linearly with \(E\). Load can be shared.

## Serial fraction and Amdahl bound

Let \(f\) be the fraction of serial runtime that cannot be parallelized. A simple Phase 1 model is

\[
f \approx \frac{T_{\text{load}} + T_{\text{write}} + T_{\text{step barrier overhead}}}{T_{\text{total}}}.
\]

Inside the stencil, almost all cell updates are independent after double buffering. The remaining serial constraints are:

- the loop over time steps
- the hourly reduction join
- input and output

Amdahl's bound for \(p\) workers is

\[
S(p) \le \frac{1}{f + (1-f)/p}.
\]

Until \(f\) is measured, the useful prediction is qualitative:

- If the stencil is 95% of runtime, 8 threads have an ideal ceiling near \(6.0\times\), not \(8\times\).
- If I/O is a large share, as may happen on tier S, speedup will be much smaller.

These ceilings must be recomputed from measured \(T_{\text{load}}\), \(T_{\text{compute}}\), \(T_{\text{reduce}}\) and \(T_{\text{write}}\) before Phase 2 claims a speedup.

## Predicted behaviour by platform

These are falsifiable hypotheses for later phases.

| Platform | Prediction | What would falsify it |
|---|---|---|
| OpenMP, tier S | Small or no speedup; overhead may dominate | Clear speedup with high efficiency on S |
| OpenMP, tier M | Speedup grows with threads, then flattens from memory bandwidth | Perfect linear scaling to 16 threads |
| MPI, ensemble mapping | Near-linear speedup while members \(\ge\) ranks and each member fits in memory | Large communication time during the 48-hour loop |
| MPI, domain decomposition | Halo exchange every step becomes visible, especially on fine grids | Halo time negligible compared with stencil time |
| CUDA | Kernel time helps only if fields stay on the device | End-to-end time dominated by per-step transfers |

## What is not reported here

No serial forecast timing table is included in this file. Phase 1 characterization still needs measured load/compute/reduce/write times on tiers S and M. Those numbers must come from an actual run of `smogcast --mode serial`. They are omitted rather than estimated.
