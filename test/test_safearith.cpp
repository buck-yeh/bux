/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/SafeArith.h>  // bux::addNoWrap(), bux::compareReturn()
#include <limits>           // std::numeric_limits<>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("compareReturn() keeps the sign", "[O][B]")
{
    CHECK(bux::compareReturn(false) == 0);
    CHECK(bux::compareReturn(true) > 0);
    CHECK(bux::compareReturn((unsigned char)0) == 0);
    CHECK(bux::compareReturn((unsigned short)7) > 0);
    CHECK(bux::compareReturn(0u) == 0);
    CHECK(bux::compareReturn(std::numeric_limits<unsigned>::max()) > 0);
    CHECK(bux::compareReturn((short)-5) < 0);
    CHECK(bux::compareReturn(-5) < 0);
    CHECK(bux::compareReturn(std::numeric_limits<long long>::min()) < 0);
    CHECK(bux::compareReturn(std::numeric_limits<long long>::max()) > 0);
    CHECK(bux::compareReturn(-.5) < 0);
    CHECK(bux::compareReturn(.0) == 0);
}

TEST_CASE("addNoWrap() saturates", "[B]")
{
    using C_IntLimits = std::numeric_limits<int>;
    using C_UintLimits = std::numeric_limits<unsigned>;
    CHECK(bux::addNoWrap(1, 2) == 3);
    CHECK(bux::addNoWrap(C_IntLimits::max(), 1) == C_IntLimits::max());
    CHECK(bux::addNoWrap(C_IntLimits::min(), -1) == C_IntLimits::min());
    CHECK(bux::addNoWrap(250u, 10u) == 260u);
    CHECK(bux::addNoWrap(C_UintLimits::max() - 1, 5u) == C_UintLimits::max());
}
