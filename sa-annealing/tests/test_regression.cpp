// Regression test with fixed deterministic outputs.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>

#include <sa/annealing.hpp>
#include <sa/settings.hpp>

struct Quad {
    double x;
};

double quad_value(const Quad& s) {
    return s.x * s.x;
}

void quad_move(Quad& s, sa::Settings::rng_type& rng) {
    const double u = static_cast<double>(rng()) / (static_cast<double>(sa::Settings::rng_type::max()) + 1.0);
    s.x += (2.0 * u - 1.0) * 0.1;
}

std::uint64_t hash_trace(const std::vector<double>& values) {
    std::uint64_t h = 1469598103934665603ull;
    for (double v : values) {
        const std::uint64_t x = static_cast<std::uint64_t>(std::llround(v * 1e9));
        h ^= x;
        h *= 1099511628211ull;
    }
    return h;
}

int main() {
    sa::Settings settings;
    settings.seed = 9999u;
    settings.max_iterations = 300;
    settings.initial_temperature = 1.0;
    settings.final_temperature = 1e-3;

    const auto run = sa::anneal(Quad{3.0}, quad_value, quad_move, settings);

    const double expected_best_value = 0.000000501802048;
    const std::uint64_t expected_trace_hash = 5763179168101360965ull;

    assert(std::abs(run.best_value - expected_best_value) < 1e-15);
    assert(hash_trace(run.values) == expected_trace_hash);

    std::cout << "regression ok\n";
    return 0;
}
