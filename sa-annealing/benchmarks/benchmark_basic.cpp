// Basic benchmark for SA/PT
#include <sa/annealing.hpp>
#include <sa/parallel_tempering.hpp>
#include <sa/settings.hpp>
#include <chrono>
#include <iostream>
#include <vector>

struct Quad {
    double x;
};
double quad_value(const Quad& s) { return s.x * s.x; }
void quad_move(Quad& s, sa::Settings::rng_type& rng) {
    const double u = static_cast<double>(rng()) / (static_cast<double>(sa::Settings::rng_type::max()) + 1.0);
    s.x += (2.0 * u - 1.0) * 0.1;
}

int main() {
    sa::Settings settings;
    settings.seed = 2026;
    settings.max_iterations = 10000;
    settings.initial_temperature = 1.0;
    settings.final_temperature = 1e-3;

    Quad init{5.0};
    auto t0 = std::chrono::high_resolution_clock::now();
    auto r = sa::anneal(init, quad_value, quad_move, settings);
    auto t1 = std::chrono::high_resolution_clock::now();
    double sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "Single-threaded SA: " << sec << " s, " << settings.max_iterations / sec << " it/s\n";

    // Parallel tempering
    settings.num_replicas = 4;
    settings.temperature_ladder = {1.0, 0.5, 0.2, 0.1};
    std::vector<Quad> inits = {Quad{5.0}, Quad{2.0}, Quad{-3.0}, Quad{1.0}};
    t0 = std::chrono::high_resolution_clock::now();
    auto pt = sa::parallel_tempering(inits, quad_value, quad_move, settings);
    t1 = std::chrono::high_resolution_clock::now();
    sec = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "Parallel tempering (4 replicas): " << sec << " s, " << settings.max_iterations * 4 / sec << " it/s\n";

    return 0;
}
