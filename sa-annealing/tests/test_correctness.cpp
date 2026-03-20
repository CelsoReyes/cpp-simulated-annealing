// Correctness tests.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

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
    s.x += (2.0 * u - 1.0) * 0.15;
}

struct Bitstring {
    std::vector<int> bits;
};

double bitstring_value(const Bitstring& s) {
    return static_cast<double>(std::count(s.bits.begin(), s.bits.end(), 1));
}

void bitstring_move(Bitstring& s, sa::Settings::rng_type& rng) {
    const std::size_t idx = static_cast<std::size_t>(rng() % s.bits.size());
    s.bits[idx] = 1 - s.bits[idx];
}

struct TspState {
    std::vector<std::size_t> perm;
};

static const std::vector<std::pair<double, double>> kCities = {
    {0.0, 0.0},
    {1.0, 0.0},
    {1.0, 1.0},
    {0.0, 1.0},
};

double dist(const std::pair<double, double>& a, const std::pair<double, double>& b) {
    const double dx = a.first - b.first;
    const double dy = a.second - b.second;
    return std::sqrt(dx * dx + dy * dy);
}

double tsp_value(const TspState& s) {
    double tour = 0.0;
    for (std::size_t i = 0; i < s.perm.size(); ++i) {
        const std::size_t j = (i + 1) % s.perm.size();
        tour += dist(kCities[s.perm[i]], kCities[s.perm[j]]);
    }
    return tour;
}

void tsp_move(TspState& s, sa::Settings::rng_type& rng) {
    const std::size_t i = static_cast<std::size_t>(rng() % s.perm.size());
    const std::size_t j = static_cast<std::size_t>(rng() % s.perm.size());
    std::swap(s.perm[i], s.perm[j]);
}

int main() {
    sa::Settings settings;
    settings.seed = 42u;
    settings.max_iterations = 10000;
    settings.initial_temperature = 1.0;
    settings.final_temperature = 1e-4;

    const auto q = sa::anneal(Quad{7.0}, quad_value, quad_move, settings);
    assert(std::abs(q.best_state.x) < 0.5);

    const Bitstring bits0{{1, 1, 1, 1, 1, 1, 1, 1}};
    const auto bits = sa::anneal(bits0, bitstring_value, bitstring_move, settings);
    assert(bits.best_value == 0.0);

    const TspState tsp0{{0, 1, 2, 3}};
    const auto tsp = sa::anneal(tsp0, tsp_value, tsp_move, settings);
    assert(std::abs(tsp.best_value - 4.0) < 1e-9);

    std::cout << "correctness ok\n";
    return 0;
}
