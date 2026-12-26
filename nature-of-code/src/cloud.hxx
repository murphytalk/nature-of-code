
#pragma once

#include <app.hxx>
#include <raylib-cpp.hpp>
#include <noise.hxx>

class perlin_noise_cloud {
	Texture2D texture;
	inline unsigned char to_byte(float f) {
		return static_cast<unsigned char>(floor(f));
	}
public:
	perlin_noise_cloud(int w, int h, int seed, float scale){
		noise::PerlinNoise<2> noise2D(seed);

		// Build the picture once on the CPU.
		Image image = GenImageColor(w, h, WHITE);
		for (int x = 0; x < w; ++x) {
			for (int y = 0; y < h; ++y) {
				const float n = noise2D.noise(x * scale, y * scale); // 0..1
				// Inverted: n = 1 is black, n = 0 is white.
				//const auto level = static_cast<unsigned char>((1.0f - n) * 255.0f);
				const auto level = to_byte(noise::map(n, 0.0f, 1.0f, 255.0f, 0.0f));
				ImageDrawPixel(&image, x, y, Color{ level, level, level, 255 });
			}
		}

		// Upload it to the GPU, then draw it as one texture each frame.
		texture = LoadTextureFromImage(image);
		UnloadImage(image);
	}

	void update(raylib::Window&, int w, int h) {
		// Nothing to do: the cloud is static once drawn.
	}

	void draw(raylib::Window&, int w, int h) {
		ClearBackground(BLACK);
		DrawTexture(texture, 0, 0, WHITE);
	}
	~perlin_noise_cloud() {
		UnloadTexture(texture);
	}
};
