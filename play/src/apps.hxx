#pragma once

#include "app.hxx"

// Registry of the apps provided by the play binary.
// Why this is a Meyer's singleton and not a plain namespace-scope global:
// see the full rationale in nature-of-code/src/apps.hxx (same pattern,
// same hazard).
namespace play {

const FuncMap &apps();

} // namespace play
