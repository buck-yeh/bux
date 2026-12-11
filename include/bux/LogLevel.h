#pragma once

#include <string_view>  // std::string_view, std::size()

namespace bux {

//
//      Types
//
enum E_LogLevel
{
    LL_FATAL,   ///< Error serious enough that the program should shut down immediately after reporting this.
    LL_ERROR,   ///< Error not serious enough that the program can continue to run.
    LL_WARNING, ///< Situation that should be warned but should not have sabotaged anything already.
    LL_INFO,    ///< Information worth mentioning about the current status, be it normal or abnormal.
    LL_DEBUG,   ///< Debug only logs which can be suppressed easily for releases
    LL_VERBOSE  ///< More detailed or advanced information probably considered too much by some.
};
static_assert(LL_FATAL < LL_ERROR);
static_assert(LL_ERROR < LL_WARNING);
static_assert(LL_WARNING < LL_INFO);
static_assert(LL_INFO < LL_DEBUG);
static_assert(LL_DEBUG < LL_VERBOSE);

//
//      Constants
//
inline constexpr std::string_view g_logLevelNames[]{"Fatal", "Error", "Warn", "Info", "Debug", "Verbose"};
static_assert(std::size(g_logLevelNames) == LL_VERBOSE + 1, "One name per E_LogLevel");

} // namespace bux

using bux::LL_FATAL;
using bux::LL_ERROR;
using bux::LL_WARNING;
using bux::LL_INFO;
using bux::LL_DEBUG;
using bux::LL_VERBOSE;
