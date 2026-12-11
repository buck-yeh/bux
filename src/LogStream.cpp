#include "LogStream.h"
//---------------------------------------------------------------
#include <format>           // std::format()
#include <ostream>          // std::ostream
#include <cstring>          // std::strcpy()

#ifdef __APPLE__
// based on https://developer.apple.com/library/archive/documentation/Porting/Conceptual/PortingUnix/compiling/compiling.html#//apple_ref/doc/uid/TP40002850-SW13
#include <pthread.h>
#define TID_    pthread_self()
#elifdef __GNUC__
#ifndef _GNU_SOURCE
#define _GNU_SOURCE         // or _BSD_SOURCE or _SVID_SOURCE
#endif
#include <unistd.h>
#include <sys/syscall.h>    // for SYS_xxx definitions
#define TID_    syscall(SYS_gettid)
#elifdef _WIN32
#include <windows.h>        // GetCurrentThreadId()

#define TID_    GetCurrentThreadId()
#else
#include <thread>           // std::this_thread::get_id()

#define TID_    std::this_thread::get_id()
#endif

namespace bux {

std::ostream &timestamp(std::ostream &out, T_LocalZone tz)
/*! \param out Output stream to add timestamp to.
    \param [in] tz Pointer to the time zone to convert system clock to. In case of **nullptr**, the timestamp will use system clock.
    \return \em out

    Write timestamp in format of "yyyy/mm/dd hh:mm:sss " to \em out.
*/
{
    typedef std::chrono::system_clock myclock;
    constexpr size_t MS_DIGITS = 3;
    // Cached per thread since the callers are not serialized by any common lock
    thread_local char YMDHMS[30];
    thread_local size_t ms_end;   // End of the milliseconds within YMDHMS[]
    thread_local std::chrono::time_point<myclock,std::chrono::milliseconds> old_time{std::chrono::milliseconds::min()};   // Never a current time
    thread_local T_LocalZone old_tz{};
    const auto cur_time = time_point_cast<std::chrono::milliseconds>(myclock::now());
    if (cur_time != old_time || tz != old_tz)
    {
        const auto cur_sec = std::chrono::floor<std::chrono::seconds>(cur_time);
        if (cur_sec != std::chrono::floor<std::chrono::seconds>(old_time) || tz != old_tz)
            // Date and time cost way more to format than the milliseconds, hence once per second only
        {
            constexpr const std::string_view TIMESTAMP_FMT = "{:%Y/%m/%d %H:%M:%S}.000";    // MS_DIGITS zeros to overwrite
            const auto tm_str = tz? std::format(TIMESTAMP_FMT, toLocalTime(tz, cur_sec)): std::format(TIMESTAMP_FMT, cur_sec);
            std::strcpy(YMDHMS, tm_str.c_str());
            ms_end = tm_str.size();
            old_tz = tz;
        }
        auto ms = (cur_time - cur_sec).count();
        for (auto i = ms_end; i > ms_end - MS_DIGITS; ms /= 10)
            YMDHMS[--i] = char('0' + ms % 10);

        old_time = cur_time;
    }
    return out <<YMDHMS;
}

std::ostream &logTrace(std::ostream &out, T_LocalZone tz)
/*! \param out Output stream to add trace(line prefix) to.
    \param tz Pointer to the time zone to convert system clock to. In case of **nullptr**, the timestamp will use system clock.
    \return \em out

    Log timestamp & thread id
*/
{
    return timestamp(out,tz) <<" tid" <<TID_ <<' ';
}

} // namespace bux
