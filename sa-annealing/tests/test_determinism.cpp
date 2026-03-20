// Determinism tests.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

#include <sa/annealing.hpp>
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
    s.x += (2.0 * u - 1.0) * 0.1;
}

int main() {
    sa::Settings settings;
    settings.seed = 12345u;
    settings.max_iterations = 600;
    settings.initial_temperature = 1.2;
    settings.final_temperature = 1e-3;
    settings.num_threads = 1;

    const Quad init{5.0};
    const auto r1 = sa::anneal(init, quad_value, quad_move, settings);
    const auto r2 = sa::anneal(init, quad_value, quad_move, settings);
    assert(r1.best_value == r2.best_value);
    assert(r1.best_state == r2.best_state);
    assert(r1.values == r2.values);

    settings.num_threads = 4;
    const auto r3 = sa::anneal(init, quad_value, quad_move, settings);
    assert(r1.best_value == r3.best_value);
    assert(r1.best_state == r3.best_state);
    assert(r1.values == r3.values);

    settings.num_replicas = 4;
    settings.temperature_ladder = {1.2, 0.6, 0.25, 0.1};
    const std::vector<Quad> starts = {{5.0}, {2.0}, {-3.0}, {1.0}};

    settings.num_threads = 1;
    const auto pt1 = sa::parallel_tempering(starts, quad_value, quad_move, settings);
    const auto pt2 = sa::parallel_tempering(starts, quad_value, quad_move, settings);
    settings.num_threads = 4;
    const auto pt3 = sa::parallel_tempering(starts, quad_value, quad_move, settings);

    for (std::size_t i = 0; i < pt1.size(); ++i) {
        assert(pt1[i].best_value == pt2[i].best_value);
        assert(pt1[i].best_value == pt3[i].best_value);
        assert(pt1[i].best_state == pt2[i].best_state);
        assert(pt1[i].best_state == pt3[i].best_state);
        assert(pt1[i].values == pt2[i].values);
        assert(pt1[i].values == pt3[i].values);
    }

    std::cout << "determinism ok\n";
    return 0;
}
