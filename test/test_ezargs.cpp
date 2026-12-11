/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/EZArgs.h>     // bux::C_EZArgs, bux::C_ErrorOrIndex
#include <array>            // std::array<>
#include <cstdlib>          // strtod()
#include <filesystem>       // std::filesystem::*
#include <functional>       // std::function<>
#include <initializer_list> // std::initializer_list<>
#include <sstream>          // std::istringstream
#include <string>           // std::string, std::getline()
#include <string_view>      // std::string_view
#include <vector>           // std::vector<>
#include <catch2/catch_test_macros.hpp>

namespace {

//
//      In-Module Constants
//
constexpr const char *const MYARGS[] = {"FOO", "X", "Y", "Z", "AAA"};

//
//      In-Module Functions
//
auto parse_args(const bux::C_EZArgs &ezargs, std::initializer_list<const char*> args)
/*! \param [in] ezargs The parser
    \param [in] args Arguments following the program name
    \return What <tt>ezargs.parse()</tt> returns
*/
{
    std::vector argv{MYARGS[0]};
    argv.insert(argv.end(), args);
    return ezargs.parse(argv.size(), argv.data());
}

std::string first_line(const bux::C_ErrorOrIndex &ret)
/*! \return The error line without the tip to read the help, or the USAGE line of the help
*/
{
    const auto message = ret.message();
    return message.substr(0, message.find('\n'));
}

} // namespace

TEST_CASE("Null parse", "[Z]")
{
    static constinit const char *const ARGV[]{"foo"};
    REQUIRE(bux::C_EZArgs{}.parse(std::size(ARGV), ARGV));
}

TEST_CASE("Null help", "[Z]")
{
    static constinit const char *const ARGV[]{"foo", "-h"};
    auto ret = bux::C_EZArgs{}.parse(std::size(ARGV), ARGV);
    REQUIRE(!ret);
    CHECK(ret.message() ==
    "USAGE: foo [-h]\n"
    "\n"
    "VALID FLAGS:\n"
    "  -h, --help\n"
    "\tDisplay this help and exit\n");
}

TEST_CASE("Scenario: position_args() with one argument", "[S][I]")
{
    bux::C_EZArgs   ezargs;
    ezargs.position_args(std::array{"a", "b", "c"});
    REQUIRE(!ezargs.parse(1, MYARGS));
    REQUIRE(!ezargs.parse(2, MYARGS));
    REQUIRE(!ezargs.parse(3, MYARGS));
    REQUIRE(ezargs.parse(4, MYARGS));
    REQUIRE(ezargs.parsed_position_argc() == 4);
    REQUIRE(!ezargs.parse(5, MYARGS));
}

TEST_CASE("Scenario: position_args() with two argument", "[S][I]")
{
    bux::C_EZArgs   ezargs;
    ezargs.position_args(std::array{"a", "b", "c"}, std::array{1,2});
    REQUIRE(!ezargs.parse(1, MYARGS));
    REQUIRE(ezargs.parse(2, MYARGS));
    REQUIRE(ezargs.parsed_position_argc() == 2);
    REQUIRE(ezargs.parse(3, MYARGS));
    REQUIRE(ezargs.parsed_position_argc() == 3);
    REQUIRE(ezargs.parse(4, MYARGS));
    REQUIRE(ezargs.parsed_position_argc() == 4);
    REQUIRE(!ezargs.parse(5, MYARGS));
}

TEST_CASE("Scenario: add_flag() with trigger only", "[S][I]")
{
    bux::C_EZArgs   ezargs;
    ezargs.add_flag("foo", 'f', "123456abcdef", []{});
    REQUIRE(ezargs.parsed_position_argc() == 0);
}

