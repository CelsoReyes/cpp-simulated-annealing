// Configuration for simulated annealing and parallel tempering.
#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace sa {

struct Settings {
    using rng_type = std::mt19937_64;

    std::uint32_t seed = 42u;
    std::size_t max_iterations = 10000;

    double initial_temperature = 1.0;
    double final_temperature = 1e-6;

    std::size_t num_replicas = 1;
    std::vector<double> temperature_ladder;
    std::size_t num_threads = 1;
    std::size_t swap_interval = 10;
    bool store_trajectory = true;
    std::size_t trajectory_stride = 1;

    rng_type make_rng() const { return rng_type(seed); }
};

} // namespace sa
