#include "app_def.hxx"
#include "apps.hxx"
#include "walker.hxx"

FuncMap apps = {
    {walker_def.name, AppDef{walker_def,
        [](const std::vector<std::string>&){
            myraylib<walker>(800, 450, "raylib [shapes] example - raylib logo using shapes", 60, 0);
        }}},
};
