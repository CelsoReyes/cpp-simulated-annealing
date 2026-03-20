// Parallel tempering (replica exchange) implementation.
#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <vector>

#include "annealing.hpp"
#include "result.hpp"
#include "settings.hpp"
#include "thread_pool.hpp"

namespace sa {

template <typename State, typename ValueFunc, typename MoveFunc>
ParallelTemperingResult<State> parallel_tempering(
	const std::vector<State>& initial_states,
	ValueFunc value_fn,
	MoveFunc move_fn,
	const Settings& settings) {
	using rng_type = typename Settings::rng_type;

	const std::size_t n = initial_states.size();
	assert(n > 0);
	assert(settings.num_replicas == n);

	std::vector<double> temperatures = settings.temperature_ladder;
	if (temperatures.empty()) {
		temperatures.resize(n);
		const double t0 = settings.initial_temperature > 0.0 ? settings.initial_temperature : 1.0;
		const double tf = settings.final_temperature > 0.0 ? settings.final_temperature : t0;
		const double alpha = n > 1
			? std::pow(tf / t0, 1.0 / static_cast<double>(n - 1))
			: 1.0;
		for (std::size_t i = 0; i < n; ++i) {
			temperatures[i] = t0 * std::pow(alpha, static_cast<double>(i));
		}
	}
	assert(temperatures.size() == n);

	std::vector<State> states = initial_states;
	std::vector<double> values(n, 0.0);
	std::vector<State> best_states = initial_states;
	std::vector<double> best_values(n, 0.0);
	std::vector<std::size_t> accepted_moves(n, 0);
	for (std::size_t i = 0; i < n; ++i) {
		values[i] = static_cast<double>(value_fn(states[i]));
		best_values[i] = values[i];
	}

	std::vector<rng_type> rngs;
	rngs.reserve(n);
	for (std::size_t i = 0; i < n; ++i) {
		std::seed_seq seq{
			static_cast<std::uint32_t>(settings.seed),
			static_cast<std::uint32_t>(i),
			static_cast<std::uint32_t>(0x9e3779b9u ^ (settings.seed + static_cast<std::uint32_t>(i)))
		};
		rngs.emplace_back(seq);
	}

	const std::size_t iters = settings.max_iterations;
	const std::size_t swap_interval = settings.swap_interval == 0 ? 1 : settings.swap_interval;
	const std::size_t stride = settings.trajectory_stride == 0 ? 1 : settings.trajectory_stride;

	std::vector<std::vector<State>> trajectories(n);
	std::vector<std::vector<double>> traces(n);
	for (std::size_t i = 0; i < n; ++i) {
		if (settings.store_trajectory) {
			trajectories[i].reserve((iters + stride - 1) / stride);
		}
		traces[i].reserve(iters);
	}

	std::size_t attempted_swaps = 0;
	std::size_t accepted_swaps = 0;

	const std::size_t workers = settings.num_threads == 0 ? 1 : std::min(settings.num_threads, n);
	ThreadPool pool(workers);

	for (std::size_t iter = 0; iter < iters; ++iter) {
		std::vector<State> next_states(n);
		std::vector<double> next_values(n, 0.0);
		std::vector<bool> move_accepted(n, false);

		pool.parallel_for(n, [&](std::size_t r) {
			State candidate = states[r];
			move_fn(candidate, rngs[r]);
			const double candidate_value = static_cast<double>(value_fn(candidate));
			const double delta_e = candidate_value - values[r];

			const double accept_p = detail::metropolis_acceptance_probability(delta_e, temperatures[r]);
			const bool accept = detail::uniform_01(rngs[r]) < accept_p;

			if (accept) {
				next_states[r] = std::move(candidate);
				next_values[r] = candidate_value;
				move_accepted[r] = true;
			} else {
				next_states[r] = states[r];
				next_values[r] = values[r];
			}
		});

		for (std::size_t r = 0; r < n; ++r) {
			states[r] = std::move(next_states[r]);
			values[r] = next_values[r];
			if (move_accepted[r]) {
				++accepted_moves[r];
			}
			if (values[r] < best_values[r]) {
				best_values[r] = values[r];
				best_states[r] = states[r];
			}
		}

		if ((iter + 1) % swap_interval == 0) {
			for (std::size_t i = 0; i + 1 < n; i += 2) {
				const double beta_i = 1.0 / temperatures[i];
				const double beta_j = 1.0 / temperatures[i + 1];
				const double exponent = (beta_i - beta_j) * (values[i + 1] - values[i]);
				const double swap_p = exponent >= 0.0 ? 1.0 : std::exp(std::max(-745.0, exponent));
				++attempted_swaps;
				if (detail::uniform_01(rngs[i]) < swap_p) {
					std::swap(states[i], states[i + 1]);
					std::swap(values[i], values[i + 1]);
					++accepted_swaps;
				}
			}

			for (std::size_t i = 1; i + 1 < n; i += 2) {
				const double beta_i = 1.0 / temperatures[i];
				const double beta_j = 1.0 / temperatures[i + 1];
				const double exponent = (beta_i - beta_j) * (values[i + 1] - values[i]);
				const double swap_p = exponent >= 0.0 ? 1.0 : std::exp(std::max(-745.0, exponent));
				++attempted_swaps;
				if (detail::uniform_01(rngs[i]) < swap_p) {
					std::swap(states[i], states[i + 1]);
					std::swap(values[i], values[i + 1]);
					++accepted_swaps;
				}
			}
		}

		for (std::size_t r = 0; r < n; ++r) {
			if (settings.store_trajectory && (iter % stride == 0)) {
				trajectories[r].push_back(states[r]);
			}
			traces[r].push_back(values[r]);
		}
	}

	ParallelTemperingResult<State> out;
	out.replicas.resize(n);
	out.attempted_swaps = attempted_swaps;
	out.accepted_swaps = accepted_swaps;
	out.swap_acceptance_rate = attempted_swaps == 0 ? 0.0 : static_cast<double>(accepted_swaps) / static_cast<double>(attempted_swaps);
	for (std::size_t r = 0; r < n; ++r) {
		out.replicas[r].best_state = std::move(best_states[r]);
		out.replicas[r].best_value = best_values[r];
		out.replicas[r].trajectory = std::move(trajectories[r]);
		out.replicas[r].values = std::move(traces[r]);
		out.replicas[r].iterations = iters;
		out.replicas[r].acceptance_rate = iters == 0 ? 0.0 : static_cast<double>(accepted_moves[r]) / static_cast<double>(iters);
	}
	return out;
}

} // namespace sa
