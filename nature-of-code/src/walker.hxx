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

class walker {
public:
    walker() {}
    ~walker() {}
    void update(raylib::Window&, int, int) {}
    void draw(raylib::Window& window, int screenWidth, int screenHeight) {
        raylib::Color foreground(0, 68, 130);
        raylib::Color background = RAYWHITE;

        window.ClearBackground(background);

        foreground.DrawRectangle(screenWidth / 2 - 128, screenHeight / 2 - 128, 256, 256);
        background.DrawRectangle(screenWidth / 2 - 112, screenHeight / 2 - 112, 224, 224);
        foreground.DrawText("raylib", screenWidth / 2 - 44, screenHeight / 2 + 24, 50);
        foreground.DrawText("cpp", screenWidth / 2 - 74, screenHeight / 2 + 54, 50);

        DrawText("this is NOT a texture!", 350, 370, 10, GRAY);
    }
};
