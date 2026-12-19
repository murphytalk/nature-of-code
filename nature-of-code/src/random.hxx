#include "Rectangle.hpp"
#include <raylib-cpp.hpp>
#include <vector>
#include <string>

class random {
public:
    random (int w, int h, const std::string& s);
    void update(raylib::Window &window, int screenWidth, int screenHeight);
    void draw(raylib::Window &window, int screenWidth, int screenHeight);
};