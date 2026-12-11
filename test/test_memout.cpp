/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/MemOut.h>     // bux::C_OMemStream
#include <array>            // std::array<>
#include <span>             // std::span<>
#include <string_view>      // std::string_view
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Write to pointer & size", "[O]")
{
    char buf[16]{};
    bux::C_OMemStream out{buf, sizeof buf};
    out <<"xyz" <<42;
    CHECK(std::string_view{buf} == "xyz42");
}

TEST_CASE("Write to span", "[O]")
{
    std::array<char,16> buf{};
    bux::C_OMemStream out{std::span{buf}};
    out <<"abc" <<123;
    CHECK(std::string_view{buf.data()} == "abc123");
}

TEST_CASE("Write beyond span", "[B]")
{
    std::array<char,4> buf{};
    bux::C_OMemStream out{std::span{buf}};
    out <<"12345";
    CHECK(out.bad());
    CHECK(std::string_view{buf.data(), buf.size()} == "1234");
}
