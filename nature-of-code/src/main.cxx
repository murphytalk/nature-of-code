#include "apps.hxx"
#include "walker.hxx"

int main(int argc, char** argv)
{
    const auto& args = parse_cmd_line_args("Nature of code", argc, argv, apps());
    callFunctionByName(apps(), args.first, args.second);
    return 0;
}
