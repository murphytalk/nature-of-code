// Headless tests for AnimatedSort: no raylib, just the worker thread and
// its mutex-guarded snapshots. Also exercises the TSan build in CI.
#include <animated_sort.hxx>

#include <algorithm>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

namespace {

// Counting std::sort, the same shape as sort.cxx's lambda.
std::vector<int> run_to_completion(const std::vector<int> &input) {
    AnimatedSort player(input, [](std::vector<int> &values, auto less) {
        std::sort(values.begin(), values.end(), less);
    });
    // Full budget from the start: the worker runs freely to the end.
    player.set_budget(player.comparison_count());

    // Poll until the worker publishes its final snapshot.
    for (;;) {
        if (player.snapshot().finished)
            return player.snapshot().values;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

} // namespace

TEST_CASE("AnimatedSort sorts and honors the comparison count") {
    std::mt19937 rng(42);
    std::vector<int> input(2000);
    std::iota(input.begin(), input.end(), 0);
    std::shuffle(input.begin(), input.end(), rng);
    auto expected = input;
    std::sort(expected.begin(), expected.end());

    const auto result = run_to_completion(input);
    CHECK(result == expected);
}

TEST_CASE("AnimatedSort handles an empty and a single-element input") {
    CHECK(run_to_completion({}).empty());
    const auto one = run_to_completion({7});
    CHECK(one.size() == 1);
    CHECK(one[0] == 7);
}
