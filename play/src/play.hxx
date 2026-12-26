#pragma once

#include "Rectangle.hpp"
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOUSER
#define NOUSER
#endif
#include <windows.h>
#undef near
#undef far
#endif
#include <raylib-cpp.hpp>
#include <chrono>
#include <optional>

#include "animated_sort.hxx"

class sort {
    // Each player owns its sorted array in a worker thread and hands out
    // mutex-guarded snapshots; see animated_sort.hxx (ported from
    // sort-exam.cxx). Recreated on every run, so no state is shared between
    // runs and the old race on items1/items2 is gone.
    std::optional<AnimatedSort> std_sort;
    std::optional<AnimatedSort> bubble;
    AnimatedSort::Count max_total = 0;
    bool started = false;
    std::chrono::steady_clock::time_point start_time;
    raylib::Rectangle rc1;
    raylib::Rectangle rc2;
    int bar_width;
    float bar_height_unit;
    int element_count = 0;
    // Replay pacing target: both algorithms share one comparisons-per-second
    // rate derived from the slower one, so bubble sort finishes in about this
    // many seconds while std::sort (fewer comparisons) finishes earlier --
    // same as sort-exam.cxx.
    double replay_seconds;
    void start();
    void draw_sorting_bars(const raylib::Color& clr,
                           const AnimatedSort::Snapshot& std_frame,
                           const AnimatedSort::Snapshot& bubble_frame);
    void draw_one_sorting_bar(const raylib::Color& clr, raylib::Rectangle& rc,
                              const std::vector<int>& items, int i);
public:
    sort(int w, int h, int b, double seconds);
    void update(raylib::Window &window, int screenWidth, int screenHeight);
    void draw(raylib::Window &window, int screenWidth, int screenHeight);
};
