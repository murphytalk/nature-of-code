#pragma once
#include "app.hxx"

// Everything the play binary exports lives in namespace play, so a consumer
// that includes several projects' app_def.hxx (the menu) never collides.
namespace play {

	// metadata only (no entry point), so the menu can link this without raylib code
	extern AppNameArgs sort_def;
	extern std::vector<AppNameArgs> play_apps;

} // namespace play
