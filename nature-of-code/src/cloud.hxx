
#pragma once

#include <app.hxx>
#include <raylib-cpp.hpp>
#include <noise.hxx>
#include <algorithm>
#include <cmath>
#include <random>

// Progressive cloud: rows_per_frame noise rows are computed and uploaded per
// frame, so the window stays responsive while the picture builds up.
// (Earlier strategy variants - column-major baseline, row-major, background
// thread - were tried and removed; see the git history for the comparison.)
class perlin_noise_cloud {
	noise::PerlinNoise<2> noise2D{0};
	raylib::Image image{}; // CPU-side pixel buffer, freed by its destructor
	raylib::Texture texture{}; // GPU copy drawn each frame
	int width = 0;
	int height = 0;
	int seed = 0;
	float scale = 0.0f;
	int next_row = 0;
	static constexpr int rows_per_frame = 16;

	static unsigned char to_byte(float f) {
		return static_cast<unsigned char>(std::floor(f));
	}

	bool is_done() const { return next_row >= height; }

	void restart(int new_seed) {
		seed = new_seed;
		noise2D = noise::PerlinNoise<2>(seed);
		next_row = 0;
		// The RAII wrappers unload the previous CPU/GPU buffers on assignment.
		image = raylib::Image(width, height, RAYWHITE);
		texture = raylib::Texture(image);
	}

public:
	perlin_noise_cloud(int w, int h, int seed_in, float scale_in)
		: width(w), height(h), seed(seed_in), scale(scale_in) {
		restart(seed);
	}

	// Rule of zero: raylib::Image/raylib::Texture unload their buffers in
	// their own destructors and are non-copyable, so no destructor, no
	// hand-written Unload*, no copy-operation bookkeeping here.

	void update(raylib::Window&, int, int) {
		if (is_done()) {
			if (IsKeyPressed(KEY_SPACE)) {
				static std::mt19937 rng{std::random_device{}()};
				restart(static_cast<int>(rng()));
			}
			return;
		}
		const int end_row = std::min(next_row + rows_per_frame, height);
		auto* pixels = static_cast<Color*>(image.data);
		for (int y = next_row; y < end_row; ++y) {
			const float ny = static_cast<float>(y) * scale;
			Color* row = pixels + y * width;
			for (int x = 0; x < width; ++x) {
				const float n = noise::fbm(noise2D, static_cast<float>(x) * scale, ny); // 0..1
				const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
				row[x] = Color{ level, level, level, 255 };
			}
		}
		texture.Update(image.data);
		next_row = end_row;
	}

	void draw(raylib::Window&, int w, int h) {
		ClearBackground(BLACK);
		DrawTexture(texture, 0, 0, WHITE);
		if (is_done()) {
			constexpr char hint[] = "Press space to draw with random seed";
			constexpr int hint_font_size = 20;
			const int hint_w = MeasureText(hint, hint_font_size);
			DrawText(hint, (w - hint_w) / 2, h - hint_font_size - 10, hint_font_size, RED);
		}
	}
};
