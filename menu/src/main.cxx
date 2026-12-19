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
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define NOGDI
#define NOUSER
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

// Red hint at the bottom center: same red as sort's "Press q to quit",
// font size 10 to match the raygui button text (raygui default TEXT_SIZE).
void draw_hint(const char *text) {
    constexpr int font_size = 10;
    const int text_width = MeasureText(text, font_size);
    DrawText(text, (screen_width - text_width) / 2,
             screen_height - font_size - 10, font_size, RED);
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

// registry keys are executable base names; Windows wants the .exe suffix
std::filesystem::path executable_path(const std::filesystem::path &dir, const std::string &name) {
#ifdef _WIN32
    return dir / (name + ".exe");
#else
    return dir / name;
#endif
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
//
// Why a function-local static instead of a namespace-scope global:
// dynamic initialization order across translation units is unspecified
// (C++ standard, [basic.start.dynamic]). This TU's initializers run before
// play/src/app_def.cxx and nature-of-code/src/app_def.cxx construct
// sort_def/walker_def, so a namespace-scope `apps` map used to copy those
// objects while they were still zero-filled .bss memory -- copying a
// std::string whose internal pointer was 0x0 and crashing with SIGSEGV
// before main() even started (confirmed with gdb: the fault was inside
// __static_initialization_and_destruction_0, at menu/src/main.cxx:259).
//
// A function-local static is instead initialized on first control flow
// through the function, which can only happen from main(), after every
// TU's globals are up. First use is also thread-safe (C++11 "magic
// statics"). This is the classic remedy for the static initialization
// order fiasco, known as the Meyer's singleton (Scott Meyers, Effective
// C++ Item 4); the C++ FAQ prescribes exactly this pattern, see the
// "Static initialization order fiasco" entry at isocpp.org/wiki/faq.
//
// Callers get a const reference, so the registry is built exactly once
// and never copied.
static const std::map<std::string, std::vector<AppNameArgs>> &apps() {
    static const std::map<std::string, std::vector<AppNameArgs>> inst = {
        {"play", {sort_def}},
        {"nc", {walker_def}},
    };
    return inst;
}

int main(int, char **argv) {
    const std::filesystem::path exe_dir = executable_dir(argv[0]);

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

            draw_hint("Press space to quit");
            if (IsKeyPressed(KEY_SPACE)) quit = true;
        } break;

        case Screen::PlayApps: {
            float y = 80;
            for (const AppNameArgs &def : apps().at(current_binary)) {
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

            draw_hint("Press space to return");
            if (IsKeyPressed(KEY_SPACE)) screen = Screen::Main;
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

            // bottom row: Run flush-left with the argument labels, return hint
            // vertically centered on the same row
            constexpr int bottom_row_y = screen_height - 40;
            const bool run_focused = (focus == run_index);
            if (run_focused) GuiSetState(STATE_FOCUSED);
            const bool run_clicked = GuiButton(Rectangle{40, bottom_row_y, 120, 40}, "Run");
            GuiSetState(STATE_NORMAL);

            if (run_clicked || (run_focused && IsKeyPressed(KEY_ENTER))) {
                std::vector<std::string> args;
                for (const Input &in : inputs) args.emplace_back(in.data());
                run_app(executable_path(exe_dir, current_binary), selected, args);
            }

            // SPACE returns to the app list, but not while an argument text box
            // is being edited (space is part of the typed value there); TAB or a
            // click moves focus to Run, then SPACE works again -- and the hint
            // only shows when it works.
            const bool editing = (focus < run_index);
            if (!editing) {
                constexpr char return_hint[] = "Press space to return";
                constexpr int return_font_size = 10;
                const int return_text_width = MeasureText(return_hint, return_font_size);
                DrawText(return_hint, (screen_width - return_text_width) / 2,
                         bottom_row_y + (40 - return_font_size) / 2, return_font_size, RED);
                if (IsKeyPressed(KEY_SPACE)) screen = Screen::PlayApps;
            }
        } break;
        }

        EndDrawing();
        if (quit) break;
    }

    CloseWindow();
    return 0;
}
