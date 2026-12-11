#include "XException.h"
#ifdef _WIN32
#include "AtomiX.h"     // buc::C_SpinLock
#include <atomic>       // std::atomic<>, std::atomic_flag
#include <stdlib.h>     // atexit()
#include <windows.h>
#endif

namespace {

#ifdef _WIN32
/*
    Use TLS API instead of __declspec(thread) because the latter doesn't work within dll.
*/
enum
{
    CATCH_SE_CALLED         = 1,
    USE_OLD_USER_SE_FIRST   = 2
};

DWORD TLSInd_FlagsSE = TLS_OUT_OF_INDEXES;
// The filter usrSEH() replaced. SetUnhandledExceptionFilter() serves the whole process, hence one for all threads.
std::atomic<LPTOP_LEVEL_EXCEPTION_FILTER> g_oldHook;

#if defined(_MSC_VER)
void __cdecl TLSInd_Free()
#else
void TLSInd_Free()
#endif
{
    TlsFree(TLSInd_FlagsSE);
    TLSInd_FlagsSE = TLS_OUT_OF_INDEXES;
}

LONG WINAPI usrSEH(_EXCEPTION_POINTERS *pInfo)
{
    LONG ret = EXCEPTION_CONTINUE_SEARCH;
    if (size_t(TlsGetValue(TLSInd_FlagsSE)) &USE_OLD_USER_SE_FIRST)
    {
        if (const auto oldHook = g_oldHook.load())
            ret =oldHook(pInfo);
    }

    if (EXCEPTION_CONTINUE_SEARCH == ret)
    {
        if (const auto er =pInfo->ExceptionRecord)
            RUNTIME_ERROR("code 0x{:x}, flags 0x{:x}, extra {}, ip {}, arg#{:x}",
                er->ExceptionCode,
                er->ExceptionFlags,
                static_cast<void*>(er->ExceptionRecord),
                static_cast<void*>(er->ExceptionAddress),
                er->NumberParameters);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

} // namespace

namespace bux {

//
//      Functions
//
#ifdef _WIN32
void catchSE(bool useOldHookFirst)
/*! \param [in] useOldHookFirst Call the previous exception filter first whenever
     SE occurs.

    The first call for a given thread hooks a home-made exception filter, which
    throws a std::exception-derived object instead of crashing the program by SE.
    Subsequent calls will not change anything.

    The filter serves every thread of the process, and so does the previous filter
    it replaced. Only \em useOldHookFirst is kept per thread.
*/
{
    if (TLS_OUT_OF_INDEXES == TLSInd_FlagsSE)
    {
        static std::atomic_flag lock = ATOMIC_FLAG_INIT;
        C_SpinLock       _(lock);
        if (TLS_OUT_OF_INDEXES == TLSInd_FlagsSE)
        {
            TLSInd_FlagsSE  = TlsAlloc();
            atexit(TLSInd_Free);
        }
    }

    if (!TlsGetValue(TLSInd_FlagsSE))
    {
        if (const auto old_hook = SetUnhandledExceptionFilter(usrSEH); old_hook != usrSEH)
            // Getting usrSEH back means it is hooked already: never take our own filter for the previous one
            g_oldHook = old_hook;

        size_t flags = CATCH_SE_CALLED;
        if (useOldHookFirst)
            flags |= USE_OLD_USER_SE_FIRST;

        TlsSetValue(TLSInd_FlagsSE, LPVOID(flags));
    }
}
#endif

} // namespace bux
