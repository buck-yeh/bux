#pragma once
#include <chrono>       // std::chrono::time_zone, std::chrono::get_tzdb(), std::chrono::sys_time<>, std::chrono::local_time<>

#if defined(_MSC_VER)
#   define CUR_FUNC_ __FUNCTION__
//#   define CUR_FUNC_ __FUNCSIG__
#elif defined(__GNUC__)
#   define CUR_FUNC_ __PRETTY_FUNCTION__
#else
#   define CUR_FUNC_ "?func?"
#endif

#if __cpp_lib_chrono >= 201907L // Time zones are in the standard library
#define LOCALZONE_IS_TIMEZONE (1)
#else
#include <ctime>        // std::tm, localtime_r()
#define LOCALZONE_IS_TIMEZONE (0)
#endif

namespace bux {

#if LOCALZONE_IS_TIMEZONE
using T_LocalZone = const std::chrono::time_zone *;
inline T_LocalZone local_zone() { return std::chrono::get_tzdb().current_zone(); }
#else
using T_LocalZone = bool;
consteval bool local_zone() { return true; }
#endif

template<class C_Duration>
auto toLocalTime([[maybe_unused]] T_LocalZone tz, std::chrono::sys_time<C_Duration> t)
/*! \pre \em tz is non-null or true
*/
{
#if LOCALZONE_IS_TIMEZONE
    return tz->to_local(t);
#else
    const auto sys_t = std::chrono::system_clock::to_time_t(t);
    auto tm_buf = std::tm{};
    return std::chrono::local_time<C_Duration>{t.time_since_epoch() + std::chrono::seconds{localtime_r(&sys_t, &tm_buf)->tm_gmtoff}};
#endif
}

} // namespace bux