TEST_CASE("Scenario: argv[0] with -E -h", "[S]")
{
    bux::C_EZArgs   ezargs;
    ezargs.add_subcommand("foo", []{})
          .position_args(std::array{"eeny"});
    ezargs.add_subcommand("bar", []{})
          .position_args(std::array{"meeny"});
    ezargs.add_flag("eureka", 'E', "123456abcdef", []{});
    const std::string arg0 = (std::filesystem::current_path() / "test1.exe").string();
    const char *const argv[]{arg0.c_str(), "-h"};
    auto ret = ezargs.parse(2, argv);
    REQUIRE(!ret);
    CHECK(ret.message() ==
        "USAGE: test1.exe (foo|bar) ... [-E] [-h]\n"
        "VALID ACTIONS:\n"
        "  foo\n"
        "  bar\n");
}

TEST_CASE("Scenario: Subcommand help", "[S]") // for commit 42ee62ad4e8c3139b9785eee007dcd71030f0b3b
{
    bux::C_EZArgs   ezargs;
    ezargs.add_subcommand("foo", []{})
          .position_args(std::array{"eeny"});
    ezargs.add_subcommand("bar", []{})
          .position_args(std::array{"meeny"});
    const std::string arg0 = (std::filesystem::current_path() / "test1.exe").string();
    const char *const argv[]{arg0.c_str(), "foo", "-h"};
    auto ret = ezargs.parse(3, argv);
    REQUIRE(!ret);
    std::istringstream in{ret.message()};
    std::string line;
    REQUIRE(std::getline(in, line));
    CHECK(line == "USAGE: test1.exe foo <eeny> [-h]");
}

TEST_CASE("Scenario: Parse negative number as flag value", "[S]")
{
    double          x{};
    bux::C_EZArgs   ezargs;
    ezargs.add_flag('x', "foobar", [&](auto v){ // parse
        std::string vv{v.begin(), v.end()};
        x = strtod(vv.c_str(), nullptr);
    });
    const std::string arg0 = (std::filesystem::current_path() / "test1.exe").string();
    const char *argv[]{arg0.c_str(), "-x", "-.5"};
    REQUIRE(ezargs.parse(3, argv));
    CHECK(x == -.5);
    //-------------------------------------------------------------------------
    ezargs.add_flag('.', "contrived", []{}); // trigger
    x = 0;
    REQUIRE(ezargs.parse(3, argv));
    CHECK(x == -.5);
    //-------------------------------------------------------------------------
    ezargs.add_flag('5', "contrived", []{}); // trigger
    CHECK(!ezargs.parse(3, argv));
    //-------------------------------------------------------------------------
    std::string s6;
    ezargs.add_flag('6', "contrived", [&](auto v){ s6 = v; }); // parse
    argv[2] = "-.6";
    x = 0;
    REQUIRE(ezargs.parse(3, argv));
    CHECK(x == -.6);
}

TEST_CASE("Named callbacks survive add_flag()", "[B]")
{
    std::function<void()> trigger = []{};
    std::function<void(std::string_view)> parse = [](std::string_view){};
    bux::C_EZArgs ezargs;
    ezargs.add_flag("both", 'b', "desc", trigger, parse)
          .add_flag("trigger", "desc", trigger)
          .add_flag('p', "desc", parse);
    CHECK(trigger);
    CHECK(parse);
}

