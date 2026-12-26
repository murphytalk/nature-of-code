#include "app_def.hxx"

namespace nc {

AppNameArgs walker_def{
	"PerlinWalker", 
	{
        Arg("screen width", "1024"), Arg("screen height", "768"),
		Arg("seed", "123"),
		Arg("walker size", "50"),
		Arg("speed", "0.005")
	}
};

} // namespace nc
