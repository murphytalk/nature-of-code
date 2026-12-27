// Tests for the CLI plumbing in include/app.hxx: from_string parsing rules
// and callFunctionByName dispatch/error behavior.
#ifdef _WIN32
// Same guard as the app headers: keep the Windows SDK from clashing with
// raylib's extern "C" names (CloseWindow, Rectangle, near/far...).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOUSER
#define NOUSER
#endif
#include <windows.h>
#undef near
#undef far
#endif
#include <app.hxx>

#include <string>
#include <vector>

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

TEST_CASE("from_string parses valid input") {
    CHECK(from_string<int>("42") == 42);
    CHECK(from_string<int>("-7") == -7);
    CHECK(from_string<int>(" 8 ") == 8); // surrounding whitespace is fine
    CHECK(from_string<float>("0.5") == doctest::Approx(0.5f));
    CHECK(from_string<double>("2.5") == doctest::Approx(2.5));
}

TEST_CASE("from_string rejects malformed input") {
    // The old from_string read an uninitialized value on empty input.
    CHECK_THROWS_AS(from_string<int>(""), std::invalid_argument);
    CHECK_THROWS_AS(from_string<int>("abc"), std::invalid_argument);
    CHECK_THROWS_AS(from_string<float>("abc"), std::invalid_argument);
    // Trailing junk: "12abc" used to parse as 12.
    CHECK_THROWS_AS(from_string<int>("12abc"), std::invalid_argument);
    CHECK_THROWS_AS(from_string<float>("1.5x"), std::invalid_argument);
}

TEST_CASE("from_string error message names the input and type") {
    try {
        from_string<int>("abc");
        FAIL("expected std::invalid_argument");
    } catch (const std::invalid_argument &e) {
        const std::string what = e.what();
        CHECK(what.find("'abc'") != std::string::npos);
        CHECK(what.find("integer") != std::string::npos);
    }
}

namespace {

int g_called_with = -1;

FuncMap test_map() {
    FuncMap map;
    // AppDef has const members, so entries go in by construction (emplace),
    // not assignment.
    map.emplace("ok", AppDef{"ok", {Arg("a", "1"), Arg("b", "2")},
                            [](const std::vector<std::string> &args) {
                                g_called_with = from_string<int>(args[0]) +
                                                from_string<int>(args[1]);
                            }});
    // An app whose argument fails to parse: the same failure users get from
    // the real apps.cxx lambdas.
    map.emplace("bad", AppDef{"bad", {Arg("n", "1")},
                             [](const std::vector<std::string> &args) {
                                 g_called_with = from_string<int>(args[0]);
                             }});
    return map;
}

} // namespace

TEST_CASE("callFunctionByName runs the matching app") {
    g_called_with = -1;
    callFunctionByName(test_map(), "ok", {"3", "4"});
    CHECK(g_called_with == 7);
}

TEST_CASE("callFunctionByName throws on an unknown app") {
    CHECK_THROWS_AS(callFunctionByName(test_map(), "nope", {}),
                    std::invalid_argument);
    try {
        callFunctionByName(test_map(), "nope", {});
        FAIL("expected std::invalid_argument");
    } catch (const std::invalid_argument &e) {
        // The message lists what is available (std::map order: bad < ok)
        // instead of failing silently.
        CHECK(std::string(e.what()).find("bad ok") != std::string::npos);
    }
}

TEST_CASE("callFunctionByName throws on a wrong argument count") {
    CHECK_THROWS_AS(callFunctionByName(test_map(), "ok", {"1"}),
                    std::invalid_argument);
    CHECK_THROWS_AS(callFunctionByName(test_map(), "ok", {"1", "2", "3"}),
                    std::invalid_argument);
}

TEST_CASE("callFunctionByName propagates unparseable arguments") {
    // This used to abort the whole process with an uncaught exception.
    g_called_with = -1;
    CHECK_THROWS_AS(callFunctionByName(test_map(), "bad", {"xyz"}),
                    std::invalid_argument);
    CHECK(g_called_with == -1); // the app body never ran
}
