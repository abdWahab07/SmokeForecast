#include "data_loader.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string join_path(const std::string& dir, const std::string& name) {
    if (dir.empty()) return name;
    const char last = dir.back();
    if (last == '/' || last == '\\') return dir + name;
    return dir + "/" + name;
}

std::vector<double> read_doubles(const std::string& path, int expected) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Cannot open " + path);
    }
    std::vector<double> values(static_cast<size_t>(expected));
    in.read(reinterpret_cast<char*>(values.data()),
            static_cast<std::streamsize>(expected * sizeof(double)));
    if (!in) {
        throw std::runtime_error("Short or unreadable binary file: " + path);
    }
    return values;
}

std::vector<int> read_ints(const std::string& path, int expected) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Cannot open " + path);
    }
    std::vector<int> values(static_cast<size_t>(expected));
    in.read(reinterpret_cast<char*>(values.data()),
            static_cast<std::streamsize>(expected * sizeof(int)));
    if (!in) {
        throw std::runtime_error("Short or unreadable binary file: " + path);
    }
    return values;
}

std::string read_text_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open " + path);
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string meta_value(const std::string& meta, const std::string& key) {
    std::istringstream in(meta);
    std::string line;
    const std::string prefix = key + "=";
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind(prefix, 0) == 0) {
            return line.substr(prefix.size());
        }
    }
    throw std::runtime_error("Missing metadata key: " + key);
}

}  // namespace

ScenarioData load_scenario(const std::string& data_dir, Tier expected_tier) {
    const std::string meta = read_text_file(join_path(data_dir, "meta.txt"));
    ScenarioData data;
    data.grid = make_grid_spec(parse_tier(meta_value(meta, "tier")));
    if (data.grid.tier != expected_tier) {
        throw std::runtime_error("Dataset tier does not match --tier");
    }
    data.n_members = std::stoi(meta_value(meta, "n_members"));
    data.data_label = meta_value(meta, "label");

    const int n = field_size(data.grid.nx, data.grid.ny);
    data.concentration0 = read_doubles(join_path(data_dir, "C0.bin"), n);
    data.population = read_doubles(join_path(data_dir, "population.bin"), n);
    data.district = read_ints(join_path(data_dir, "district.bin"), n);
    data.emission_traffic = read_doubles(join_path(data_dir, "S_traffic.bin"), n);
    data.emission_industry = read_doubles(join_path(data_dir, "S_industry.bin"), n);

    data.emission_crop_by_hour.resize(FORECAST_HOURS);
    for (int h = 0; h < FORECAST_HOURS; ++h) {
        const std::string name = "S_crop_" + std::to_string(h) + ".bin";
        data.emission_crop_by_hour[h] = read_doubles(join_path(data_dir, name), n);
    }

    data.winds.assign(static_cast<size_t>(data.n_members),
                      std::vector<WindSample>(FORECAST_HOURS));
    std::ifstream win(join_path(data_dir, "winds.csv"));
    if (!win) {
        throw std::runtime_error("Cannot open winds.csv");
    }
    std::string line;
    std::getline(win, line);  // header
    int rows = 0;
    while (std::getline(win, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string cell;
        int member = 0, hour = 0;
        double u = 0.0, v = 0.0;
        std::getline(ss, cell, ',');
        member = std::stoi(cell);
        std::getline(ss, cell, ',');
        hour = std::stoi(cell);
        std::getline(ss, cell, ',');
        u = std::stod(cell);
        std::getline(ss, cell, ',');
        v = std::stod(cell);
        if (member < 0 || member >= data.n_members || hour < 0 || hour >= FORECAST_HOURS) {
            throw std::runtime_error("Wind row is outside the valid range");
        }
        data.winds[member][hour] = WindSample{u, v};
        ++rows;
    }
    if (rows != data.n_members * FORECAST_HOURS) {
        throw std::runtime_error("winds.csv does not contain every member/hour pair");
    }

    validate_scenario(data);
    return data;
}

void validate_scenario(const ScenarioData& data) {
    if (data.n_members < 1) {
        throw std::runtime_error("Need at least one ensemble member");
    }
    const int n = field_size(data.grid.nx, data.grid.ny);
    auto check_finite = [](const std::vector<double>& a, const char* name) {
        for (double x : a) {
            if (!std::isfinite(x)) {
                throw std::runtime_error(std::string("Non-finite value in ") + name);
            }
        }
    };
    check_finite(data.concentration0, "C0");
    check_finite(data.population, "population");
    check_finite(data.emission_traffic, "S_traffic");
    check_finite(data.emission_industry, "S_industry");
    for (int h = 0; h < FORECAST_HOURS; ++h) {
        check_finite(data.emission_crop_by_hour[h], "S_crop");
    }
    for (int k = 0; k < n; ++k) {
        const int d = data.district[k];
        if (d < -1 || d >= N_DISTRICTS) {
            throw std::runtime_error("District mask contains an invalid id");
        }
        if (data.population[k] < 0.0) {
            throw std::runtime_error("Population cannot be negative");
        }
    }
    for (int m = 0; m < data.n_members; ++m) {
        for (int h = 0; h < FORECAST_HOURS; ++h) {
            const auto w = data.winds[m][h];
            if (!std::isfinite(w.u) || !std::isfinite(w.v)) {
                throw std::runtime_error("Non-finite wind sample");
            }
            if (std::abs(w.u) > WIND_ABS_MAX_M_S + 1e-9 ||
                std::abs(w.v) > WIND_ABS_MAX_M_S + 1e-9) {
                throw std::runtime_error("Wind exceeds the brief limit of 3 m/s");
            }
        }
    }
}
