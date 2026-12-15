#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "nature-of-code/src/app_def.hxx"
#include "play/src/app_def.hxx"

#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

constexpr int screen_width = 800;
constexpr int screen_height = 450;
constexpr int input_size = 64;

enum class Screen { Main, PlayApps, PlayArgs };

using Input = std::array<char, input_size>;

// Exit swaps the foreground/background the other buttons use while idle, and turns
// red once hovered or pressed
constexpr int exit_props[] = {
    BORDER_COLOR_NORMAL,  BASE_COLOR_NORMAL,  TEXT_COLOR_NORMAL,
    BORDER_COLOR_FOCUSED, BASE_COLOR_FOCUSED, TEXT_COLOR_FOCUSED,
    BORDER_COLOR_PRESSED, BASE_COLOR_PRESSED, TEXT_COLOR_PRESSED,
};
constexpr unsigned int exit_colors[] = {   // hovered, then pressed
    0x8f2b2bff, 0xd65c5cff, 0xffffffff,
    0x6e1f1fff, 0xa63a3aff, 0xffe6e6ff,
};
constexpr int exit_style_count = sizeof(exit_props) / sizeof(exit_props[0]);
constexpr int exit_hover_start = 3;   // exit_props[3..] are the hovered/pressed ones

bool exit_button(Rectangle bounds, const char *text) {
    const int idle_base = GuiGetStyle(BUTTON, BASE_COLOR_NORMAL);
    const int idle_text = GuiGetStyle(BUTTON, TEXT_COLOR_NORMAL);

    int saved[exit_style_count];
    for (int i = 0; i < exit_style_count; ++i) saved[i] = GuiGetStyle(BUTTON, exit_props[i]);

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, idle_text);
    GuiSetStyle(BUTTON, TEXT_COLOR_NORMAL, idle_base);
    for (int i = exit_hover_start; i < exit_style_count; ++i) {
        GuiSetStyle(BUTTON, exit_props[i], (int)exit_colors[i - exit_hover_start]);
    }

    const bool pressed = GuiButton(bounds, text);

    for (int i = 0; i < exit_style_count; ++i) GuiSetStyle(BUTTON, exit_props[i], saved[i]);
    return pressed;
}

#ifdef _WIN32
std::string quote_windows_argument(const std::string &argument) {
    std::string quoted{"\""};
    size_t backslashes = 0;

    for (const char character : argument) {
        if (character == '\\') {
            ++backslashes;
        } else {
            if (character == '"') quoted.append(backslashes * 2 + 1, '\\');
            else quoted.append(backslashes, '\\');
            quoted += character;
            backslashes = 0;
        }
    }

    quoted.append(backslashes * 2, '\\');
    quoted += '"';
    return quoted;
}
#endif

std::filesystem::path executable_dir(const char *argv0) {
#ifdef _WIN32
    char buf[MAX_PATH];
    const DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::filesystem::path self =
        (len > 0 && len < MAX_PATH) ? std::filesystem::path(buf, std::filesystem::path::auto_format)
                                    : std::filesystem::absolute(argv0);
#else
    std::error_code ec;
    std::filesystem::path self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (ec) self = std::filesystem::absolute(argv0);
#endif
    return self.parent_path();
}

bool run_app(const std::filesystem::path &exe, const std::string &app, const std::vector<std::string> &args) {
#ifdef _WIN32
    const std::string application = exe.string();
    std::string cmdline = quote_windows_argument(application) + " " +
                          quote_windows_argument("-a") + " " +
                          quote_windows_argument(app);
    for (const std::string &a : args) cmdline += " " + quote_windows_argument(a);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(application.c_str(), cmdline.data(), nullptr, nullptr, FALSE,
                        0, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return exit_code == 0;
#else
    std::vector<std::string> storage{exe.string(), "-a", app};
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
#endif
}

} // namespace

