#include "app_def.hxx"
#include "apps.hxx"
#include "play.hxx"

// Meyer's singleton: see nature-of-code/src/apps.hxx for the full rationale.
namespace play {

const FuncMap &apps() {
    static const FuncMap inst = {
        {sort_def.name, AppDef{sort_def,
            [](const std::vector<std::string>& args){
                const int w = from_string<int>(args[0]);
                const int h = from_string<int>(args[1]);
                const int b = from_string<int>(args[2]);
                const double s = from_string<double>(args[3]);
                myraylib<sort>(w, h, "Visualize sorting", 60, 0, w, h, b, s);
            }}},
    };
    return inst;
}

} // namespace play
