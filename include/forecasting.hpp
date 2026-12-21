#pragma once

#include "common.hpp"
#include "data_loader.hpp"
#include "reductions.hpp"

#include <string>
#include <vector>

struct HourlyOutput {
    int hour = 0;
    DistrictStats districts[N_DISTRICTS];
    double population_weighted_exposure = 0.0;
    int cells_above_150 = 0;
    int cells_above_250 = 0;
    std::vector<Hotspot> hotspots;
};

struct MemberResult {
    int member = 0;
    std::vector<HourlyOutput> hours;
    std::vector<double> final_field;  // haloed copy of C at hour 48
};

struct ForecastResult {
    std::vector<MemberResult> members;
    double load_seconds = 0.0;
    double compute_seconds = 0.0;
    double reduce_seconds = 0.0;
    double write_seconds = 0.0;
};

// One explicit Euler stencil step. Reads C and writes Cnew (double buffering).
void serial_stencil_step(const double* C,
                         double* Cnew,
                         const double* source,
                         int nx,
                         int ny,
                         double dx,
                         double dt,
                         double u,
                         double v);

void apply_boundary_conditions(double* C,
                               int nx,
                               int ny,
                               double u,
                               double east_inflow);

ForecastResult run_serial_forecast(const ScenarioData& data, int member_limit);

void write_forecast_csv(const ForecastResult& result,
                        const ScenarioData& data,
                        const std::string& out_dir);
