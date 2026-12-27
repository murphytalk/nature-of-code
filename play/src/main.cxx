#include "apps.hxx"

int main(int argc, char** argv)
{
    const auto& args = parse_cmd_line_args("My playground", argc, argv, play::apps());
    try {
        callFunctionByName(play::apps(), args.first, args.second);
    } catch (const std::invalid_argument& e) {
        // Bad app name, wrong argument, or an argument that fails to parse
        // (from_string); the message is already readable.
        std::cerr << "error: " << e.what() << '\n';
        return 2;
    }
    return 0;
}
