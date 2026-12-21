#pragma once

#include <chrono>

// Wall-clock timer used for every reported measurement.
class WallTimer {
public:
    void start() { t0_ = std::chrono::steady_clock::now(); }

    double stop_seconds() const {
        const auto t1 = std::chrono::steady_clock::now();
        return std::chrono::duration<double>(t1 - t0_).count();
    }

private:
    std::chrono::steady_clock::time_point t0_{};
};
