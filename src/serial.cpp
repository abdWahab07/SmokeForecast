#include "forecasting.hpp"

#include <algorithm>
#include <cmath>

void apply_boundary_conditions(double* C,
                               int nx,
                               int ny,
                               double u,
                               double east_inflow) {
    // Halo width is 1 because the stencil only needs the four nearest neighbours.
    // West, south and north use a zero-gradient copy of the nearest interior cell.
    // The east edge is special: crop-burning smoke enters from the east.
    for (int i = 1; i <= ny; ++i) {
        C[idx(i, 0, nx)] = C[idx(i, 1, nx)];
        if (u < 0.0) {
            // Wind toward the west: polluted air flows in across the eastern boundary.
            C[idx(i, nx + 1, nx)] = east_inflow;
        } else {
            C[idx(i, nx + 1, nx)] = C[idx(i, nx, nx)];
        }
    }
    for (int j = 0; j <= nx + 1; ++j) {
        C[idx(0, j, nx)] = C[idx(1, j, nx)];
        C[idx(ny + 1, j, nx)] = C[idx(ny, j, nx)];
    }
}

void serial_stencil_step(const double* C,
                         double* Cnew,
                         const double* source,
                         int nx,
                         int ny,
                         double dx,
                         double dt,
                         double u,
                         double v) {
    const double inv_dx = 1.0 / dx;
    const double inv_dx2 = inv_dx * inv_dx;
    const double k_over_dx2 = K_DIFF_M2_S * inv_dx2;

    // Double buffering: every write goes to Cnew, every read comes from C.
    // An in-place update would mix old and new values and is not a correct stencil.
    for (int i = 1; i <= ny; ++i) {
        for (int j = 1; j <= nx; ++j) {
            const double c = C[idx(i, j, nx)];
            const double c_w = C[idx(i, j - 1, nx)];
            const double c_e = C[idx(i, j + 1, nx)];
            const double c_s = C[idx(i - 1, j, nx)];
            const double c_n = C[idx(i + 1, j, nx)];

            const double diffusion =
                k_over_dx2 * (c_e + c_w + c_n + c_s - 4.0 * c);

            // First-order upwind advection A = u dC/dx + v dC/dy.
            // The upwind neighbour is chosen from the wind direction so the
            // scheme stays stable for this explicit update.
            double dcdx = 0.0;
            if (u >= 0.0) {
                dcdx = (c - c_w) * inv_dx;  // wind from the west
            } else {
                dcdx = (c_e - c) * inv_dx;  // wind from the east
            }
            double dcdy = 0.0;
            if (v >= 0.0) {
                dcdy = (c - c_s) * inv_dx;
            } else {
                dcdy = (c_n - c) * inv_dx;
            }
            const double advection = u * dcdx + v * dcdy;

            const double next =
                c + dt * (diffusion - advection - LAMBDA_PER_S * c + source[idx(i, j, nx)]);
            Cnew[idx(i, j, nx)] = next;
        }
    }
}
