# A1.2 Dependency analysis and decomposition design

## Computational pattern

Each time step updates every interior cell from its four neighbours (5-point stencil) plus first-order upwind advection:

\[
C_{i,j}^{n+1}
=
C_{i,j}^{n}
+
\Delta t
\left[
\frac{K}{\Delta x^{2}}
(C_{i+1,j}+C_{i-1,j}+C_{i,j+1}+C_{i,j-1}-4C_{i,j})
-
A_{i,j}
-
\lambda C_{i,j}
+
S_{i,j}
\right]
\]

The next field depends on the completed previous field. Hours also depend on hourly wind and the time-varying crop-burning source.

## Dependence analysis

### Why double buffering is required

Inside one time step, cell \((i,j)\) needs the **old** values of its neighbours. If the program writes \(C_{i,j}^{n+1}\) into the same array while later cells still need \(C_{i,j}^{n}\), those later cells read a mixture of old and new values. That is an unsafe in-place stencil and is marked unsatisfactory in the rubric.

SmogCast therefore keeps two arrays:

- `current` holds \(C^{n}\) and is read-only during the step
- `next` receives \(C^{n+1}\)
- after the step the two arrays are swapped

With that rule, every interior cell update in a step is independent of every other cell update in the same step.

### What is still serial

- Time steps themselves are sequential: step \(n+1\) cannot start until step \(n\) is complete.
- Hourly reductions wait until the  hour's last step is finished.
- Ensemble members are independent of each other, but member statistics later combine.

### Halo width

The stencil and first-order upwind scheme look only at the four orthogonal neighbours. Halo width is therefore **1**. MPI later needs a one-cell halo exchange on each subdomain edge, including corner values if a rank needs diagonal-free but still needs the edge neighbour that itself used a corner of the neighbour rank... For a 5-point stencil, corners of the local block do **not** need diagonal halo cells. Corners of the **halo** still matter in the sense that the north neighbour of an east-edge cell is an edge halo cell, not a diagonal ghost. A standard 1-cell edge halo is sufficient.

### Shared and local data

| Data | Serial | Intended OpenMP | Intended MPI | Intended CUDA |
|---|---|---|---|---|
| Concentration fields | one process owns both buffers | shared arrays, threads own rows | each rank owns a subdomain plus halo | device arrays |
| Emissions, mask, population | read-only after load | shared read-only | distributed or broadcast | device, read-only |
| Winds | read-only | shared | broadcast or local copy | host or device scalar per hour |
| Hourly reductions | one process | shared accumulators with care | local reduce then Allreduce | block/device reduce |

## Foster's four steps

### 1. Partitioning

Two candidate partitions:

1. **Grid partition.** Split the \(n_x \times n_y\) cells. This is the natural stencil partition.
2. **Ensemble partition.** Give each worker one or more independent members.

Phase 1 serial code partitions nothing; it is the reference.

### 2. Communication

- Grid partition, OpenMP: no message passing; threads share memory. Synchronization is a barrier after each stencil step and after reductions.
- Grid partition, MPI: each step exchanges a 1-cell halo. Each hour, district sums/maxima need a reduction across ranks.
- Ensemble partition, MPI or OpenMP: almost no communication during the 48-hour integration. A final gather collects member outputs.
- CUDA: after each kernel, the next step depends on the updated device field. Hourly reductions copy or reduce on device. Host-device transfer of the full field every step would be a design error.

### 3. Agglomeration

- OpenMP: agglomerate cells into rows (`#pragma omp parallel for` over `i`). Row work is large enough on tiers M and above.
- MPI domain decomposition: agglomerate into blocks or slabs so each rank has enough interior cells compared with its halo surface.
- Ensemble: one member is already a large task (tier M: \(1.2 \times 10^9\) cell updates).

### 4. Mapping

- OpenMP: map rows to threads; keep the two fields in shared memory.
- MPI: map one subdomain to one rank, or map one member to one rank.
- CUDA: map a 2D thread block onto a tile of cells; keep fields on the device for all 48 hours.

## One strategy per platform (Phase 1 hypothesis)

These are reasoned designs. MPI and CUDA have not been implemented yet; Phase 2 may record a justified change.

| Platform | Chosen strategy | Why |
|---|---|---|
| Serial | Double-buffered stencil, serial reductions | Correctness baseline |
| OpenMP | Row-parallel stencil; careful array reductions for district stats | Matches the brief's expected Phase 2 OpenMP pattern; low communication |
| MPI | **Ensemble distribution first**, domain decomposition as the alternative for a single expensive member | Members are independent; avoids halo exchange during the time loop |
| CUDA | 2D stencil kernel, fields resident on device, block reductions each hour | Avoids per-step PCIe traffic |

## Rejected alternatives

1. **In-place stencil.** Rejected because it is incorrect.
2. **OpenMP parallelization over time steps.** Rejected because step \(n+1\) depends on step \(n\).
3. **MPI domain decomposition as the first MPI design.** Not rejected forever, but rejected as the first mapping while 16 independent members exist. Halo exchange every step adds communication that ensemble mapping does not need. Domain decomposition becomes attractive when one member no longer fits comfortably in memory or when member count is smaller than the process count.
4. **CUDA with a host round-trip every step.** Rejected because transfer time would dominate the stencil.
5. **A nested city-core grid in Phase 1.** Rejected for now because the brief's baseline tiers are uniform grids; nesting remains an open client question.

## Synchronization summary

Independent: cell updates inside one step; ensemble members.

Requires synchronization: end of each stencil step; hourly reductions; MPI halo exchange; CUDA kernel completion before the next step.

Main workload: repeated stencil updates. Hourly reductions are cheaper but must stay correct because they produce the advisory numbers.
