#pragma once

#include "Rectangle.hpp"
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
    void start();
    void draw_sorting_bars(const raylib::Color& clr,
                           const AnimatedSort::Snapshot& std_frame,
                           const AnimatedSort::Snapshot& bubble_frame);
    void draw_one_sorting_bar(const raylib::Color& clr, raylib::Rectangle& rc,
                              const std::vector<int>& items, int i);
public:
    sort(int w, int h, int b);
    void update(raylib::Window &window, int screenWidth, int screenHeight);
    void draw(raylib::Window &window, int screenWidth, int screenHeight);
};
