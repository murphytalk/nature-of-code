#pragma once

#include <app.hxx>

// Registry of the apps provided by the nc binary.
//
// Declared as a function rather than `extern FuncMap apps;` because apps.cxx's
// map copies `walker_def` (defined in app_def.cxx) and dynamic initialization
// order across TUs is unspecified ([basic.start.dynamic]): the old
// namespace-scope global could be constructed before walker_def was, copying
// a still-zero-filled std::string and crashing with SIGSEGV before main()
// ever ran (observed in the menu binary; the same hazard lived here).
//
// The function-local static in apps.cxx defers construction to first use --
// always from main(), after every TU's globals are up -- and is thread-safe
// on first call (C++11 "magic statics"). This is the Meyer's singleton
// (Scott Meyers, Effective C++ Item 4), the standard remedy for the static
// initialization order fiasco; see the "Static initialization order fiasco"
// entry in the C++ FAQ (isocpp.org/wiki/faq/ctors#static-init-order).
namespace nc {

const FuncMap &apps();

} // namespace nc
