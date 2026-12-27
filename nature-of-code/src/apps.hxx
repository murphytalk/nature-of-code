#pragma once

#include <app.hxx>

// Registry of the apps provided by the nc binary.
//
// A function-local static (a Meyer's singleton) instead of a namespace-scope
// global: it is built on first use from main(), after every TU's dynamic
// initializers, so the AppNameArgs objects in app_def.cxx are guaranteed to
// be fully constructed before the map copies them. Invariant: never call
// this before main().
namespace nc {

const FuncMap &apps();

} // namespace nc
