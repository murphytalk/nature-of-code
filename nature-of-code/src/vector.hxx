#pragma once

#include <app.hxx>
#include <raylib-cpp.hpp>

// nc::detail, not an anonymous namespace: this is a header, and an
// internal-linkage member type of an external-linkage class is an ODR
// hazard across translation units (-Wsubobject-linkage).
namespace nc::detail {
	class mover {
		raylib::Vector2 velocity;
		raylib::Vector2 acceleration;
		static const int radius = 20;
		static constexpr float dot_gap = 8.0f;
		float accelerate_scale;
		float max_speed;

		void check_edges(int w, int h){
			if (pos.x > static_cast<float>(w - radius)) {
				pos.x = static_cast<float>(w - radius);
			}
			else if (pos.x < radius) {
				pos.x = static_cast<float>(radius);
			}

			if (pos.y > static_cast<float>(h - radius)) {
				pos.y = static_cast<float>(h - radius);
			}
			else if (pos.y < radius) {
				pos.y = static_cast<float>(radius);
			}
		}
	public:
		raylib::Vector2 pos;
		mover(int w, int h, float acc_scale, float max_speed_in)
			: accelerate_scale(acc_scale), max_speed(max_speed_in),
			  pos(static_cast<float>(w) / 2.0f, static_cast<float>(h) / 2.0f) {
			velocity = raylib::Vector2(0.0f, 0.0f);
			acceleration = raylib::Vector2(-0.001f, 0.01f);
		}

		// dt in seconds from GetFrameTime(): acceleration is px/s^2 and
		// velocity px/s, so the motion is the same at any frame rate instead
		// of being hard-wired to the 60 FPS cap.
		void update(int w, int h, float dt) {
		    const raylib::Vector2 mouse = raylib::Mouse::GetPosition();
		    const raylib::Vector2 dir = mouse - pos;
			acceleration = dir.Normalize().Scale(accelerate_scale);
			velocity += acceleration * dt;
			if (velocity.Length() > max_speed) {
				velocity = velocity.Normalize().Scale(max_speed);
			}
			pos += velocity * dt;
			check_edges(w,h);
		}
	};
} // namespace nc::detail

class move_to_mouse {
	static const int radius = 20;
	static constexpr float dot_gap = 8.0f;
	nc::detail::mover m;
public:
    move_to_mouse(int w, int h, float acc_scale, float max_speed) : m(w, h, acc_scale, max_speed) {
		// Place a circle in the middle of the screen.
		// Black border, light gray fill (drawn in draw()).
		HideCursor(); // the dotted crosshair stands in for the OS cursor
    }
    ~move_to_mouse() = default;
    move_to_mouse(const move_to_mouse&) = delete;
    move_to_mouse& operator=(const move_to_mouse&) = delete;
    void update(raylib::Window&, int w, int h) {
		m.update(w, h, GetFrameTime());
    }
    void draw(raylib::Window&, int, int) {
		ClearBackground(RAYWHITE);
		// draw the circle at its current position
		DrawCircle(static_cast<int>(m.pos.x), static_cast<int>(m.pos.y),
                   static_cast<float>(radius), LIGHTGRAY);
		DrawCircleLines(static_cast<int>(m.pos.x), static_cast<int>(m.pos.y),
                        static_cast<float>(radius), BLACK);

		// draw mouse as a dotted crosshair
		const raylib::Vector2 mouse = raylib::Mouse::GetPosition();
		for (float d = -radius; d <= radius; d += dot_gap) {
			DrawRectangle(static_cast<int>(mouse.x + d), static_cast<int>(mouse.y), 2, 2, BLACK);
			DrawRectangle(static_cast<int>(mouse.x), static_cast<int>(mouse.y + d), 2, 2, BLACK);
		}
    }
};
