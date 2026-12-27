#pragma once

#include <app.hxx>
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
#include <noise.hxx>

class perlin_noise_walker {
	int x, y;
	float tx, ty;
	float speed;
	int radius;
    noise::PerlinNoise<1> noise;
    // A second seeded instance for y: a single 1D instance sampled the same
    // sequence on both axes (ty was tx + 10000, and 10000 % 256 == 16 -- the
    // noise repeat period -- so y(t) was just x(t) shifted). The walk traced
    // one fixed curve instead of a 2D random walk.
    noise::PerlinNoise<1> noise_y;
    RenderTexture2D canvas;
public:
    perlin_noise_walker(int w, int h, int seed, int size, float speed_in)
        : tx(0), ty(0), speed(speed_in), noise(seed), noise_y(seed + 1),
          canvas(LoadRenderTexture(w, h)) {
		radius = size / 2;

        // Clear once into an offscreen render texture so the trail persists
        // across frames regardless of double/triple buffering.
        BeginTextureMode(canvas);
        ClearBackground(RAYWHITE);
        EndTextureMode();
    }
    ~perlin_noise_walker() {
        UnloadRenderTexture(canvas);
    }
    perlin_noise_walker(const perlin_noise_walker&) = delete;
    perlin_noise_walker& operator=(const perlin_noise_walker&) = delete;
    void update(raylib::Window&, int w, int h) {
        x = static_cast<int>(noise::map(noise.noise(tx), 0.0f, 1.0f, 0.0f,
                                        static_cast<float>(w)));
        y = static_cast<int>(noise::map(noise_y.noise(ty), 0.0f, 1.0f, 0.0f,
                                        static_cast<float>(h)));

		tx += speed;
		ty += speed;
    }
    void draw(raylib::Window&, int, int) {
        BeginTextureMode(canvas);
        DrawCircle(x, y, static_cast<float>(radius), LIGHTGRAY);
        DrawCircleLines(x, y, static_cast<float>(radius), BLACK);
        EndTextureMode();

        // OpenGL render textures are vertically flipped.
        const Rectangle src{0.0f, 0.0f, static_cast<float>(canvas.texture.width),
                            -static_cast<float>(canvas.texture.height)};
        DrawTextureRec(canvas.texture, src, {0.0f, 0.0f}, WHITE);
    }
};
