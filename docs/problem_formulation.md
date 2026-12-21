# A1.1 Problem formulation — SmogCast

## Problem statement

SmogCast produces a 48-hour PM2.5 forecast for a 120 km × 120 km region around Lahore. Wind forecasts arrive at 6:00 pm. The fictional city air-quality cell must issue a public advisory by 8:00 pm, including a yes/no school-closure recommendation for each of 9 districts. The forecast run, post-processing and output must finish inside a 60-minute window so that one hour remains for human review.

The computational core is a 2D advection–diffusion model with decay and emissions. The decision the team must later defend is which grid resolution, ensemble size and computing platform meet that deadline.

## Stakeholders and conflicts

| Stakeholder | Need | Conflicts with |
|---|---|---|
| Air-quality cell (client) | Timely, defensible advisory with stated uncertainty | Budget limits on ensemble size and resolution |
| School Education Department | A yes/no per district by 8 pm; false alarms waste school days | Health authorities' preference for caution |
| Hospitals and health department | Early warning and hotspot locations near clinics and schools | Coarse grids that blur hotspots |
| Citizens | Simple, honest maps; no false all-clear | Officials' wish for a single number |
| Industry, brick kilns, traffic police | Emission curbs only when evidence justifies them | Precautionary closures |
| University computing center | Node-hours within a fair-share cap; GPU only for 30 minutes of the window | Every request for more resolution or members |

## Conflicting requirements

The brief states these requirements on purpose:

- **R1 Timeliness.** Full 48-hour product within 60 minutes wall-clock, including input and output.
- **R2 Resolution.** Client asks for 100 m or finer near schools; 250 m is acceptable for district statistics.
- **R3 Uncertainty.** At least 16 ensemble members, reporting probability of exceeding 150 and 250 µg/m³.
- **R4 Correctness.** Every parallel version matches the serial baseline within a stated tolerance.
- **R5 Outputs.** Hourly district statistics, population-weighted exposure, top-20 hotspots, and a 1 km exceedance-probability map.
- **R6 Resources.** Stay within the node-hour cap; GPU available for only 30 minutes.
- **R7 Communication.** A two-page advisory brief with honest uncertainty.

R1, R2, R3 and R6 cannot all be met at the XL tier with 32 members. Phase 3 must quantify that trade-off. Phase 1 only has to make the conflict measurable.

## Measurable acceptance criteria for Phase 1

1. The serial program loads a labeled dataset, rejects invalid winds, missing files and non-finite values, and writes hourly CSV products.
2. The time-step rule reproduces the brief's published step counts: S = 1,200 and M = 5,232 steps for 48 hours.
3. Unit tests confirm double buffering, diffusion of a hot cell, upwind transport, and district reduction.
4. Serial runs on tiers S and M complete and produce timings. No timing is invented.
5. When the instructor generator and reference output become available, the serial baseline must match that reference. Until then, the stand-in dataset is labeled and cannot be used to claim the official A1.3 gate.

## Assumptions stated for this submission

These items were not specified numerically in the brief document available to the team:

1. **Decay rate.** \(\lambda = 1.0 \times 10^{-5}\,\mathrm{s}^{-1}\). This is a modeling assumption, not a measured Lahore value.
2. **Upwind formula.** First-order upwind:
   - if \(u \ge 0\), \(\partial C/\partial x \approx (C_{i,j}-C_{i,j-1})/\Delta x\), else \((C_{i,j+1}-C_{i,j})/\Delta x\)
   - if \(v \ge 0\), \(\partial C/\partial y \approx (C_{i,j}-C_{i-1,j})/\Delta x\), else \((C_{i+1,j}-C_{i,j})/\Delta x\)
3. **Boundaries.** West, south and north use zero-gradient ghosts. The east ghost equals `EAST_INFLOW_UG_M3 = 180` when \(u < 0\) (inflow from the east) and otherwise copies the nearest interior cell.
4. **Time step.** The brief's wind bound \(|u|,|v| \le 3\) m/s is used for stability, so step counts match the published table even if a particular wind hour is calmer.
5. **Dataset.** The instructor generator was not in the repository. `data/standin` is a clearly labeled synthetic stand-in used for development and timing only.
6. **Accuracy target and 16 vs 32 members.** Left open by the client. Phase 1 runs 1 member for baseline timing and keeps 16 members in the generated wind file for later ensemble work.
7. **Nested fine grid over the city core.** Not used in Phase 1. The serial baseline uses one uniform grid per tier.

## Trade-off space

Work grows faster than cell count because \(\Delta t\) shrinks with \(\Delta x\). Halving spacing from 100 m to 50 m multiplies work by about 10, not 4. Finer grids help hotspot detection (hospitals) and hurt the 60-minute deadline (client and computing center). More ensemble members improve the exceedance probability (client, schools, citizens) and increase runtime almost linearly if members are independent.

## What Phase 1 does not claim

This submission does not claim that the stand-in fields are official, that school-closure thresholds are scientifically calibrated for Lahore, or that any parallel speedup has already been measured.
