# sa-annealing

Deterministic C++17 library for simulated annealing (SA) and parallel tempering (PT, replica exchange).

The library is designed for reproducible optimization workflows in continuous and combinatorial spaces, with explicit RNG control and deterministic parallel execution.

## Overview

Simulated annealing searches for low-energy states using Metropolis acceptance:

$$
P(\text{accept}) = \min(1, e^{-\Delta E / T})
$$

Parallel tempering runs multiple replicas at different temperatures and attempts deterministic exchanges between adjacent temperatures to improve exploration and reduce local-trap behavior.

## Determinism Guarantees

- Explicit, seedable RNG via settings.
- RNG engine is `std::mt19937_64`.
- No global mutable state.
- Deterministic replica ordering and swap schedule.
- Swap order is fixed: even pairs first, then odd pairs.
- Deterministic static task mapping in PT updates (`parallel_for` with fixed index ownership) independent of thread count.
- Same seed + same settings => identical traces and results.

## Project Layout

```text
sa-annealing/
	include/sa/
		annealing.hpp
		parallel_tempering.hpp
		thread_pool.hpp
		cooling.hpp
		settings.hpp
		result.hpp
	tests/
		test_determinism.cpp
		test_correctness.cpp
		test_parallel.cpp
		test_regression.cpp
	benchmarks/
		benchmark_basic.cpp
	examples/
		example_quadratic.cpp
		example_tsp.cpp
	.github/workflows/ci.yml
	CMakeLists.txt
	README.md
	LICENSE
```

## API (Basic)

`sa::Settings`
- `seed`, `max_iterations`
- `initial_temperature`, `final_temperature`
- `num_replicas`, `temperature_ladder`
- `num_threads`, `swap_interval`
- `store_trajectory`, `trajectory_stride`

`sa::anneal(state, value_fn, move_fn, settings, cooling)`
- Generic single-chain SA.
- `value_fn(const State&) -> double`
- `move_fn(State&, rng)` mutates candidate.
- Optional `cooling(iteration) -> temperature` policy.

`sa::parallel_tempering(initial_states, value_fn, move_fn, settings)`
- Deterministic replica exchange with fixed adjacent swaps.
- Returns replica results plus global swap stats.

`sa::Result<State>`
- `best_state`, `best_value`
- `trajectory`, `values`
- `acceptance_rate`

`sa::ParallelTemperingResult<State>`
- `replicas`
- `attempted_swaps`, `accepted_swaps`, `swap_acceptance_rate`

## Examples

- Continuous optimization: `examples/example_quadratic.cpp`
- Combinatorial optimization: `examples/example_tsp.cpp`

Both examples compile as standalone executables through CMake.

## Tests

- Determinism tests:
	- same seed => same outputs
	- repeated runs => identical outputs
	- different thread counts => identical PT outputs
- Correctness tests:
	- quadratic minimization
	- bitstring one-count minimization
	- small TSP with known optimum
- Statistical tests:
	- high-temperature acceptance > low-temperature acceptance
	- PT swap acceptance in `(0, 1)`
- Regression tests:
	- fixed-seed expected best value and trace hash

## Benchmarks

`benchmarks/benchmark_basic.cpp` reports:
- SA runtime and iterations/sec
- PT runtime and iterations/sec

## Build

Requirements:
- CMake 3.16+
- C++17 compiler

Configure/build/test:

```bash
cmake -S . -B build -DBUILD_TESTS=ON -DBUILD_BENCHMARKS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake options:
- `BUILD_TESTS`
- `BUILD_BENCHMARKS`

## VS Code Task

A ready build/test task is included in `.vscode/tasks.json`.
Run `Build + Test` from VS Code tasks.

## CI

GitHub Actions pipeline in `.github/workflows/ci.yml` builds and tests on:
- Ubuntu (gcc, clang)
- macOS (clang)
- Windows (MSVC)

## License

MIT
