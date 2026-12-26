#include "apps.hxx"
#include "walker.hxx"

int main(int argc, char** argv)
{
    const auto& args = parse_cmd_line_args("Nature of code", argc, argv, nc::apps());
    callFunctionByName(nc::apps(), args.first, args.second);
    return 0;
}
