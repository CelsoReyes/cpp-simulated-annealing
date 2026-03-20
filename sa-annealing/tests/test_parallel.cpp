// Parallel + statistical tests.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

#include <sa/annealing.hpp>
#include <sa/cooling.hpp>
#include <sa/parallel_tempering.hpp>
#include <sa/settings.hpp>

struct Quad {
    double x;
    bool operator==(const Quad& other) const { return x == other.x; }
};

double quad_value(const Quad& s) {
    return s.x * s.x;
}

void quad_move(Quad& s, sa::Settings::rng_type& rng) {
    const double u = static_cast<double>(rng()) / (static_cast<double>(sa::Settings::rng_type::max()) + 1.0);
    s.x += (2.0 * u - 1.0) * 0.2;
}

int main() {
    sa::Settings settings;
    settings.seed = 2026u;
    settings.max_iterations = 800;
    settings.initial_temperature = 1.5;
    settings.final_temperature = 1e-3;
    settings.num_replicas = 4;
    settings.temperature_ladder = {1.5, 0.7, 0.3, 0.1};
    settings.swap_interval = 5;

    const std::vector<Quad> starts = {{5.0}, {2.0}, {-3.0}, {1.0}};

    settings.num_threads = 1;
    const auto pt_1 = sa::parallel_tempering(starts, quad_value, quad_move, settings);
    settings.num_threads = 4;
    const auto pt_4 = sa::parallel_tempering(starts, quad_value, quad_move, settings);

    for (std::size_t i = 0; i < pt_1.size(); ++i) {
        assert(pt_1[i].best_value == pt_4[i].best_value);
        assert(pt_1[i].values == pt_4[i].values);
    }

    const auto high_t = sa::anneal(
        Quad{5.0},
        quad_value,
        quad_move,
        settings,
        [](std::size_t) { return 1.0; });

    const auto low_t = sa::anneal(
        Quad{5.0},
        quad_value,
        quad_move,
        settings,
        [](std::size_t) { return 0.01; });

    assert(high_t.acceptance_rate > low_t.acceptance_rate);

    const double swap_rate = pt_1.swap_acceptance_rate;
    assert(swap_rate > 0.0);
    assert(swap_rate < 1.0);

    std::cout << "parallel/statistical ok\n";
    return 0;
}
