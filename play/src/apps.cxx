#include "apps.hxx"
#include "play.hxx"

FuncMap apps = {
    {"sort", AppDef {3, "<screen width> <screen height> <bar width>", 
        [](const std::vector<std::string>& args){
            const int w = from_string<int>(args[0]);
            const int h = from_string<int>(args[1]);
            const int b = from_string<int>(args[2]);
            myraylib<sort>(w, h, "Visualize sorting", 60, 0, w, h, b);
        }},
    },
};
