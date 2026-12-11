/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/Intervals.h>  // bux::C_Intervals<>, bux::IntervalPt<>
#include <catch2/catch_test_macros.hpp>
#include <concepts>         // std::constructible_from<>
#include <cstdint>          // std::intmax_t, std::uintmax_t
#include <limits>           // std::numeric_limits<>
#include <list>             // std::list<>
#include <stdexcept>        // std::runtime_error
#include <string>           // std::string, std::to_string(), std::u16string, std::u32string, std::u8string
#include <utility>          // std::pair<>
#include <vector>           // std::vector<>

namespace {

//
//      In-Module Concepts
//
/*! Whether bux::C_Intervals<T_Pt> can be created from a pair of iterators over T_Elem. Iterators of std::list<>
    because they are neither pointers, which convert to bool, nor proxy-yielding as std::vector<bool>'s may be.
*/
template<class T_Pt, class T_Elem>
concept FromRangeOf = std::constructible_from<bux::C_Intervals<T_Pt>,
    typename std::list<T_Elem>::const_iterator, typename std::list<T_Elem>::const_iterator>;

/// Whether every value of T_Elem is also a value of T_Pt, told by comparing the bounds
template<class T_Elem, class T_Pt>
concept FitsIn =
    std::intmax_t(std::numeric_limits<T_Elem>::min()) >= std::intmax_t(std::numeric_limits<T_Pt>::min()) &&
    std::uintmax_t(std::numeric_limits<T_Elem>::max()) <= std::uintmax_t(std::numeric_limits<T_Pt>::max());

template<class T_Pt, class...T_Elems>
concept RowAsExpected = ((FromRangeOf<T_Pt,T_Elems> == FitsIn<T_Elems,T_Pt>) && ...);

/// Whether each of the given point types accepts exactly the ranges of those given types which fit in it
template<class...T_Pts>
concept MatrixAsExpected = (RowAsExpected<T_Pts,T_Pts...> && ...);

//
//      In-Module Functions
//
template<class T>
std::string dump(const bux::C_Intervals<T> &s)
/*! \return Every interval of \em s as "[lb,ub]", with numeric bounds whatever \em T is.
*/
{
    std::string ret;
    for (const auto &[lb, ub]: s)
        ret += '[' + std::to_string(lb) + ',' + std::to_string(ub) + ']';

    return ret;
}

template<class T>
void check_complement()
{
    using C_Limits = std::numeric_limits<T>;
    const auto LOWEST = C_Limits::min();
    const auto HIGHEST = C_Limits::max();
    const auto FULL = '[' + std::to_string(LOWEST) + ',' + std::to_string(HIGHEST) + ']';

    bux::C_Intervals<T> s;
    s.complement();
    CHECK(dump(s) == FULL);
    s.complement();
    CHECK(s.empty());

    s = {T(5), HIGHEST};
    s.complement();
    CHECK(dump(s) == '[' + std::to_string(LOWEST) + ",4]");
    s.complement();
    CHECK(dump(s) == "[5," + std::to_string(HIGHEST) + ']');

    s = {LOWEST, T(4)};
    s |= HIGHEST;
    s.complement();
    CHECK(dump(s) == "[5," + std::to_string(T(HIGHEST - 1)) + ']');

    s = {T(5), T(9)};
    s.complement();
    CHECK(dump(s) == '[' + std::to_string(LOWEST) + ",4][10," + std::to_string(HIGHEST) + ']');
}

} // namespace

TEST_CASE("Empty set", "[Z]")
{
    bux::C_Intervals<int> s;
    CHECK(s.empty());
    CHECK(s.size() == 0);
    CHECK(dump(s) == "");

    const bux::C_Intervals<int> some{1, 5};
    s &= some;
    CHECK(s.empty());
    s -= some;
    CHECK(s.empty());
    s |= some;
    CHECK(s == some);
    s |= bux::C_Intervals<int>{};
    CHECK(s == some);
    s -= bux::C_Intervals<int>{};
    CHECK(s == some);
    s &= bux::C_Intervals<int>{};
    CHECK(s.empty());
}

TEST_CASE("Union merges overlapping and adjacent intervals", "[M]")
{
    bux::C_Intervals<int> s{0};
    s |= 2;
    REQUIRE(dump(s) == "[0,0][2,2]");
    s |= {1, 3};
    CHECK(dump(s) == "[0,3]");

    s |= {10, 15};
    CHECK(dump(s) == "[0,3][10,15]");   // Disjoint
    s |= {12, 13};
    CHECK(dump(s) == "[0,3][10,15]");   // Contained
    s |= {4, 5};
    CHECK(dump(s) == "[0,5][10,15]");   // Adjacent
    s |= {8, 9};
    CHECK(dump(s) == "[0,5][8,15]");    // Adjacent from below
    s |= {3, 12};
    CHECK(dump(s) == "[0,15]");         // Bridging
}

TEST_CASE("Union at the limits of the point type", "[B]")
{
    bux::C_Intervals<unsigned char> s{254};
    s |= 255;
    CHECK(dump(s) == "[254,255]");
    s |= 0;
    CHECK(dump(s) == "[0,0][254,255]");     // No merge across the wrap-around
    s |= {1, 253};
    CHECK(dump(s) == "[0,255]");
}

