#include "reductions.hpp"

#include <algorithm>
#include <limits>

FieldReduction reduce_field(const double* C,
                            const double* population,
                            const int* district,
                            int nx,
                            int ny) {
    FieldReduction out;
    double district_sum[N_DISTRICTS] = {};
    double pop_sum = 0.0;
    double pop_exposure = 0.0;

    std::vector<Hotspot> cells;
    cells.reserve(static_cast<size_t>(nx * ny));

    for (int i = 1; i <= ny; ++i) {
        for (int j = 1; j <= nx; ++j) {
            const int k = idx(i, j, nx);
            const double c = C[k];
            const int d = district[k];
            if (d >= 0 && d < N_DISTRICTS) {
                district_sum[d] += c;
                out.districts[d].cell_count += 1;
                if (out.districts[d].cell_count == 1 || c > out.districts[d].max) {
                    out.districts[d].max = c;
                }
            }
            if (c > THRESHOLD_MODERATE) out.cells_above_150 += 1;
            if (c > THRESHOLD_HIGH) out.cells_above_250 += 1;

            pop_sum += population[k];
            pop_exposure += population[k] * c;
            cells.push_back(Hotspot{i, j, c});
        }
    }

    for (int d = 0; d < N_DISTRICTS; ++d) {
        if (out.districts[d].cell_count > 0) {
            out.districts[d].mean =
                district_sum[d] / static_cast<double>(out.districts[d].cell_count);
        }
    }

    out.population_weighted_exposure =
        (pop_sum > 0.0) ? (pop_exposure / pop_sum) : 0.0;

    const int keep = std::min(TOP_HOTSPOTS, static_cast<int>(cells.size()));
    std::partial_sort(cells.begin(), cells.begin() + keep, cells.end(),
                      [](const Hotspot& a, const Hotspot& b) {
                          if (a.value != b.value) return a.value > b.value;
                          if (a.i != b.i) return a.i < b.i;
                          return a.j < b.j;
                      });
    out.hotspots.assign(cells.begin(), cells.begin() + keep);
    return out;
}
