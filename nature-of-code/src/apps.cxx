#include "app_def.hxx"
#include "apps.hxx"
#include "walker.hxx"

// Meyer's singleton (see apps.hxx for the full rationale): a function-local
// static is constructed on first use -- from main(), after every TU's
// dynamic initializers have run -- so `walker_def` from app_def.cxx is
// guaranteed to be fully constructed before this map copies it.
namespace nc {

const FuncMap &apps() {
    static const FuncMap inst = {
        {walker_def.name, AppDef{walker_def,
            [](const std::vector<std::string>&){
                myraylib<walker>(800, 450, "raylib [shapes] example - raylib logo using shapes", 60, 0);
            }}},
    };
    return inst;
}

} // namespace nc
