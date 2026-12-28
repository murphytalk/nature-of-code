#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "nature-of-code/src/app_def.hxx"
#include "play/src/app_def.hxx"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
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

// Buttons are numbered 1-9 in order and 0 for the tenth; the digit is
// prefixed to the visible label so the hotkey is discoverable.
std::string numbered_label(int one_based, const std::string &name) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "[%d] %s", one_based == 10 ? 0 : one_based, name.c_str());
    return buf;
}

// Returns 1..10 when a digit key was pressed this frame (main row or keypad),
// else 0. 1 addresses the first visible button, 0 the tenth.
int number_key_pressed() {
    constexpr KeyboardKey digits[20] = {
        KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE,
        KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE, KEY_ZERO,
        KEY_KP_1, KEY_KP_2, KEY_KP_3, KEY_KP_4, KEY_KP_5,
        KEY_KP_6, KEY_KP_7, KEY_KP_8, KEY_KP_9, KEY_KP_0};
    for (int i = 0; i < 10; ++i) {
        if (IsKeyPressed(digits[i]) || IsKeyPressed(digits[10 + i])) return i + 1;
    }
    return 0;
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

// A launched app process, polled without blocking so the menu can report
// "running" and "exited with error" instead of losing all feedback.
struct ChildApp {
#ifdef _WIN32
    void *process = nullptr; // HANDLE
#else
    int pid = -1;
#endif
    std::string app;

    bool valid() const {
#ifdef _WIN32
        return process != nullptr;
#else
        return pid > 0;
#endif
    }

    // True while the child is still alive; once false, exit_code() is valid.
    bool poll() {
#ifdef _WIN32
        if (WaitForSingleObject(process, 0) != WAIT_OBJECT_0)
            return true; // still running
        DWORD code = 0;
        GetExitCodeProcess(process, &code);
        CloseHandle(process);
        process = nullptr;
        exit_code = static_cast<int>(code);
        return false;
#else
        int status = 0;
        const pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == 0)
            return true; // still running
        if (r < 0) {
            // Not our child anymore (should not happen without SIG_IGN);
            // treat as a failed exit rather than hanging forever.
            pid = -1;
            exit_code = -1;
            return false;
        }
        exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        pid = -1;
        return false;
#endif
    }

    int exit_code = 0;
};

// Spawns the app without waiting for it (waiting froze the menu's message
// loop; Windows showed "not responding"). Returns a ChildApp on success,
// or an invalid one when the binary is missing or the spawn fails.
ChildApp run_app(const std::filesystem::path &exe, const std::string &app, const std::vector<std::string> &args) {
    ChildApp child;
    child.app = app;
    if (!std::filesystem::exists(exe)) {
        return child;
    }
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
        return child;
    }
    // Keep hProcess for the exit poll; close the thread handle only.
    CloseHandle(pi.hThread);
    child.process = pi.hProcess;
    return child;
#else
    std::vector<std::string> storage{exe.string(), "-a", app};
    storage.insert(storage.end(), args.begin(), args.end());

    std::vector<char *> argv;
    for (std::string &s : storage) argv.push_back(s.data());
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) return child;
    if (pid == 0) {
        execv(argv[0], argv.data());
        _exit(127);
    }
    // No SIGCHLD SIG_IGN here: it would auto-reap and break waitpid(WNOHANG).
    // The menu polls each frame; if the menu quits first the child is
    // reparented to init and reaped there.
    child.pid = pid;
    return child;
#endif
}

} // namespace

