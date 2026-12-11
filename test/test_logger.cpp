/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies

    Initially a push then a proof to testability of global logger
*/
#include <bux/FileLog.h>    // bux::C_PathFmtLogSnap
#include <bux/Logger.h>     // LOG(), LOG_RAW(), ...
#include <catch2/catch_test_macros.hpp>
#include <filesystem>       // std::filesystem::temp_directory_path(), std::filesystem::remove_all()
#include <fstream>          // std::ifstream
#include <ostream>          // std::ostream
#include <streambuf>        // std::streambuf
#include <string>           // std::string, std::getline()
#include <thread>           // std::thread

namespace {

//
//      In-Module Types
//
class C_GizmoLogger: public bux::C_SyncLogger
{
public:

    // Nonvirtuals
    C_GizmoLogger(bux::C_ReenterableOstream &logger): bux::C_SyncLogger(logger), m_underLogger(logger) {}
    int entryDepth() const { return m_macCount; }

    // Re-work bux::C_SyncLogger
    std::ostream *lockLog() override
    {
        auto ret = bux::C_SyncLogger::lockLog();
        const auto count = m_underLogger.lockedCount();
        if (m_macCount < count)
            m_macCount = count;

        return ret;
    }
    std::ostream *lockLog(bux::E_LogLevel ll) override
    {
        auto ret = bux::C_SyncLogger::lockLog(ll);
        const auto count = m_underLogger.lockedCount();
        if (m_macCount < count)
            m_macCount = count;

        return ret;
    }

private:

    // Data
    bux::C_ReenterableOstream   &m_underLogger;
    int                         m_macCount{};
};

class C_UnsyncableBuf: public std::streambuf
/*! Take in everything but fail every flush
*/
{
protected:

    // Re-work std::streambuf
    int_type overflow(int_type c) override { return traits_type::not_eof(c); }
    int sync() override { return -1; }
};

//
//      In-Module Functions
//
int inner_2nd_return()
{
    LOG_RAW("Inner 2nd Log");
    return 20;
}

int inner_return()
{
    LOG_RAW("Inner Log {}", inner_2nd_return());
    return 10;
}

std::string ignore_prelog(const std::string &s)
{
    static constexpr const char PRELOG[] = "********** LOGS BEGUN **********";
    auto found = s.find(PRELOG);
    if (found != std::string::npos)
    {
        found = s.find('\n', found + strlen(PRELOG));
        if (found != std::string::npos)
            return s.substr(found + 1);
    }
    return s;
}

} // namespace

namespace bux { namespace user {
std::unique_ptr<C_GizmoLogger> g_log;
I_SyncLog &logger() {
DEF_LOGGER_TAIL_(*g_log)

struct C_Fixture
{
    std::ostringstream          m_out;      // prior to m_logger
    bux::C_ReenterableOstream   m_logger;

    C_Fixture(): m_logger(m_out)
    {
        bux::user::g_log = std::make_unique<C_GizmoLogger>(m_logger);
    }
    auto ignore_prelog() const { return ::ignore_prelog(m_out.str()); }
};

TEST_CASE_METHOD(C_Fixture, "Empty log", "[Z]")
{
    REQUIRE(m_out.str().empty());
    REQUIRE(bux::user::g_log->entryDepth() == 0);
}

TEST_CASE_METHOD(C_Fixture, "One log", "[O]")
{
    LOG_RAW("The one log");
    REQUIRE(ignore_prelog() == "The one log\n");
    REQUIRE(bux::user::g_log->entryDepth() == 1);
}

TEST_CASE_METHOD(C_Fixture, "Scenario: Reentered Logs", "[S]")
{
    LOG_RAW("Outer: Inner Return = {}", inner_return());
    REQUIRE(ignore_prelog() == "Inner 2nd Log\nInner Log 20\nOuter: Inner Return = 10\n");
    REQUIRE(bux::user::g_log->entryDepth() == 3);
}

TEST_CASE("Scenario: Binary mode set after the log file is opened", "[S]")
{
    const auto dir = std::filesystem::temp_directory_path() / "bux_test_logger";
    const auto path = dir / "binary_mode.log";
    std::filesystem::remove(path);
    {
        bux::C_PathFmtLogSnap snap;
        snap.configPath(path.string());
        auto out = snap.snap();
        REQUIRE(out);
        *out <<"text\n";
        out = snap.setBinaryMode(true).snap();  // Most likely within the same second as the first snap()
        REQUIRE(out);
        *out <<"binary\n";
        CHECK(out->good());
    }
    std::string content;
    std::getline(std::ifstream{path}, content, '\0');
    CHECK(content == "text\nbinary\n");
    std::filesystem::remove_all(dir);
}

TEST_CASE("Exception: Failed flush on unlock", "[E]")
{
    C_UnsyncableBuf buf;
    std::ostream out{&buf};
    out.exceptions(std::ios_base::badbit);
    bux::C_ReenterableOstream logger{out};
    bux::C_SyncLogger sync_logger{logger};
    {
        bux::C_UseLog u{sync_logger};
        REQUIRE(u);
        *u <<"Never flushed\n";
    }   // Would have terminated the program
    CHECK(out.bad());
    CHECK(logger.lockedCount() == 0);

    std::thread{[&]{ bux::C_UseLog u{sync_logger}; }}.join();   // Would have blocked forever if still locked
    CHECK(logger.lockedCount() == 0);
}

TEST_CASE("Exception: Sink broken before leaving scope", "[E]")
{
    C_UnsyncableBuf buf;
    std::ostream out{&buf};
    bux::C_ReenterableOstream logger{out};
    bux::user::g_log = std::make_unique<C_GizmoLogger>(logger);
    {
        SCOPELOG("Scope");
        // Already bad for the failed flush on entering the scope, out throws at every use from now on
        CHECK_THROWS(out.exceptions(std::ios_base::badbit));
    }   // Would have terminated the program
    CHECK(logger.lockedCount() == 0);
    bux::user::g_log.reset();   // Prior to what it refers to
}