// Registry: binary -> the apps it provides. An app registers here when its
// app_def.cxx is linked into the menu target (see menu/CMakeLists.txt).
static const std::map<std::string, std::vector<AppNameArgs>> apps = {
    {"play", {sort_def}},
    {"nc", {walker_def}},
};

int main(int, char **argv) {
    const std::filesystem::path exe_dir = executable_dir(argv[0]);
#ifdef _WIN32
    const std::map<std::string, std::filesystem::path> binaries = {
        {"play", exe_dir / "play.exe"},
        {"nc", exe_dir / "nc.exe"},
    };
#else
    const std::map<std::string, std::filesystem::path> binaries = {
        {"play", exe_dir / "play"},
        {"nc", exe_dir / "nc"},
    };
#endif

    InitWindow(screen_width, screen_height, "Menu");
    SetTargetFPS(60);

    Screen screen = Screen::Main;
    // binary whose apps are listed on the PlayApps screen ("nc" or "play")
    std::string current_binary;
    std::string selected;
    std::vector<Arg> arg_defs;
    std::vector<Input> inputs;
    // Index into arg_defs, or arg_defs.size() when the Run button is focused
    int focus = 0;
    bool quit = false;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (screen) {
        case Screen::Main: {
            if (GuiButton(Rectangle{250, 150, 300, 60}, "Nature Of Code")) {
                current_binary = "nc";
                screen = Screen::PlayApps;
            }
            if (GuiButton(Rectangle{250, 240, 300, 60}, "Play")) {
                current_binary = "play";
                screen = Screen::PlayApps;
            }

            if (exit_button(Rectangle{250, 345, 300, 45}, "Exit")) quit = true;
        } break;

        case Screen::PlayApps: {
            if (GuiButton(Rectangle{20, 20, 100, 40}, "Back")) screen = Screen::Main;

            float y = 80;
            for (const AppNameArgs &def : apps.at(current_binary)) {
                if (GuiButton(Rectangle{40, y, 300, 40}, def.name.c_str())) {
                    selected = def.name;
                    arg_defs = def.arg_names;
                    inputs.assign(arg_defs.size(), Input{});
                    for (size_t i = 0; i < arg_defs.size(); ++i) {
                        std::snprintf(inputs[i].data(), input_size, "%s", arg_defs[i].second.c_str());
                    }
                    focus = 0;
                    if (!inputs.empty()) textBoxCursorIndex = (int)std::strlen(inputs[0].data());
                    screen = Screen::PlayArgs;
                }
                y += 50;
            }
        } break;

        case Screen::PlayArgs: {
            const int run_index = (int)arg_defs.size();

            if (IsKeyPressed(KEY_TAB)) {
                focus = (focus + 1) % (run_index + 1);
                if (focus < run_index) textBoxCursorIndex = (int)std::strlen(inputs[focus].data());
            }

            GuiLabel(Rectangle{40, 20, 400, 40}, selected.c_str());

            float y = 80;
            for (int i = 0; i < run_index; ++i) {
                GuiLabel(Rectangle{40, y, 250, 40}, arg_defs[i].first.c_str());
                const bool edit = (focus == i);
                if (GuiTextBox(Rectangle{300, y, 300, 40}, inputs[i].data(), input_size, edit) && !edit) {
                    focus = i;
                }
                y += 50;
            }

            if (GuiButton(Rectangle{40, 380, 120, 40}, "Back")) screen = Screen::PlayApps;

            const bool run_focused = (focus == run_index);
            if (run_focused) GuiSetState(STATE_FOCUSED);
            const bool run_clicked = GuiButton(Rectangle{180, 380, 120, 40}, "Run");
            GuiSetState(STATE_NORMAL);

            if (run_clicked || (run_focused && IsKeyPressed(KEY_ENTER))) {
                std::vector<std::string> args;
                for (const Input &in : inputs) args.emplace_back(in.data());
                run_app(binaries.at(current_binary), selected, args);
            }
        } break;
        }

        EndDrawing();
        if (quit) break;
    }

    CloseWindow();
    return 0;
}
