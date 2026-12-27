#include "app_def.hxx"

namespace nc {
	AppNameArgs walker_def =
		{
			"PerlinWalker",
			{
				Arg("screen width", "1024"), Arg("screen height", "768"),
				Arg("seed", "123"),
				Arg("walker size", "50"),
				Arg("speed", "0.005")
			}
		};
	AppNameArgs cloud_def = {
		"PerlinCloud",
		{
				Arg("screen width", "1024"), Arg("screen height", "768"),
				Arg("seed", "40"),
				Arg("scale", "0.01")
		}
	};
	AppNameArgs move_to_mouse_def = {
		"MoveToMouse",
		{
				Arg("screen width", "1024"), Arg("screen height", "768"),
				Arg("accelerate scale", "0.2"),
				Arg("max speed", "5.0")
		}
	};

	std::vector<AppNameArgs> nc_apps{
		walker_def,
		cloud_def,
		move_to_mouse_def
	};
} // namespace nc
