// Example: quadratic function optimization
#include <sa/annealing.hpp>
#include <sa/settings.hpp>
#include <iostream>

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
    settings.seed = 123;
    settings.max_iterations = 1000;
    settings.initial_temperature = 1.0;
    settings.final_temperature = 1e-3;

    Quad init{5.0};
    auto result = sa::anneal(init, quad_value, quad_move, settings);
    std::cout << "Best x: " << result.best_state.x << "\n";
    std::cout << "Best value: " << result.best_value << "\n";
    return 0;
}
