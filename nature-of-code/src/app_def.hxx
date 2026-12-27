#pragma once

#include <app.hxx>

// Everything the nc binary exports lives in namespace nc, mirroring play's
// namespace play: the menu includes both projects' app_def.hxx, and the
// namespaces keep the symbols collision-free.
namespace nc {

	// metadata only (no entry point), mirroring play/src/app_def.hxx
	extern AppNameArgs walker_def, cloud_def, move_to_mouse_def;
	extern std::vector<AppNameArgs> nc_apps;

} // namespace nc
