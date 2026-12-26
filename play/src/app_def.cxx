#include "app_def.hxx"

namespace play {
	AppNameArgs sort_def = {
			"sort",
			{
				Arg("screen width", "1024"), Arg("screen height", "768"),
				Arg("bar width", "2"), Arg("replay seconds", "5")
			}
	};

	std::vector<AppNameArgs> play_apps{
		sort_def
	};
} // namespace play
