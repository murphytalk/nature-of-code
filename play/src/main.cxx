#include "apps.hxx"

int main(int argc, char** argv)
{
    const auto& args = parse_cmd_line_args("My playground", argc, argv, apps());
    callFunctionByName(apps(), args.first, args.second);
    return 0;
}
