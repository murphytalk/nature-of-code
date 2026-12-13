#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "apps.hxx"

#include <array>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

namespace {

constexpr int screen_width = 800;
constexpr int screen_height = 450;
constexpr int input_size = 64;

enum class Screen { Main, PlayApps, PlayArgs };

using Input = std::array<char, input_size>;

std::filesystem::path executable_dir(const char *argv0) {
    std::error_code ec;
    std::filesystem::path self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (ec) self = std::filesystem::absolute(argv0);
    return self.parent_path();
}

bool run_play(const std::filesystem::path &play, const std::string &app, const std::vector<std::string> &args) {
    std::vector<std::string> storage{play.string(), "-a", app};
    storage.insert(storage.end(), args.begin(), args.end());

    std::vector<char *> argv;
    for (std::string &s : storage) argv.push_back(s.data());
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) return false;
    if (pid == 0) {
        execv(argv[0], argv.data());
        _exit(127);
    }

    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

} // namespace

int main(int, char **argv) {
    const std::filesystem::path play = executable_dir(argv[0]) / "play";

    InitWindow(screen_width, screen_height, "Menu");
    SetTargetFPS(60);

    Screen screen = Screen::Main;
    std::string selected;
    std::vector<Arg> arg_defs;
    std::vector<Input> inputs;
    int editing = -1;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (screen) {
        case Screen::Main: {
            if (GuiButton(Rectangle{250, 150, 300, 60}, "Nature Of Code")) {
                // not implemented yet
            }
            if (GuiButton(Rectangle{250, 240, 300, 60}, "Play")) screen = Screen::PlayApps;
        } break;

        case Screen::PlayApps: {
            if (GuiButton(Rectangle{20, 20, 100, 40}, "Back")) screen = Screen::Main;

            float y = 80;
            for (const auto &[name, def] : apps) {
                if (GuiButton(Rectangle{40, y, 300, 40}, name.c_str())) {
                    selected = name;
                    arg_defs = def.arg_names;
                    inputs.assign(arg_defs.size(), Input{});
                    for (size_t i = 0; i < arg_defs.size(); ++i) {
                        std::snprintf(inputs[i].data(), input_size, "%s", arg_defs[i].second.c_str());
                    }
                    editing = -1;
                    screen = Screen::PlayArgs;
                }
                y += 50;
            }
        } break;

        case Screen::PlayArgs: {
            GuiLabel(Rectangle{40, 20, 400, 40}, selected.c_str());

            float y = 80;
            for (size_t i = 0; i < arg_defs.size(); ++i) {
                GuiLabel(Rectangle{40, y, 250, 40}, arg_defs[i].first.c_str());
                const bool edit = (editing == (int)i);
                if (GuiTextBox(Rectangle{300, y, 300, 40}, inputs[i].data(), input_size, edit)) {
                    editing = edit ? -1 : (int)i;
                }
                y += 50;
            }

            if (GuiButton(Rectangle{40, 380, 120, 40}, "Back")) {
                editing = -1;
                screen = Screen::PlayApps;
            }
            if (GuiButton(Rectangle{180, 380, 120, 40}, "Run")) {
                editing = -1;
                std::vector<std::string> args;
                for (const Input &in : inputs) args.emplace_back(in.data());
                run_play(play, selected, args);
            }
        } break;
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
