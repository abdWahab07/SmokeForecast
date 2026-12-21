#pragma once

// Shared constants and small helper types for SmogCast.
// Model numbers that come from the CCP brief are marked "brief".
// Numbers that the brief left open are marked "assumption".

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

enum class Tier { S, M, L, XL };

struct GridSpec {
    Tier tier = Tier::S;
    const char* name = "S";
    int nx = 120;          // interior cells in x (west -> east)
    int ny = 120;          // interior cells in y (south -> north)
    double dx_m = 1000.0;  // cell size in metres
    int steps_per_hour = 0;
    int steps_48h = 0;
    double dt_s = 0.0;     // seconds per stencil step
};

// Brief: K = 50 m^2/s, |u| and |v| limited to 3 m/s.
constexpr double K_DIFF_M2_S = 50.0;
constexpr double WIND_ABS_MAX_M_S = 3.0;
constexpr double STABILITY_FACTOR = 0.9;

// Assumption: the brief names decay lambda but does not give a number.
// 1.0e-5 1/s is a slow removal rate (e-folding time of about 28 hours).
constexpr double LAMBDA_PER_S = 1.0e-5;

constexpr int FORECAST_HOURS = 48;
constexpr int N_DISTRICTS = 9;
constexpr double THRESHOLD_MODERATE = 150.0;  // brief example, ug/m^3
constexpr double THRESHOLD_HIGH = 250.0;      // brief example, ug/m^3
constexpr int TOP_HOTSPOTS = 20;

// Stand-in eastern inflow concentration used when wind blows from the east.
// Assumption: the instructor generator will replace this value.
constexpr double EAST_INFLOW_UG_M3 = 180.0;

inline GridSpec make_grid_spec(Tier tier) {
    GridSpec g;
    g.tier = tier;
    switch (tier) {
        case Tier::S:
            g.name = "S";
            g.nx = 120;
            g.ny = 120;
            g.dx_m = 1000.0;
            break;
        case Tier::M:
            g.name = "M";
            g.nx = 480;
            g.ny = 480;
            g.dx_m = 250.0;
            break;
        case Tier::L:
            g.name = "L";
            g.nx = 1200;
            g.ny = 1200;
            g.dx_m = 100.0;
            break;
        case Tier::XL:
            g.name = "XL";
            g.nx = 2400;
            g.ny = 2400;
            g.dx_m = 50.0;
            break;
    }

    // Use the brief's wind bound so the step counts match the published table.
    const double adv = (WIND_ABS_MAX_M_S + WIND_ABS_MAX_M_S) / g.dx_m;
    const double diff = (4.0 * K_DIFF_M2_S) / (g.dx_m * g.dx_m);
    const double dt_max = STABILITY_FACTOR / (adv + diff);

    // Choose the smallest integer step count that keeps dt <= dt_max
    // and still fills each hour exactly.
    g.steps_per_hour = static_cast<int>(std::ceil(3600.0 / dt_max - 1e-12));
    if (g.steps_per_hour < 1) {
        g.steps_per_hour = 1;
    }
    g.dt_s = 3600.0 / static_cast<double>(g.steps_per_hour);
    g.steps_48h = g.steps_per_hour * FORECAST_HOURS;
    return g;
}

inline Tier parse_tier(const std::string& text) {
    if (text == "S" || text == "s") return Tier::S;
    if (text == "M" || text == "m") return Tier::M;
    if (text == "L" || text == "l") return Tier::L;
    if (text == "XL" || text == "xl") return Tier::XL;
    throw std::runtime_error("Unknown tier '" + text + "'. Use S, M, L or XL.");
}

// Haloed layout: index 0 and nx+1 / ny+1 are ghost cells.
inline int field_stride(int nx) { return nx + 2; }
inline int field_size(int nx, int ny) { return (nx + 2) * (ny + 2); }
inline int idx(int i, int j, int nx) { return i * field_stride(nx) + j; }
