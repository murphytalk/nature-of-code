#include "app_def.hxx"
#include "apps.hxx"
#include "walker.hxx"
#include "cloud.hxx"
#include "vector.hxx"

// Meyer's singleton (see apps.hxx for the full rationale): a function-local
// static is constructed on first use -- from main(), after every TU's
// dynamic initializers have run -- so `walker_def` from app_def.cxx is
// guaranteed to be fully constructed before this map copies it.
namespace nc {

const FuncMap &apps() {
    static const FuncMap inst = {
        {walker_def.name, AppDef{walker_def,
            [](const std::vector<std::string>& args){
                const int w = from_string<int>(args[0]);
                const int h = from_string<int>(args[1]);
                const int seed= from_string<int>(args[2]);
                const int size = from_string<int>(args[3]);
                const float speed = from_string<float>(args[4]);
                myraylib<perlin_noise_walker>(w,h,"Perlin Noise Walker", w,h,seed,size,speed);
            }}},
        {cloud_def.name, AppDef{cloud_def,
            [](const std::vector<std::string>& args){
                const int w = from_string<int>(args[0]);
                const int h = from_string<int>(args[1]);
                const int seed= from_string<int>(args[2]);
                const float scale = from_string<float>(args[3]);
                myraylib<perlin_noise_cloud>(w,h,"Perlin Noise Cloud", w,h,seed,scale);
            }}},
        {move_to_mouse_def.name, AppDef{move_to_mouse_def,
            [](const std::vector<std::string>& args){
                const int w = from_string<int>(args[0]);
                const int h = from_string<int>(args[1]);
                const float acc_scale = from_string<float>(args[2]);
                const float max_speed = from_string<float>(args[3]);
                myraylib<move_to_mouse>(w,h,"Move to Mouse", w,h,acc_scale,max_speed);
            }}},
    };
    return inst;
}

} // namespace nc
