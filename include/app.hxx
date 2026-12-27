#pragma once
#include "CLI/CLI.hpp"
#include <Color.hpp>
#include <Window.hpp>
#include <concepts>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <raylib.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <class App, typename... Args>
void myraylib(int width, int height, const char *title, const int fps,
              unsigned int flags,
              // App constructor parameters
              Args &&...args) {
  /* On Linux if we do not hide window first and then clear the hidden flag
   * after initialization the window won't display. Possible reasons:
   *  - Initialization Timing
   *  - Compositor Interaction
   *  - GLFW Behavior
   */
#ifdef __linux__
  flags |= FLAG_WINDOW_HIDDEN;
#endif
  raylib::Window window(width, height, title, flags);
#ifdef __linux__
  ClearWindowState(FLAG_WINDOW_HIDDEN);
#endif
  auto app = std::make_unique<App>(std::forward<Args>(args)...);

  SetTargetFPS(fps);
  while (!window.ShouldClose()) {
    // Update
    //----------------------------------------------------------------------------------
    // Update your variables here
    //----------------------------------------------------------------------------------
    app->update(window, width, height);
    // update() may have closed the window, don't draw on a closed context
    if (window.ShouldClose())
      break;

    // Draw
    //----------------------------------------------------------------------------------
    BeginDrawing();
    app->draw(window, width, height);
    EndDrawing();
    //----------------------------------------------------------------------------------
  }
}
// Default fps (60) and flags (0u) overload.
// std::constructible_from<App, Args...> constrains this overload so it is only
// selected when `args...` can actually construct `App`. Without it, callers
// passing literal `60, 0` for (fps, flags) would match the forwarding pack
// `Args&&...` better than the primary overload's `unsigned int flags` (since
// `0` is `int`, requiring a conversion), hijacking the call into the wrong
// overload and causing infinite recursion or a constructor mismatch.
template <class App, typename... Args>
  requires std::constructible_from<App, Args...>
inline void myraylib(int width, int height, const char *title,
              // App constructor parameters
              Args &&...args) {
  myraylib<App>(width, height, title, 60, 0u, std::forward<Args>(args)...);
}
 
// Readable type name for error messages; typeid().name() is mangled ("i").
template <typename T> const char *type_label() {
  if constexpr (std::is_integral_v<T>) {
    return std::is_signed_v<T> ? "integer" : "unsigned integer";
  } else if constexpr (std::is_floating_point_v<T>) {
    return "number";
  } else {
    return "value";
  }
}

template <typename T> T from_string(const std::string &str) {
  std::istringstream iss(str);
  // value{}: an empty string (e.g. a cleared text box) must not yield an
  // uninitialized read; the stream checks turn a failed parse -- or input
  // with trailing junk such as "12abc" -- into an error instead of silently
  // returning whatever the extraction left behind.
  T value{};
  if (!(iss >> value) || !(iss >> std::ws).eof()) {
    throw std::invalid_argument("cannot parse '" + str + "' as " +
                                type_label<T>());
  }
  return value;
}

using FuncType = std::function<void(const std::vector<std::string> &)>;
using Arg = std::pair<std::string, std::string>; // name, default value
struct AppNameArgs {
  const std::string name;
  const std::vector<Arg> arg_names;

  // by-value + move: sinks for both lvalues and temporaries
  AppNameArgs(std::string n, std::vector<Arg> args)
      : name(std::move(n)), arg_names(std::move(args)) {}
};

struct AppDef : AppNameArgs {
  const FuncType func;

  // full form: reuse an AppNameArgs object + attach the entry point
  AppDef(AppNameArgs a, FuncType f)
      : AppNameArgs(std::move(a)), func(std::move(f)) {}

  // convenience: inline metadata, no separate AppNameArgs object needed
  AppDef(std::string n, std::vector<Arg> args, FuncType f)
      : AppDef(AppNameArgs(std::move(n), std::move(args)), std::move(f)) {}

  std::string help() const {
    std::string text;
    for (const Arg &arg : arg_names) {
      if (!text.empty())
        text += ' ';
      text += "<" + arg.first + ">";
    }
    return text;
  }
};

using FuncMap = std::map<std::string, AppDef>;

inline void print_app_help(const std::string &name, const std::string &help) {
  // Usage goes to stderr: it is the answer to a mistake, not the app's
  // output, and callers exit non-zero after printing it.
  std::cerr << "-a " << name << " " << help << std::endl;
}

// Runs the app registered under `name`. Failures surface as
// std::invalid_argument so callers (main, tests) decide how to report and
// exit; the app functions themselves throw the same type when an argument
// does not parse (from_string).
inline void callFunctionByName(const FuncMap &functionMap,
                               const std::string &name,
                               const std::vector<std::string> &args) {
  const auto it = functionMap.find(name);
  if (it == functionMap.end()) {
    std::string available;
    for (const auto &a : functionMap) {
      if (!available.empty())
        available += ' ';
      available += a.first;
    }
    throw std::invalid_argument("unknown app '" + name +
                                "'. Available apps: " + available);
  }
  if (it->second.arg_names.size() != args.size()) {
    // A count mismatch used to print usage on stdout and exit 0.
    print_app_help(name, it->second.help());
    throw std::invalid_argument("app '" + name + "' expects " +
                                std::to_string(it->second.arg_names.size()) +
                                " argument(s), got " +
                                std::to_string(args.size()));
  }
  it->second.func(args);
}

inline const std::pair<std::string, std::vector<std::string>>
parse_cmd_line_args(const char *title, int argc, char **argv,
                    const FuncMap &functionMap) {
  CLI::App app{title};
  argv = app.ensure_utf8(argv);

  std::string app_name;
  bool list = false;
  auto list_flag = app.add_flag("-l", list, "list all apps");
  auto app_opt = app.add_option("-a", app_name, "app to run");
  std::vector<std::string> app_args;
  app.add_option("args", app_args, "arguments for specified app");

  list_flag->excludes(app_opt);
  app_opt->excludes(list_flag);

  try {
    app.parse(argc, argv);
  } catch (const CLI::ParseError &e) {
    exit(app.exit(e));
  }
  if (list) {
    for (auto const &a : functionMap) {
      print_app_help(a.first, a.second.help());
    }
    exit(0);
  }
  return std::make_pair(app_name, app_args);
}
