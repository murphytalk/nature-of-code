
#pragma once

#include <app.hxx>
#include <raylib-cpp.hpp>
#include <noise.hxx>
#include <chrono>
#include <future>
#include <random>
#include <vector>

// Cloud rendering strategy (override via -DCLOUD_IMPL=<n>):
//   0 - baseline: column-major ImageDrawPixel in constructor
//   1 - row-major loop + direct pixel write in constructor
//   2 - progressive: generate a batch of rows per frame in update()
//   3 - background thread: build pixels via std::async, upload when ready
#ifndef CLOUD_IMPL
#define CLOUD_IMPL 2
#endif

class perlin_noise_cloud {
	Texture2D texture{};
	int width = 0;
	int height = 0;
	int seed = 0;
	float scale = 0.0f;
#if CLOUD_IMPL == 2
	noise::PerlinNoise<2> noise2D{0};
	Image image{};
	int next_row = 0;
	static constexpr int rows_per_frame = 16;
#elif CLOUD_IMPL == 3
	std::future<std::vector<Color>> pending_pixels;
	bool ready = false;
#endif
	static unsigned char to_byte(float f) {
		return static_cast<unsigned char>(std::floor(f));
	}

	bool is_done() const {
#if CLOUD_IMPL == 2
		return next_row >= height;
#elif CLOUD_IMPL == 3
		return ready;
#else
		return true;
#endif
	}

	void unload_resources() {
#if CLOUD_IMPL == 2
		if (image.data != nullptr) {
			UnloadImage(image);
			image.data = nullptr;
		}
		if (texture.id != 0) {
			UnloadTexture(texture);
			texture = Texture2D{};
		}
#elif CLOUD_IMPL == 3
		if (ready) {
			UnloadTexture(texture);
			texture = Texture2D{};
			ready = false;
		}
#else
		if (texture.id != 0) {
			UnloadTexture(texture);
			texture = Texture2D{};
		}
#endif
	}

	void start() {
		unload_resources();
#if CLOUD_IMPL == 2
		noise2D = noise::PerlinNoise<2>(seed);
		next_row = 0;
		image = GenImageColor(width, height, RAYWHITE);
		texture = LoadTextureFromImage(image);
#elif CLOUD_IMPL == 3
		const int w = width;
		const int h = height;
		const int s = seed;
		const float sc = scale;
		// Compute purely on the CPU in a worker thread; keep all raylib/GL calls on the main thread.
		pending_pixels = std::async(std::launch::async, [w, h, s, sc]() {
			noise::PerlinNoise<2> noise2D(s);
			std::vector<Color> pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
			for (int y = 0; y < h; ++y) {
				const float ny = y * sc;
				Color* row = pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(w);
				for (int x = 0; x < w; ++x) {
					const float n = noise::fbm(noise2D, x * sc, ny); // 0..1
					const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
					row[x] = Color{ level, level, level, 255 };
				}
			}
			return pixels;
		});
#else
		noise::PerlinNoise<2> noise2D(seed);

		// Build the picture once on the CPU.
		Image image = GenImageColor(width, height, WHITE);
#if CLOUD_IMPL == 0
		for (int x = 0; x < width; ++x) {
			for (int y = 0; y < height; ++y) {
				const float n = noise::fbm(noise2D, x * scale, y * scale); // 0..1
				const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
				ImageDrawPixel(&image, x, y, Color{ level, level, level, 255 });
			}
		}
#elif CLOUD_IMPL == 1
		// Row-major walk matches Image's memory layout and avoids ImageDrawPixel overhead.
		auto* pixels = static_cast<Color*>(image.data);
		for (int y = 0; y < height; ++y) {
			const float ny = y * scale;
			Color* row = pixels + y * width;
			for (int x = 0; x < width; ++x) {
				const float n = noise::fbm(noise2D, x * scale, ny); // 0..1
				const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
				row[x] = Color{ level, level, level, 255 };
			}
		}
#else
#error "Unsupported CLOUD_IMPL value"
#endif

		// Upload it to the GPU, then draw it as one texture each frame.
		texture = LoadTextureFromImage(image);
		UnloadImage(image);
#endif
	}

public:
	perlin_noise_cloud(int w, int h, int seed_in, float scale_in)
		: width(w), height(h), seed(seed_in), scale(scale_in) {
		start();
	}

	void update(raylib::Window&, int, int) {
		if (is_done()) {
			if (IsKeyPressed(KEY_SPACE)) {
				static std::mt19937 rng{std::random_device{}()};
				seed = static_cast<int>(rng());
				start();
			}
			return;
		}
#if CLOUD_IMPL == 2
		const int end_row = std::min(next_row + rows_per_frame, height);
		auto* pixels = static_cast<Color*>(image.data);
		for (int y = next_row; y < end_row; ++y) {
			const float ny = y * scale;
			Color* row = pixels + y * width;
			for (int x = 0; x < width; ++x) {
				const float n = noise::fbm(noise2D, x * scale, ny); // 0..1
				const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
				row[x] = Color{ level, level, level, 255 };
			}
		}
		UpdateTexture(texture, image.data);
		next_row = end_row;

		if (next_row >= height) {
			UnloadImage(image);
			image.data = nullptr;
		}
#elif CLOUD_IMPL == 3
		if (pending_pixels.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
			std::vector<Color> pixels = pending_pixels.get();
			Image image{};
			image.data = pixels.data();
			image.width = width;
			image.height = height;
			image.mipmaps = 1;
			image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
			texture = LoadTextureFromImage(image);
			ready = true;
		}
#endif
	}

	void draw(raylib::Window&, int w, int h) {
#if CLOUD_IMPL == 3
		if (!ready) {
			ClearBackground(RAYWHITE);
			constexpr char msg[] = "Generating cloud...";
			constexpr int font_size = 24;
			const int text_w = MeasureText(msg, font_size);
			DrawText(msg, (w - text_w) / 2, (h - font_size) / 2, font_size, DARKGRAY);
			return;
		}
#endif
		ClearBackground(BLACK);
		DrawTexture(texture, 0, 0, WHITE);
		if (is_done()) {
			constexpr char hint[] = "Press space to draw with random seed";
			constexpr int hint_font_size = 20;
			const int hint_w = MeasureText(hint, hint_font_size);
			DrawText(hint, (w - hint_w) / 2, h - hint_font_size - 10, hint_font_size, RED);
		}
	}

	~perlin_noise_cloud() {
		unload_resources();
	}
};