TEST_CASE("Scenario: Cluster of short flags", "[M]")
{
    std::string     trace;
    bux::C_EZArgs   ezargs;
    ezargs.add_flag('a', "trigger", [&]{ trace += "a "; })
          .add_flag('b', "trigger", [&]{ trace += "b "; })
          .add_flag('o', "optional value", [&]{ trace += "o "; }, [&](auto v){ ((trace += "o=") += v) += ' '; })
          .add_flag('x', "value", [&](auto v){ ((trace += "x=") += v) += ' '; });

    SECTION("Every flag is handled in order")
    {
        REQUIRE(parse_args(ezargs, {"-aboa"}));
        CHECK(trace == "a b o a ");
    }
    SECTION("Only the last flag may take the next argument as its value")
    {
        REQUIRE(parse_args(ezargs, {"-abx", "-1", "-ao", "v"}));
        CHECK(trace == "a b x=-1 a o=v ");
    }
    SECTION("Value-only flag in the middle or followed by another flag")
    {
        const auto MISSING = "argv[1]: Missing flag value: -x";
        CHECK(first_line(parse_args(ezargs, {"-axb", "v"})) == MISSING);
        CHECK(first_line(parse_args(ezargs, {"-bax", "-ab"})) == MISSING);
        CHECK(trace == "a b a ");
    }
    SECTION("Unknown flag in the middle")
    {
        CHECK(first_line(parse_args(ezargs, {"-bza"})) == "argv[1]: Unknown flag: -z");
        CHECK(trace == "b ");
    }
    SECTION("Help flag in the middle")
    {
        CHECK(first_line(parse_args(ezargs, {"-abhx"})) == "USAGE: FOO [-a] [-b] [-o [ARG]] [-x ARG] [-h]");
        CHECK(trace == "a b ");
    }
    SECTION("Trigger-only flag followed by a value")
    {
        CHECK(first_line(parse_args(ezargs, {"-oab", "v"})) == "argv[1]: Value parser absent: -b");
        CHECK(trace == "o a ");
    }
}

TEST_CASE("Scenario: Only unshielded -h and --help ask for help ahead of positional arguments", "[B]")
{
    std::string     trace;
    bux::C_EZArgs   ezargs;
    ezargs.position_args(std::array{"file"})
          .add_flag('x', "trigger", []{});
    const auto USAGE = "USAGE: FOO <file> [-x] [-h]";
    CHECK(first_line(parse_args(ezargs, {"-h"})) == USAGE);
    CHECK(first_line(parse_args(ezargs, {"--help"})) == USAGE);
    CHECK(first_line(parse_args(ezargs, {"-hx"})) == "argv[1]: Positional argument <file> is required");
    //-------------------------------------------------------------------------
    ezargs.add_flag("host", 'h', "value", [&](auto v){ (trace += "host=") += v; })
          .add_flag("help", "trigger", [&]{ trace += "help"; });
    REQUIRE(parse_args(ezargs, {"f.txt", "-h", "localhost"}));
    CHECK(trace == "host=localhost");
    trace.clear();
    REQUIRE(parse_args(ezargs, {"f.txt", "--help"}));
    CHECK(trace == "help");
}

TEST_CASE("Scenario: Shielded help flag in place of subcommand", "[B]")
{
    bux::C_EZArgs   ezargs;
    ezargs.add_flag("host", 'h', "value", [](auto){});
    ezargs.add_subcommand("bar", []{});
    CHECK(parse_args(ezargs, {"-h"}).message() ==
        "argv[1]: Unknown subcommand: -h\n"
        "Type \"FOO --help\" to read the help");
    CHECK(first_line(parse_args(ezargs, {"--help"})) == "USAGE: FOO (bar) [-h ARG] [--help]");
}

TEST_CASE("Scenario: Help flags shielded after add_subcommand()", "[S]")
{
    bux::C_EZArgs   ezargs;
    ezargs.add_subcommand("bar", []{})
          .position_args(std::array{"meeny"});
    ezargs.add_flag("host", 'h', "value", [](auto){});
    CHECK(parse_args(ezargs, {"bar"}).m_message ==
        "Positional argument <meeny> is required\n"
        "Type \"FOO bar --help\" to read the help");
    CHECK(parse_args(ezargs, {"bar", "--help"}).message() ==
        "USAGE: FOO bar <meeny> [-h ARG] [--help]\n"
        "\n"
        "VALID FLAGS:\n"
        "  --help\n"
        "\tDisplay this help and exit\n"
        "\n"
        "INHERITED FLAGS:\n"
        "  -h, --host ARG\n"
        "\tvalue\n");
    //-------------------------------------------------------------------------
    ezargs.add_flag("help", "trigger", []{});
    CHECK(parse_args(ezargs, {"bar", "moe", "--bogus"}).m_message == "Unknown flag: --bogus");
}
