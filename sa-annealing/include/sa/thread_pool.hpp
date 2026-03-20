// Deterministic fixed-size thread pool with static index mapping.
#pragma once

#include <cassert>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace sa {

class ThreadPool {
public:
	explicit ThreadPool(std::size_t num_threads) {
		assert(num_threads > 0);
		workers_.reserve(num_threads);
		for (std::size_t i = 0; i < num_threads; ++i) {
			workers_.emplace_back([this, i] { worker_loop(i); });
		}
	}

	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	~ThreadPool() {
		{
			std::lock_guard<std::mutex> lock(mutex_);
			stop_ = true;
		}
		start_cv_.notify_all();
		for (std::thread& worker : workers_) {
			if (worker.joinable()) {
				worker.join();
			}
		}
	}

	template <typename Func>
	void parallel_for(std::size_t count, Func&& func) {
		std::function<void(std::size_t)> local = std::forward<Func>(func);
		{
			std::lock_guard<std::mutex> lock(mutex_);
			work_count_ = count;
			current_func_ = std::move(local);
			completed_workers_ = 0;
			++generation_;
		}
		start_cv_.notify_all();
		std::unique_lock<std::mutex> lock(mutex_);
		done_cv_.wait(lock, [this] { return completed_workers_ == workers_.size(); });
	}

private:
	void worker_loop(std::size_t worker_id) {
		std::size_t seen_generation = 0;
		while (true) {
			std::function<void(std::size_t)> task;
			std::size_t count = 0;
			std::size_t generation = 0;
			{
				std::unique_lock<std::mutex> lock(mutex_);
				start_cv_.wait(lock, [this, &seen_generation] { return stop_ || generation_ != seen_generation; });
				if (stop_) {
					return;
				}
				task = current_func_;
				count = work_count_;
				generation = generation_;
			}

			for (std::size_t i = worker_id; i < count; i += workers_.size()) {
				task(i);
			}

			{
				std::lock_guard<std::mutex> lock(mutex_);
				seen_generation = generation;
				++completed_workers_;
				if (completed_workers_ == workers_.size()) {
					done_cv_.notify_one();
				}
			}
		}
	}

	std::vector<std::thread> workers_;
	std::function<void(std::size_t)> current_func_;
	std::size_t work_count_ = 0;
	std::mutex mutex_;
	std::condition_variable start_cv_;
	std::condition_variable done_cv_;
	std::size_t generation_ = 0;
	std::size_t completed_workers_ = 0;
	bool stop_ = false;
};

} // namespace sa