TEST_CASE("Complement at the limits of the point type", "[B]")
{
    check_complement<unsigned char>();
    check_complement<signed char>();
    check_complement<int>();
    check_complement<unsigned>();
    check_complement<long long>();
    check_complement<unsigned long long>();
    check_complement<char32_t>();
    check_complement<wchar_t>();

    bux::C_Intervals<bool> flags{false};
    flags.complement();
    CHECK(dump(flags) == "[1,1]");
    flags |= false;
    CHECK(dump(flags) == "[0,1]");
    flags.complement();
    CHECK(flags.empty());
}

TEST_CASE("Intersection", "[M]")
{
    bux::C_Intervals<int> s{0, 10};
    s &= {5, 15};
    CHECK(dump(s) == "[5,10]");
    s &= {10, 20};
    CHECK(dump(s) == "[10,10]");
    s &= {11, 20};
    CHECK(s.empty());

    s = {0, 3};
    s |= {6, 9};
    s &= {2, 7};
    CHECK(dump(s) == "[2,3][6,7]");
    s &= {0, 100};
    CHECK(dump(s) == "[2,3][6,7]");
}

TEST_CASE("Difference", "[M]")
{
    bux::C_Intervals<int> s{0, 10};
    s -= {3, 5};
    CHECK(dump(s) == "[0,2][6,10]");
    s -= {0, 1};
    CHECK(dump(s) == "[2,2][6,10]");
    s -= {9, 20};
    CHECK(dump(s) == "[2,2][6,8]");
    s -= {30, 40};
    CHECK(dump(s) == "[2,2][6,8]");
    s -= {2, 7};
    CHECK(dump(s) == "[8,8]");
    s -= {0, 100};
    CHECK(s.empty());

    s = {0, 20};
    bux::C_Intervals<int> holes{2, 3};
    holes |= {8, 9};
    s -= holes;
    CHECK(dump(s) == "[0,1][4,7][10,20]");
}

TEST_CASE("Which element types an iterator pair may have", "[I]")
{
    STATIC_REQUIRE(MatrixAsExpected<bool, signed char, unsigned char, wchar_t, char8_t, char16_t, char32_t,
        short, unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long>);

    // A few cells of the matrix above, spelled out
    STATIC_REQUIRE(FromRangeOf<char32_t,char32_t>);
    STATIC_REQUIRE(FromRangeOf<char32_t,char16_t>);
    STATIC_REQUIRE_FALSE(FromRangeOf<char16_t,char32_t>);
    STATIC_REQUIRE(FromRangeOf<wchar_t,char8_t>);
    STATIC_REQUIRE(FromRangeOf<bool,bool>);
    STATIC_REQUIRE(FromRangeOf<int,bool>);
    STATIC_REQUIRE_FALSE(FromRangeOf<bool,int>);
    STATIC_REQUIRE(FromRangeOf<long long,unsigned>);
    STATIC_REQUIRE_FALSE(FromRangeOf<unsigned,int>);

    // Not points: char is cast unconditionally, intervals must be of the very point type, anything else is refused.
    STATIC_REQUIRE_FALSE(bux::IntervalPt<char>);
    STATIC_REQUIRE(FromRangeOf<char32_t,char>);
    STATIC_REQUIRE(FromRangeOf<bool,char>);
    STATIC_REQUIRE(FromRangeOf<char32_t,std::pair<char32_t,char32_t>>);
    STATIC_REQUIRE_FALSE(FromRangeOf<char32_t,std::pair<int,int>>);
    STATIC_REQUIRE_FALSE(FromRangeOf<char32_t,double>);
    STATIC_REQUIRE_FALSE(FromRangeOf<bool,double>);
}

TEST_CASE("Scenario: Sets of character or bool points fed with ranges of other element types", "[S]")
{
    const std::u16string narrower{u"ace"};
    bux::C_Intervals<char32_t> s{narrower.begin(), narrower.end()};
    CHECK(dump(s) == "[97,97][99,99][101,101]");

    const std::vector<unsigned char> bytes{98, 100};
    s |= {bytes.begin(), bytes.end()};
    CHECK(dump(s) == "[97,101]");

    const std::u32string same{U"bcd"};
    s &= {same.begin(), same.end()};
    CHECK(dump(s) == "[98,100]");

    const std::u8string utf8{u8"c"};
    s -= {utf8.begin(), utf8.end()};
    CHECK(dump(s) == "[98,98][100,100]");

    const std::string plain{"bc"};
    CHECK(dump(bux::C_Intervals<char32_t>{plain.begin(), plain.end()}) == "[98,99]");

    const std::vector<std::pair<char32_t,char32_t>> pairs{{U'a', U'c'}, {U'b', U'z'}};
    CHECK(dump(bux::C_Intervals<char32_t>{pairs.begin(), pairs.end()}) == "[97,122]");

    bux::C_Intervals<wchar_t> wide{utf8.begin(), utf8.end()};
    wide |= L'a';
    CHECK(dump(wide) == "[97,97][99,99]");

    const std::list<bool> bits{true, false};
    bux::C_Intervals<bool> flags{bits.begin(), bits.end()};
    CHECK(dump(flags) == "[0,1]");
    flags -= true;
    CHECK(dump(flags) == "[0,0]");
}

TEST_CASE("Reversed bounds are refused", "[E]")
{
    CHECK_THROWS_AS(bux::C_Intervals<int>(5, 3), std::runtime_error);
    try
    {
        const bux::C_Intervals<char32_t> s{U'b', U'a'};
        FAIL("Not thrown with " <<s.size() <<" interval(s)");
    }
    catch (const std::runtime_error &e)
    {
        CHECK(e.what() == std::string{"(98,97)"});
    }
}
