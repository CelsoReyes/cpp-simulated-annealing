// Example: TSP optimization
#include <sa/annealing.hpp>
#include <sa/settings.hpp>
#include <iostream>
#include <vector>
#include <cmath>

struct TSP {
    std::vector<size_t> perm;
    static const std::vector<std::pair<double, double>> cities;
};
const std::vector<std::pair<double, double>> TSP::cities = {
    {0,0}, {1,0}, {1,1}, {0,1}
};
double tsp_dist(const std::pair<double, double>& a, const std::pair<double, double>& b) {
    double dx = a.first - b.first, dy = a.second - b.second;
    return std::sqrt(dx * dx + dy * dy);
}
double tsp_value(const TSP& s) {
    double sum = 0.0;
    for (size_t i = 0; i < s.perm.size(); ++i) {
        size_t j = (i + 1) % s.perm.size();
        sum += tsp_dist(TSP::cities[s.perm[i]], TSP::cities[s.perm[j]]);
    }
    return sum;
}
void tsp_move(TSP& s, sa::Settings::rng_type& rng) {
    std::uniform_int_distribution<size_t> dist(0, s.perm.size() - 1);
    size_t i = dist(rng), j = dist(rng);
    std::swap(s.perm[i], s.perm[j]);
}

int main() {
    sa::Settings settings;
    settings.seed = 321;
    settings.max_iterations = 2000;
    settings.initial_temperature = 1.0;
    settings.final_temperature = 1e-3;

    TSP init{{0,1,2,3}};
    auto result = sa::anneal(init, tsp_value, tsp_move, settings);
    std::cout << "Best tour: ";
    for (auto c : result.best_state.perm) std::cout << c << ' ';
    std::cout << "\nBest value: " << result.best_value << "\n";
    return 0;
}
