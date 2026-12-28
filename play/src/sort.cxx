#include "play.hxx"

#include <algorithm>
#include <chrono>
#include <iterator> // for std::iter_swap
#include <random>
#include <string>
#include <vector>

namespace {
int random_v(int min, int max) {
  static std::random_device rd;
  static std::mt19937 mt(rd());
  std::uniform_int_distribution<int> dist(min, max);
  return dist(mt);
}

template <class RandomIt, class Compare>
void bubble_sort(RandomIt first, RandomIt last, Compare comp) {
  bool swapped = true;
  while (swapped) {
    swapped = false;
    for (RandomIt it = first; it != last - 1; ++it) {
      if (comp(*(it + 1), *it)) {
        std::iter_swap(it, it + 1);
        swapped = true;
      }
    }
    --last; // Each pass through the list places the next largest element in its
            // correct position
  }
}

constexpr int space_between_bar = 1; // space between bars
constexpr int frame_margin = 2;

std::vector<int> make_random(int n) {
  std::vector<int> values;
  values.reserve(n);
  for (int i = 0; i < n; ++i) {
    values.push_back(random_v(1, n));
  }
  return values;
}

std::string comparison_text(const AnimatedSort::Snapshot &frame,
                            AnimatedSort::Count total) {
  return "Comparisons: " + std::to_string(frame.comparisons) + " / " +
         std::to_string(total);
}
} // namespace

sort::sort(int w, int h, int b, double seconds)
    // a non-positive duration would divide by zero when deriving the
    // comparisons-per-second pace in update(); keep it at least playable
    : replay_seconds(std::max(seconds, 0.1)) {
  /*  let n be num of bars
   *
   *  n * b + (n-1) * s = w
   */
  // arrange 2 sorting areas vertically
  w -= 2 * frame_margin;
  h = (h - frame_margin) / 2;
  // A tiny window or a zero/negative bar width (straight from the CLI or the
  // menu text boxes) would make b+1 or n zero and divide by zero; clamp both.
  const int bar_w = std::max(b, 1);
  const int n = std::max(1, (w + space_between_bar) / (bar_w + space_between_bar));
  bar_width = (w - (n - 1) * space_between_bar) / n;
  bar_height_unit = static_cast<float>(h) / static_cast<float>(n);

  rc1 = raylib::Rectangle(static_cast<float>(frame_margin), static_cast<float>(frame_margin),
                          static_cast<float>(w), static_cast<float>(h));
  rc2 = raylib::Rectangle(static_cast<float>(frame_margin),
                          static_cast<float>(frame_margin + h + frame_margin),
                          static_cast<float>(w), static_cast<float>(h));

  element_count = n;
}

void sort::start() {
  // ~AnimatedSort removes pacing and joins, so restarting (or quitting)
  // mid-sort is instant instead of waiting for the old threads to finish.
  std_sort.reset();
  bubble.reset();

  // One shared input; each player moves its own copy into its worker thread,
  // which then owns it exclusively -- the render thread never sees it.
  const auto data = make_random(element_count);

  bubble.emplace(data, [](auto &values, auto less) {
    bubble_sort(values.begin(), values.end(), less);
  });
  std_sort.emplace(data, [](auto &values, auto less) {
    std::sort(values.begin(), values.end(), less);
  });

  // Comparison totals come from the preliminary counting runs that each
  // constructor performed before its worker started.
  max_total =
      std::max(bubble->comparison_count(), std_sort->comparison_count());

  start_time = std::chrono::steady_clock::now();
  started = true;
}

void sort::update(raylib::Window &window, int, int) {
  if (!started) {
    if (IsKeyPressed(KEY_SPACE))
      start();
    return;
  }

  // Playback speed = a comparison budget grown with wall-clock time:
  // budget = elapsed * comparisons_per_second, capped at the total.
  const double elapsed = std::chrono::duration<double>(
                             std::chrono::steady_clock::now() - start_time)
                             .count();
  const double comparisons_per_second =
      static_cast<double>(std::max<AnimatedSort::Count>(max_total, 1)) /
      replay_seconds;
  const auto budget = static_cast<AnimatedSort::Count>(
      std::min(elapsed * comparisons_per_second,
               static_cast<double>(max_total)));

  bubble->set_budget(budget);
  std_sort->set_budget(budget);

  const bool finished = std_sort->finished() && bubble->finished();

  if (finished && IsKeyPressed(KEY_Q)) {
    window.Close();
    return;
  }
  if (finished && IsKeyPressed(KEY_SPACE)) {
    start(); // run again with fresh random data
  }
}

void sort::draw(raylib::Window &, int screenWidth, int screenHeight) {
  ClearBackground(RAYWHITE);
  if (!started) {
    raylib::Color foreground(0, 68, 130);
    constexpr char txt[] = "Press space to run";
    constexpr int font_size = 50;
    const auto textWidth = MeasureText(txt, font_size);
    float posX = static_cast<float>(screenWidth - textWidth) / 2.0f;
    float posY = static_cast<float>(screenHeight - font_size) / 2.0f;
    foreground.DrawText(txt, static_cast<int>(posX), static_cast<int>(posY),
                        font_size);
  } else {
    // Copy snapshots out under the players' mutexes, then draw from the
    // copies -- no lock is ever held while drawing.
    const auto std_frame = std_sort->snapshot();
    const auto bubble_frame = bubble->snapshot();

    draw_sorting_bars(BLACK, std_frame, bubble_frame);

    if (std_frame.finished && bubble_frame.finished) {
      constexpr char txt[] = "Press q to quit";
      constexpr int font_size = 20;
      const auto textWidth = MeasureText(txt, font_size);
      const float posX = static_cast<float>(screenWidth - textWidth) / 2.0f;
      raylib::Color(RED).DrawText(txt, static_cast<int>(posX), 10, font_size);
    }
  }
}

void sort::draw_sorting_bars(const raylib::Color &clr,
                             const AnimatedSort::Snapshot &std_frame,
                             const AnimatedSort::Snapshot &bubble_frame) {
  // Panel titles and comparison counters, drawn once per panel.
  const int title_x = frame_margin;
  clr.DrawText("std::sort", title_x, static_cast<int>(rc1.y) + title_x, 10);
  clr.DrawText(comparison_text(std_frame, std_sort->comparison_count()),
               title_x, static_cast<int>(rc1.y) + title_x + 12, 10);
  clr.DrawText("bubble sort", title_x, static_cast<int>(rc2.y) + title_x, 10);
  clr.DrawText(comparison_text(bubble_frame, bubble->comparison_count()),
               title_x, static_cast<int>(rc2.y) + title_x + 12, 10);

  for (int i = 0; i < (int)std_frame.values.size(); ++i) {
    draw_one_sorting_bar(clr, rc1, std_frame.values, i);
    draw_one_sorting_bar(clr, rc2, bubble_frame.values, i);
  }
}

void sort::draw_one_sorting_bar(const raylib::Color &clr, raylib::Rectangle &rc,
                                const std::vector<int> &items, int i) {
  const int barHeight =
      static_cast<int>(static_cast<float>(items[i]) * bar_height_unit);
  clr.DrawRectangle(i * (bar_width + 1),
                    static_cast<int>(rc.y + rc.height) - barHeight,
                    bar_width, barHeight);
}
