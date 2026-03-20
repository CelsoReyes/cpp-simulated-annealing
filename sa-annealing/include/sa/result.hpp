// Optimization run result and metrics.
#pragma once

#include <cstddef>
#include <vector>

namespace sa {

template <typename State, typename Value = double>
struct Result {
	State best_state{};
	Value best_value{};

	std::vector<State> trajectory;
	std::vector<Value> values;

	std::size_t iterations = 0;
	double acceptance_rate = 0.0;
	double runtime_sec = 0.0;
};

template <typename State, typename Value = double>
struct ParallelTemperingResult {
    std::vector<Result<State, Value>> replicas;
    std::size_t attempted_swaps = 0;
    std::size_t accepted_swaps = 0;
    double swap_acceptance_rate = 0.0;

    std::size_t size() const { return replicas.size(); }
    const Result<State, Value>& operator[](std::size_t i) const { return replicas[i]; }
    Result<State, Value>& operator[](std::size_t i) { return replicas[i]; }
};

} // namespace sa
