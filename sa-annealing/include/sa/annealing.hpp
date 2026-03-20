// Simulated annealing (Metropolis) implementation.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "cooling.hpp"
#include "result.hpp"
#include "settings.hpp"

namespace sa {

namespace detail {

template <typename Rng>
inline double uniform_01(Rng& rng) {
	const double num = static_cast<double>(rng());
	const double den = static_cast<double>(Rng::max()) + 1.0;
	return num / den;
}

inline double metropolis_acceptance_probability(double delta_e, double temperature) {
	if (delta_e <= 0.0) {
		return 1.0;
	}
	if (!(temperature > 0.0) || !std::isfinite(temperature)) {
		return 0.0;
	}
	const double exponent = -delta_e / temperature;
	if (exponent <= -745.0) {
		return 0.0;
	}
	if (exponent >= 0.0) {
		return 1.0;
	}
	return std::exp(exponent);
}

} // namespace detail

template <typename State, typename ValueFunc, typename MoveFunc, typename CoolingPolicy>
Result<State> anneal(
	State initial_state,
	ValueFunc value_fn,
	MoveFunc move_fn,
	const Settings& settings,
	CoolingPolicy cooling) {
	using rng_type = typename Settings::rng_type;

	rng_type rng = settings.make_rng();
	State current_state = std::move(initial_state);
	double current_value = static_cast<double>(value_fn(current_state));

	State best_state = current_state;
	double best_value = current_value;

	const std::size_t max_iter = settings.max_iterations;
	Result<State> result;
	const std::size_t stride = settings.trajectory_stride == 0 ? 1 : settings.trajectory_stride;
	if (settings.store_trajectory) {
		result.trajectory.reserve((max_iter + stride - 1) / stride);
	}
	result.values.reserve(max_iter);

	std::size_t accepted_moves = 0;

	for (std::size_t iter = 0; iter < max_iter; ++iter) {
		const double temperature = cooling(iter);

		State candidate_state = current_state;
		move_fn(candidate_state, rng);
		const double candidate_value = static_cast<double>(value_fn(candidate_state));
		const double delta_e = candidate_value - current_value;

		const double accept_p = detail::metropolis_acceptance_probability(delta_e, temperature);
		const bool accept = detail::uniform_01(rng) < accept_p;

		if (accept) {
			current_state = std::move(candidate_state);
			current_value = candidate_value;
			++accepted_moves;

			if (current_value < best_value) {
				best_value = current_value;
				best_state = current_state;
			}
		}

		if (settings.store_trajectory && (iter % stride == 0)) {
			result.trajectory.push_back(current_state);
		}
		result.values.push_back(current_value);
	}

	result.best_state = std::move(best_state);
	result.best_value = best_value;
	result.iterations = max_iter;
	result.acceptance_rate = max_iter == 0 ? 0.0 : static_cast<double>(accepted_moves) / static_cast<double>(max_iter);
	return result;
}

template <typename State, typename ValueFunc, typename MoveFunc>
Result<State> anneal(
	State initial_state,
	ValueFunc value_fn,
	MoveFunc move_fn,
	const Settings& settings) {
	const std::size_t max_iter = settings.max_iterations;
	const double safe_t0 = settings.initial_temperature > 0.0 ? settings.initial_temperature : 1.0;
	const double safe_tf = settings.final_temperature > 0.0 ? settings.final_temperature : safe_t0;
	const double alpha = max_iter > 1
		? std::pow(safe_tf / safe_t0, 1.0 / static_cast<double>(max_iter - 1))
		: 1.0;
	GeometricCooling cooling{safe_t0, alpha};
	return anneal(std::move(initial_state), value_fn, move_fn, settings, cooling);
}

} // namespace sa
