/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/Logger.h>     // DEF_LOGGER_TAIL_, LOG(), LOG_RAW()
#include <bux/ParaLog.h>    // bux::C_ParaLog
#include <memory>           // std::make_unique<>()
#include <sstream>          // std::ostringstream
#include <stdexcept>        // std::runtime_error
#include <string_view>      // std::string_view
#include <catch2/catch_test_macros.hpp>

namespace bux { namespace user {    // Mildly modified from definition of DEF_PARA_LOGGER
std::unique_ptr<C_ParaLog> g_log;
I_SyncLog &logger() {
DEF_LOGGER_TAIL_(*g_log)

namespace {

//
//      In-Module Functions
//
void reset_log()
{
    bux::user::g_log = std::make_unique<bux::C_ParaLog>();
}

void test_test()
{
    LOG_RAW("Test Test");
    LOG(LL_FATAL, "Fatal Test");
}

bool has_foo(std::string_view s)
{
    return s.contains("[foo]");
}

} // namespace

TEST_CASE("Empty paralog", "[Z]")
{
    reset_log();
    REQUIRE_NOTHROW(test_test());
}

TEST_CASE("Partition with every branch filtered out", "[B]")
{
    reset_log();
    std::ostringstream root_out, foo_out;
    REQUIRE(bux::user::g_log->addChild(root_out));
    const auto nodes = bux::user::g_log->partitionBy(has_foo);
    REQUIRE(nodes[0].addChild(foo_out, LL_ERROR));
    LOG(LL_VERBOSE, "[foo] verbose");
    CHECK(root_out.str().ends_with("[foo] verbose\n"));
    CHECK(foo_out.str().empty());
}

TEST_CASE("Unmatched branches are released", "[M][B]")
{
    reset_log();
    std::ostringstream foo_out, other_out;
    auto foo = std::make_unique<bux::C_ReenterableOstream>(foo_out);
    auto other = std::make_unique<bux::C_ReenterableOstream>(other_out);
    const auto *const foo_raw = foo.get();
    const auto *const other_raw = other.get();
    const auto nodes = bux::user::g_log->partitionBy(has_foo);
    REQUIRE(nodes[0].addChild(std::move(foo)));
    REQUIRE(nodes.matchedNone().addChild(std::move(other)));
    LOG_RAW("[foo] only");
    CHECK(foo_out.str() == "[foo] only\n");
    CHECK(!other_out.str().contains("[foo]")); // may hold the one-time "LOGS BEGUN" banner
    CHECK(foo_raw->lockedCount() == 0);
    CHECK(other_raw->lockedCount() == 0);
}

TEST_CASE("Exception: Throwing filter", "[E]")
{
    reset_log();
    std::ostringstream root_out, branch_out;
    auto branch = std::make_unique<bux::C_ReenterableOstream>(branch_out);
    const auto *const branch_raw = branch.get();
    REQUIRE(bux::user::g_log->addChild(root_out));
    const auto nodes = bux::user::g_log->partitionBy([](std::string_view s) {
        return s.contains("[bad]")? throw std::runtime_error{"Bad filter"}: true;
    });
    REQUIRE(nodes[0].addChild(std::move(branch)));
    LOG_RAW("[bad] line");  // Would have terminated the program
    CHECK(branch_raw->lockedCount() == 0);
    LOG_RAW("Good line");
    CHECK(root_out.str().ends_with("[bad] line\nGood line\n"));
    CHECK(branch_out.str().ends_with("Good line\n"));
    CHECK(!branch_out.str().contains("[bad]"));
    CHECK(branch_raw->lockedCount() == 0);
}
