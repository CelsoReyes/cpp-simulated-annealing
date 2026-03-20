// Cooling schedule policies.
#pragma once

#include <cmath>
#include <cstddef>

namespace sa {

inline double exponential_cooling(double t0, double alpha, std::size_t k) {
    return t0 * std::pow(alpha, static_cast<double>(k));
}

inline double linear_cooling(double t0, double delta, std::size_t k) {
    const double t = t0 - delta * static_cast<double>(k);
    return t > 0.0 ? t : 0.0;
}

struct GeometricCooling {
    double t0 = 1.0;
    double alpha = 1.0;

    double operator()(std::size_t k) const {
        return t0 * std::pow(alpha, static_cast<double>(k));
    }
};

struct LinearCooling {
    double t0 = 1.0;
    double delta = 0.0;

    double operator()(std::size_t k) const {
        return linear_cooling(t0, delta, k);
    }
};

} // namespace sa
