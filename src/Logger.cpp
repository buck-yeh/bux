#include "Logger.h"
#include "AtomiX.h"     // bux::C_SpinLock
#include "LogStream.h"  // bux::logTrace()
#include "XException.h" // RUNTIME_ERROR()
#include <atomic>       // std::atomic<>, std::atomic_flag

namespace {

//
//      In-Module Globals
//
thread_local size_t g_EntryLevel = 0;

} // namespace

namespace bux {

//
//      Globals
//
I_SyncLog &logger()
{
    auto &ret = user::logger();
    static constinit std::atomic<bool> first{true};    // Also read outside the lock
    if (first)
    {
        static constinit std::atomic_flag lock = ATOMIC_FLAG_INIT;
        C_SpinLock  _(lock);
        if (first)
        {
            if (C_UseLog u{ret})
            {
                first = false;
                stamp(u, LL_VERBOSE) <<std::boolalpha <<"********** LOGS BEGUN **********"
#ifndef _WIN32
                    "\n";
#elif defined(_DEBUG)
                    " (Debug)\n";
#else
                    " (Release)\n";
#endif
            }
        }
    }
    return ret;
}

std::ostream &stamp(const C_UseLog &u, E_LogLevel level)
{
    if (auto pout = u.stream())
    {
        logTrace(*pout, u.timezone()) <<g_logLevelNames[level].front() <<':' <<std::string(g_EntryLevel,'|');
        return *pout;
    }
    RUNTIME_ERROR("Null stream from C_UseLog");
}

//
//      Implement Classes
//
C_EntryLog::C_EntryLog(std::string_view scopeName)
{
    if (C_UseLog u{logger()})
    {
        m_Id = getId();
        stamp(u,LL_VERBOSE) <<std::format("@{}@{} {{\n", *m_Id, scopeName);
    }
    deeper();
}

C_EntryLog::~C_EntryLog()
{
    --g_EntryLevel;
    if (!m_Id)
        return;

    try
    {
        if (C_UseLog u{logger()})
            stamp(u, LL_VERBOSE) << std::format("@{}{}", *m_Id, [] {
                if (auto n = std::uncaught_exceptions())
                    return std::format("@}} due to {} uncaught exception{}\n", n, (n > 1 ? "s" : ""));

                return std::string{"@}\n"};
            }());
    }
    catch (...)
    {
        // An escaping exception, eg. on failure to open the log file, would std::terminate()
    }
}

void C_EntryLog::deeper()
{
    ++g_EntryLevel;
}

int C_EntryLog::getId()
{
    static std::atomic<int> id(1);
    return id++;
}

} // namespace bux
