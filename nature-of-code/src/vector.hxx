#pragma once

#include <app.hxx>
#include <raylib-cpp.hpp>

class move_to_mouse {
    raylib::Vector2 pos;
	const int radius = 20;
public:
    move_to_mouse(int w, int h) {
		// Place a circle in the middle of the screen.
		// Black border, light gray fill.
    }
    ~move_to_mouse() {
		// clean up any resources if needed
    }
    move_to_mouse(const move_to_mouse&) = delete;
    move_to_mouse& operator=(const move_to_mouse&) = delete;
    void update(raylib::Window&, int w, int h) {
		//capture mouse position as a Vector2
    }
    void draw(raylib::Window&, int, int) {
		// draw the circle at its current position
		// draw mouse as a dotted crosshair
    }
};
