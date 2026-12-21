#pragma once

#include "common.hpp"

#include <vector>

struct DistrictStats {
    double mean = 0.0;
    double max = 0.0;
    int cell_count = 0;
};

struct Hotspot {
    int i = 0;
    int j = 0;
    double value = 0.0;
};

struct FieldReduction {
    DistrictStats districts[N_DISTRICTS];
    double population_weighted_exposure = 0.0;
    int cells_above_150 = 0;
    int cells_above_250 = 0;
    std::vector<Hotspot> hotspots;
};

FieldReduction reduce_field(const double* C,
                            const double* population,
                            const int* district,
                            int nx,
                            int ny);
