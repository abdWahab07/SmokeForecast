#include "common.hpp"
#include "forecasting.hpp"
#include "reductions.hpp"

#include <cmath>
#include <iostream>
#include <vector>

namespace {

int g_fails = 0;

void expect_near(const char* name, double got, double want, double tol) {
    if (std::abs(got - want) > tol) {
        std::cerr << "FAIL " << name << " got=" << got << " want=" << want << "\n";
        ++g_fails;
    } else {
        std::cout << "PASS " << name << "\n";
    }
}

void expect_true(const char* name, bool cond) {
    if (!cond) {
        std::cerr << "FAIL " << name << "\n";
        ++g_fails;
    } else {
        std::cout << "PASS " << name << "\n";
    }
}

std::vector<double> make_field(int nx, int ny, double value) {
    return std::vector<double>(static_cast<size_t>(field_size(nx, ny)), value);
}

}  // namespace

int main() {
    const GridSpec s = make_grid_spec(Tier::S);
    expect_true("tier S steps/hour is 25", s.steps_per_hour == 25);
    expect_true("tier S steps/48h is 1200", s.steps_48h == 1200);

    const GridSpec m = make_grid_spec(Tier::M);
    expect_true("tier M steps/hour is 109", m.steps_per_hour == 109);
    expect_true("tier M steps/48h is 5232", m.steps_48h == 5232);

    // Uniform field with no wind and no source must stay uniform:
    // diffusion of a constant is zero, decay is the only change if lambda > 0.
    {
        const int nx = 8, ny = 8;
        auto C = make_field(nx, ny, 10.0);
        auto Cnew = make_field(nx, ny, 0.0);
        auto source = make_field(nx, ny, 0.0);
        apply_boundary_conditions(C.data(), nx, ny, 0.0, EAST_INFLOW_UG_M3);
        serial_stencil_step(C.data(), Cnew.data(), source.data(), nx, ny,
                            1000.0, 10.0, 0.0, 0.0);
        const double expected = 10.0 + 10.0 * (-LAMBDA_PER_S) * 10.0;
        expect_near("uniform decay", Cnew[idx(4, 4, nx)], expected, 1e-12);
        expect_near("uniform neighbour", Cnew[idx(4, 5, nx)], expected, 1e-12);
    }

    // A single hot cell must diffuse into its four neighbours.
    {
        const int nx = 8, ny = 8;
        auto C = make_field(nx, ny, 0.0);
        auto Cnew = make_field(nx, ny, 0.0);
        auto source = make_field(nx, ny, 0.0);
        C[idx(4, 4, nx)] = 100.0;
        apply_boundary_conditions(C.data(), nx, ny, 0.0, EAST_INFLOW_UG_M3);
        serial_stencil_step(C.data(), Cnew.data(), source.data(), nx, ny,
                            1000.0, 1.0, 0.0, 0.0);
        expect_true("hot cell loses mass to diffusion and decay",
                    Cnew[idx(4, 4, nx)] < 100.0);
        expect_true("east neighbour receives diffusion",
                    Cnew[idx(4, 5, nx)] > 0.0);
        expect_true("west neighbour receives diffusion",
                    Cnew[idx(4, 3, nx)] > 0.0);
    }

    // Upwind: with u > 0 a jump should move concentration eastward.
    {
        const int nx = 8, ny = 8;
        auto C = make_field(nx, ny, 0.0);
        auto Cnew = make_field(nx, ny, 0.0);
        auto source = make_field(nx, ny, 0.0);
        for (int i = 1; i <= ny; ++i) {
            for (int j = 1; j <= 4; ++j) C[idx(i, j, nx)] = 50.0;
        }
        apply_boundary_conditions(C.data(), nx, ny, 1.0, EAST_INFLOW_UG_M3);
        serial_stencil_step(C.data(), Cnew.data(), source.data(), nx, ny,
                            1000.0, 10.0, 1.0, 0.0);
        expect_true("east of the front gains concentration when u>0",
                    Cnew[idx(4, 5, nx)] > 0.0);
    }

    // Double buffering: C must be unchanged after a step.
    {
        const int nx = 6, ny = 6;
        auto C = make_field(nx, ny, 7.0);
        auto Cnew = make_field(nx, ny, 0.0);
        auto source = make_field(nx, ny, 1.0);
        const auto before = C;
        serial_stencil_step(C.data(), Cnew.data(), source.data(), nx, ny,
                            1000.0, 5.0, 0.5, -0.5);
        expect_true("input field is not overwritten", C == before);
    }

    // Reduction sanity on a tiny field.
    {
        const int nx = 3, ny = 3;
        auto C = make_field(nx, ny, 0.0);
        auto pop = make_field(nx, ny, 1.0);
        std::vector<int> dist(static_cast<size_t>(field_size(nx, ny)), 0);
        C[idx(1, 1, nx)] = 10.0;
        C[idx(1, 2, nx)] = 20.0;
        C[idx(1, 3, nx)] = 30.0;
        C[idx(2, 1, nx)] = 40.0;
        C[idx(2, 2, nx)] = 50.0;
        C[idx(2, 3, nx)] = 60.0;
        C[idx(3, 1, nx)] = 70.0;
        C[idx(3, 2, nx)] = 80.0;
        C[idx(3, 3, nx)] = 90.0;
        const auto red = reduce_field(C.data(), pop.data(), dist.data(), nx, ny);
        expect_near("district mean", red.districts[0].mean, 50.0, 1e-12);
        expect_near("district max", red.districts[0].max, 90.0, 1e-12);
        expect_true("top hotspot is 90", red.hotspots.front().value == 90.0);
    }

    if (g_fails) {
        std::cerr << g_fails << " test(s) failed\n";
        return 1;
    }
    std::cout << "All serial tests passed\n";
    return 0;
}
