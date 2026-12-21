#include "common.hpp"
#include "data_loader.hpp"
#include "forecasting.hpp"
#include "timer.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

struct Options {
    std::string mode = "serial";
    std::string tier = "S";
    std::string data_dir;
    std::string out_dir = "results/csv";
    int members = 1;
    int repetitions = 1;
};

void print_usage() {
    std::cout
        << "SmogCast serial baseline\n"
        << "  smogcast --tier S|M --data <dir> --out <dir> --members N --reps N\n";
}

Options parse_args(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto need = [&](const char* name) -> std::string {
            if (i + 1 >= argc) {
                throw std::runtime_error(std::string("Missing value for ") + name);
            }
            return argv[++i];
        };
        if (arg == "--mode") opt.mode = need("--mode");
        else if (arg == "--tier") opt.tier = need("--tier");
        else if (arg == "--data") opt.data_dir = need("--data");
        else if (arg == "--out") opt.out_dir = need("--out");
        else if (arg == "--members") opt.members = std::stoi(need("--members"));
        else if (arg == "--reps") opt.repetitions = std::stoi(need("--reps"));
        else if (arg == "--help") {
            print_usage();
            std::exit(0);
        } else {
            throw std::runtime_error("Unknown argument: " + arg);
        }
    }
    if (opt.data_dir.empty()) {
        opt.data_dir = std::string("data/standin/") + opt.tier;
    }
    return opt;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options opt = parse_args(argc, argv);
        if (opt.mode != "serial") {
            throw std::runtime_error(
                "Phase 1 supports --mode serial only. OpenMP/MPI/CUDA come later.");
        }
        if (opt.members < 1 || opt.repetitions < 1) {
            throw std::runtime_error("--members and --reps must be >= 1");
        }

        const Tier tier = parse_tier(opt.tier);
        const GridSpec spec = make_grid_spec(tier);
        std::cout << "Tier " << spec.name << "  grid " << spec.nx << "x" << spec.ny
                  << "  dx=" << spec.dx_m << " m  steps/hour=" << spec.steps_per_hour
                  << "  dt=" << spec.dt_s << " s  steps/48h=" << spec.steps_48h
                  << "\n";

        WallTimer load_timer;
        load_timer.start();
        const ScenarioData data = load_scenario(opt.data_dir, tier);
        const double load_s = load_timer.stop_seconds();
        std::cout << "Loaded dataset: " << data.data_label << "\n";
        std::cout << "Members available: " << data.n_members << "\n";

        std::filesystem::create_directories("results/timings");
        std::ofstream timing("results/timings/serial_" + opt.tier + ".csv");
        timing << "rep,tier,members,load_s,compute_s,reduce_s,write_s,total_s\n";

        ForecastResult last;
        double best_total = 1e300;
        for (int rep = 1; rep <= opt.repetitions; ++rep) {
            ForecastResult result = run_serial_forecast(data, opt.members);
            result.load_seconds = load_s;

            WallTimer write_timer;
            write_timer.start();
            write_forecast_csv(result, data, opt.out_dir);
            result.write_seconds = write_timer.stop_seconds();

            const double total = result.load_seconds + result.compute_seconds +
                                 result.reduce_seconds + result.write_seconds;
            timing << rep << "," << spec.name << "," << opt.members << ","
                   << result.load_seconds << "," << result.compute_seconds << ","
                   << result.reduce_seconds << "," << result.write_seconds << ","
                   << total << "\n";

            std::cout << "rep " << rep << "  load=" << result.load_seconds
                      << "s  compute=" << result.compute_seconds
                      << "s  reduce=" << result.reduce_seconds
                      << "s  write=" << result.write_seconds
                      << "s  total=" << total << "s\n";

            if (total < best_total) best_total = total;
            last = std::move(result);
        }

        std::cout << "Best (minimum) total time: " << best_total << " s\n";
        std::cout << "Wrote CSV output to " << opt.out_dir << "\n";
        if (!last.members.empty() && !last.members[0].hours.empty()) {
            const auto& h = last.members[0].hours.back();
            std::cout << "Member 0 hour 48 exposure: "
                      << h.population_weighted_exposure << " ug/m^3\n";
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