// Registry: binary -> the apps it provides. An app registers here when its
// app_def.cxx is linked into the menu target (see menu/CMakeLists.txt).
//
// A function-local static (a Meyer's singleton) instead of a namespace-scope
// global: dynamic initialization order across TUs is unspecified, and this
// map copies play::sort_def / nc::walker_def from other TUs' app_def.cxx.
// First use from main() guarantees those are fully constructed. Invariant:
// never call this before main().
static const std::map<std::string, std::vector<AppNameArgs>> &apps() {
    static const std::map<std::string, std::vector<AppNameArgs>> inst = {
        {"play", play::play_apps},
        {"nc", nc::nc_apps},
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
    // Index into arg_defs: which text box is being edited
    int focus = 0;
    // PlayApps pagination: buttons are numbered 1-9/0 per page
    int apps_page = 0;
    // Shown for ~2s as the red hint when a launch fails (e.g. binary missing)
    std::string run_error;
    int error_frames = 0;
    // The app spawned most recently; polled each frame for exit feedback.
    ChildApp running_child;
    bool quit = false;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        switch (screen) {
        case Screen::Main: {
            const int pick = number_key_pressed();
            if (GuiButton(Rectangle{250, 150, 300, 60}, numbered_label(1, "Nature Of Code").c_str()) ||
                pick == 1) {
                current_binary = "nc";
                apps_page = 0;
                screen = Screen::PlayApps;
            }
            if (GuiButton(Rectangle{250, 240, 300, 60}, numbered_label(2, "Play").c_str()) || pick == 2) {
                current_binary = "play";
                apps_page = 0;
                screen = Screen::PlayApps;
            }

            draw_hint("1/2:select      Space:quit");
            if (IsKeyPressed(KEY_SPACE)) quit = true;
        } break;

        case Screen::PlayApps: {
            const std::vector<AppNameArgs> &list = apps().at(current_binary);
            constexpr int per_page = 10; // digits 1-9/0 address one page
            const int count = static_cast<int>(list.size());
            const int pages = std::max(1, (count + per_page - 1) / per_page);
            apps_page = std::min(apps_page, pages - 1);
            if (IsKeyPressed(KEY_PAGE_UP)) apps_page = std::max(0, apps_page - 1);
            if (IsKeyPressed(KEY_PAGE_DOWN)) apps_page = std::min(pages - 1, apps_page + 1);

            const int page_start = apps_page * per_page;
            const int page_count = std::min(per_page, count - page_start);

            // A full page must fit between the title row and the bottom hint;
            // ten rows at the default 50px step would not, so shrink the row
            // height when the page is too tall (hint text starts at ~430).
            constexpr float top = 80.0f;
            constexpr float hint_top = 424.0f;
            constexpr float gap = 10.0f;
            float h = 40.0f;
            if (static_cast<float>(page_count) * (h + gap) - gap > hint_top - top) {
                h = (hint_top - top + gap) / static_cast<float>(page_count) - gap;
            }

            const int pick = number_key_pressed();
            float y = top;
            for (int i = 0; i < page_count; ++i) {
                const AppNameArgs &def = list[page_start + i];
                // digit hotkey addresses the visible page: key 1 -> first row,
                // key 0 -> tenth row
                const bool hotkey = (pick != 0 && pick - 1 == i);
                if (GuiButton(Rectangle{40, y, 300, h}, numbered_label(i + 1, def.name).c_str()) || hotkey) {
                    selected = def.name;
                    arg_defs = def.arg_names;
                    inputs.assign(arg_defs.size(), Input{});
                    for (size_t a = 0; a < arg_defs.size(); ++a) {
                        std::snprintf(inputs[a].data(), input_size, "%s", arg_defs[a].second.c_str());
                    }
                    focus = 0;
                    if (!inputs.empty()) textBoxCursorIndex = (int)std::strlen(inputs[0].data());
                    screen = Screen::PlayArgs;
                }
                y += h + gap;
            }

            if (pages > 1) {
                draw_hint("1-9/0:select      PgUp/PgDn:page      Space:return");
            } else {
                draw_hint("1-9/0:select      Space:return");
            }
            if (IsKeyPressed(KEY_SPACE)) screen = Screen::Main;
        } break;

        case Screen::PlayArgs: {
            const int run_index = static_cast<int>(arg_defs.size());

			if (run_index == 0) {
				std::vector<std::string> args;
				ChildApp child = run_app(executable_path(exe_dir, current_binary), selected, args);
				if (!child.valid()) {
					run_error = "Cannot run '" + current_binary + "': build it first";
					error_frames = 120;
				} else {
					running_child = std::move(child);
				}
				screen = Screen::PlayApps;
				break;
			}

            const bool control_down = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

            if (control_down && IsKeyDown(KEY_BACKSPACE)) screen = Screen::Main;

            if (IsKeyPressed(KEY_TAB) && run_index > 0) {
                focus = (focus + 1) % run_index;
                textBoxCursorIndex = static_cast<int>(std::strlen(inputs[focus].data()));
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

            if (control_down && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) {
                if (running_child.valid()) {
                    // The previous app is still up; spawning again would open
                    // duplicate windows.
                    run_error = "'" + running_child.app + "' is already running";
                    error_frames = 120;
                } else {
                    std::vector<std::string> args;
                    for (const Input &in : inputs) args.emplace_back(in.data());
                    ChildApp child = run_app(executable_path(exe_dir, current_binary), selected, args);
                    if (!child.valid()) {
                        run_error = "Cannot run '" + current_binary + "': build it first";
                        error_frames = 120;
                    } else {
                        running_child = std::move(child);
                    }
                }
            }

            if (running_child.valid() && !running_child.poll()) {
                // The app exited while we were watching: report failures
                // (like the exit-2 argument errors from the CLI rework).
                if (running_child.exit_code != 0) {
                    run_error = "'" + running_child.app + "' exited with error (code " +
                                std::to_string(running_child.exit_code) + ")";
                    error_frames = 120;
                }
                running_child = ChildApp{};
            }

            if (error_frames > 0) {
                draw_hint(run_error.c_str());
                --error_frames;
            } else if (running_child.valid()) {
                draw_hint("running...close the app window to return");
            } else {
                draw_hint("Ctrl+Enter:Run      Ctrl+Backspace:Return");
            }
        } break;
        }

        EndDrawing();
        if (quit) break;
    }

    CloseWindow();
    return 0;
}
