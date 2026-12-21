#pragma once

#include "common.hpp"

#include <string>
#include <vector>

struct WindSample {
    double u = 0.0;  // m/s, positive toward east
    double v = 0.0;  // m/s, positive toward north
};

struct ScenarioData {
    GridSpec grid;
    int n_members = 1;
    std::string data_label;  // always describes the dataset origin
    std::vector<double> concentration0;          // haloed
    std::vector<double> population;              // haloed, interior used
    std::vector<int> district;                   // haloed, 0..8
    std::vector<double> emission_traffic;        // haloed
    std::vector<double> emission_industry;       // haloed
    std::vector<std::vector<double>> emission_crop_by_hour;  // [hour][cell]
    std::vector<std::vector<WindSample>> winds;  // [member][hour]
};

ScenarioData load_scenario(const std::string& data_dir, Tier expected_tier);
void validate_scenario(const ScenarioData& data);
