#include "apps.hxx"

int main(int argc, char** argv)
{
    const auto& args = parse_cmd_line_args("My playground", argc, argv, play::apps());
    callFunctionByName(play::apps(), args.first, args.second);
    return 0;
}
