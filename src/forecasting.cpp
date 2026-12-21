#include "forecasting.hpp"
#include "timer.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

ForecastResult run_serial_forecast(const ScenarioData& data, int member_limit) {
    ForecastResult result;
    const int members = std::min(member_limit, data.n_members);
    if (members < 1) {
        throw std::runtime_error("member_limit must be at least 1");
    }

    const int nx = data.grid.nx;
    const int ny = data.grid.ny;
    const int n = field_size(nx, ny);
    const double dx = data.grid.dx_m;
    const double dt = data.grid.dt_s;

    result.members.resize(static_cast<size_t>(members));

    WallTimer compute_timer;
    compute_timer.start();

    for (int m = 0; m < members; ++m) {
        std::vector<double> current = data.concentration0;
        std::vector<double> next = data.concentration0;
        std::vector<double> source(static_cast<size_t>(n), 0.0);

        MemberResult& member_out = result.members[static_cast<size_t>(m)];
        member_out.member = m;
        member_out.hours.resize(FORECAST_HOURS);

        for (int hour = 0; hour < FORECAST_HOURS; ++hour) {
            const WindSample wind = data.winds[m][hour];

            for (int k = 0; k < n; ++k) {
                source[static_cast<size_t>(k)] =
                    data.emission_traffic[static_cast<size_t>(k)] +
                    data.emission_industry[static_cast<size_t>(k)] +
                    data.emission_crop_by_hour[hour][static_cast<size_t>(k)];
            }

            for (int step = 0; step < data.grid.steps_per_hour; ++step) {
                apply_boundary_conditions(current.data(), nx, ny, wind.u,
                                          EAST_INFLOW_UG_M3);
                serial_stencil_step(current.data(), next.data(), source.data(),
                                    nx, ny, dx, dt, wind.u, wind.v);
                current.swap(next);
            }

            apply_boundary_conditions(current.data(), nx, ny, wind.u,
                                      EAST_INFLOW_UG_M3);

            WallTimer reduce_timer;
            reduce_timer.start();
            const FieldReduction red =
                reduce_field(current.data(), data.population.data(),
                             data.district.data(), nx, ny);
            result.reduce_seconds += reduce_timer.stop_seconds();

            HourlyOutput& hout = member_out.hours[static_cast<size_t>(hour)];
            hout.hour = hour + 1;
            for (int d = 0; d < N_DISTRICTS; ++d) {
                hout.districts[d] = red.districts[d];
            }
            hout.population_weighted_exposure = red.population_weighted_exposure;
            hout.cells_above_150 = red.cells_above_150;
            hout.cells_above_250 = red.cells_above_250;
            hout.hotspots = red.hotspots;
        }

        member_out.final_field = current;
    }

    result.compute_seconds = compute_timer.stop_seconds() - result.reduce_seconds;
    return result;
}

void write_forecast_csv(const ForecastResult& result,
                        const ScenarioData& data,
                        const std::string& out_dir) {
    fs::create_directories(out_dir);

    {
        std::ofstream meta(out_dir + "/run_meta.txt");
        meta << "label=" << data.data_label << "\n";
        meta << "tier=" << data.grid.name << "\n";
        meta << "nx=" << data.grid.nx << "\n";
        meta << "ny=" << data.grid.ny << "\n";
        meta << "dx_m=" << data.grid.dx_m << "\n";
        meta << "dt_s=" << data.grid.dt_s << "\n";
        meta << "steps_per_hour=" << data.grid.steps_per_hour << "\n";
        meta << "steps_48h=" << data.grid.steps_48h << "\n";
        meta << "members=" << result.members.size() << "\n";
        meta << "lambda_per_s=" << LAMBDA_PER_S << "\n";
        meta << "K_m2_s=" << K_DIFF_M2_S << "\n";
    }

    std::ofstream dist(out_dir + "/district_hourly.csv");
    dist << "member,hour,district,mean_ug_m3,max_ug_m3,cell_count\n";

    std::ofstream expo(out_dir + "/exposure_hourly.csv");
    expo << "member,hour,population_weighted_exposure,cells_above_150,cells_above_250\n";

    std::ofstream hot(out_dir + "/hotspots_hourly.csv");
    hot << "member,hour,rank,i,j,pm25_ug_m3\n";

    for (const auto& member : result.members) {
        for (const auto& hour : member.hours) {
            for (int d = 0; d < N_DISTRICTS; ++d) {
                dist << member.member << "," << hour.hour << "," << d << ","
                     << hour.districts[d].mean << "," << hour.districts[d].max
                     << "," << hour.districts[d].cell_count << "\n";
            }
            expo << member.member << "," << hour.hour << ","
                 << hour.population_weighted_exposure << ","
                 << hour.cells_above_150 << "," << hour.cells_above_250 << "\n";
            for (int r = 0; r < static_cast<int>(hour.hotspots.size()); ++r) {
                const auto& h = hour.hotspots[static_cast<size_t>(r)];
                hot << member.member << "," << hour.hour << "," << (r + 1) << ","
                    << h.i << "," << h.j << "," << h.value << "\n";
            }
        }
    }
}
