/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include "bux/AtomiX.h"     // bux::C_SpinCacheT<>, bux::C_SpinLock
#include <catch2/catch_test_macros.hpp>
#include <atomic>           // std::atomic_flag
#include <string>           // std::string, std::to_string()
#include <type_traits>      // std::is_copy_assignable_v<>, std::is_copy_constructible_v<>

TEST_CASE("Empty cache", "[Z]")
{
    bux::C_SpinCacheT<int,std::string> cache;
    REQUIRE(cache.size() == 0);
}

TEST_CASE("Cache for one thread", "[O]")
{
    bux::C_SpinCacheT<int,std::string> cache;
    for (int i = 0; i < 100; ++i)
    {
        const int t = i % 10;
        cache(t, [t](std::string &s){ s = std::to_string(t); });
    }
    REQUIRE(cache.size() == 10);
}

TEST_CASE("Spin lock released once", "[O]")
{
    std::atomic_flag flag;
    {
        bux::C_SpinLock lock{flag};
        CHECK(flag.test_and_set());         // Locked, and stays so
        lock.unlock();
        CHECK_FALSE(flag.test_and_set());   // Was released, and is now taken by the test itself
        lock.unlock();
        CHECK(flag.test_and_set());         // Not released again by a guard which holds it no more ...
    }
    CHECK(flag.test_and_set());             // ... nor by its destructor
}

TEST_CASE("Neither lock nor cache is copyable", "[I]")
{
    using C_Cache = bux::C_SpinCacheT<int,std::string>;
    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<bux::C_SpinLock>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<bux::C_SpinLock>);
    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<C_Cache>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<C_Cache>);
}

/* No case
TEST_CASE("Boundary checking", "[B]")
{
}

TEST_CASE("Exceptions", "[E]")
{
}

TEST_CASE("Scenario: ???", "[S]")
{
}
*/
