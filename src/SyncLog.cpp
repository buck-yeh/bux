#include "SyncLog.h"
#include <mutex>        // std::lock_guard<>, std::unique_lock<>, std::adopt_lock
#include <ostream>      // std::ostream

namespace bux {

//
//      Implement Classes
//
std::ostream *C_SyncLogger::lockLog()
/*! \return the std::ostream representitive of the locked logger

    Lock the logger without log level, for prefix-less log lines
*/
{
    std::unique_lock lock{m_lock};
    const auto ret = m_impl.useLog();
    if (ret) [[likely]]
        (void)lock.release(); // Stay locked until unlockLog()

    return ret;
}

std::ostream *C_SyncLogger::lockLog(E_LogLevel ll)
/*! \param [in] ll Log level
    \return the std::ostream representitive of the locked logger

    Lock the logger with log level, for prefixed log lines
*/
{
    std::unique_lock lock{m_lock};
    const auto ret = m_impl.useLog(ll);
    if (ret) [[likely]]
        (void)lock.release(); // Stay locked until unlockLog()

    return ret;
}

void C_SyncLogger::unlockLog(bool flush)
/*! \param [in] flush Indicating if the logger should flush upon unlock.

    Unlock the logger, with or without log level.
*/
{
    std::lock_guard _{m_lock, std::adopt_lock};
    m_impl.unuseLog(flush);
}

} // namespace bux
