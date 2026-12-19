#pragma once

// Race-free, paced sorting playback
//
// Race condition: the worker thread exclusively owns the array it sorts (the
// render thread never touches it). Progress is published as copies into a
// mutex-guarded snapshot; the render thread reads copies back, so locks are
// held only while copying, never while drawing.
//
// Playback speed: a preliminary comparison-counting run happens before the
// animation clock starts; afterwards the worker blocks on a condition
// variable whenever it reaches the comparison budget that the render thread
// grows with wall-clock time (set_budget), so any algorithm finishes in a
// predictable duration.

#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

class AnimatedSort {
public:
  using Count = std::uint64_t;

  struct Snapshot {
    std::vector<int> values;
    Count comparisons = 0;
    bool finished = false;
  };

  template <class Algorithm>
  AnimatedSort(std::vector<int> input, Algorithm algorithm) {
    displayed_.values = input;

    // Preliminary run: count comparisons without recording frames.
    // This happens before the animation clock starts.
    auto copy = input;

    algorithm(copy, [this](int a, int b) {
      ++total_comparisons_;
      return a < b;
    });

    worker_ = std::thread([this, values = std::move(input),
                           algorithm = std::move(algorithm)]() mutable {
      Count comparisons = 0;

      algorithm(values, [&](int a, int b) {
        {
          std::unique_lock lock(mutex_);

          if (!run_freely_ && comparisons >= allowed_comparisons_) {
            // The worker exclusively owns 'values'.
            // Publish a copy before waiting.
            displayed_.values = values;
            displayed_.comparisons = comparisons;

            cv_.wait(lock, [&] {
              return run_freely_ || comparisons < allowed_comparisons_;
            });
          }
        }

        ++comparisons;
        return a < b;
      });

      // Sorting can move elements after its final comparison.
      // Always publish the actual final array.
      {
        std::lock_guard lock(mutex_);
        displayed_.values = values;
        displayed_.comparisons = comparisons;
        displayed_.finished = true;
      }
    });
  }

  AnimatedSort(const AnimatedSort &) = delete;
  AnimatedSort &operator=(const AnimatedSort &) = delete;

  ~AnimatedSort() {
    // If the window closes early, remove pacing and let sorting finish.
    {
      std::lock_guard lock(mutex_);
      run_freely_ = true;
    }

    cv_.notify_one();

    if (worker_.joinable()) {
      worker_.join();
    }
  }

  // Written during construction; never changed afterward.
  Count comparison_count() const noexcept { return total_comparisons_; }

  void set_budget(Count comparisons) {
    {
      std::lock_guard lock(mutex_);
      allowed_comparisons_ = std::max(allowed_comparisons_, comparisons);
    }

    cv_.notify_one();
  }

  Snapshot snapshot() {
    std::lock_guard lock(mutex_);
    return displayed_;
  }

  bool finished() {
    std::lock_guard lock(mutex_);
    return displayed_.finished;
  }

private:
  std::mutex mutex_;
  std::condition_variable cv_;

  Snapshot displayed_;

  Count total_comparisons_ = 0;
  Count allowed_comparisons_ = 0;

  bool run_freely_ = false;
  std::thread worker_;
};
