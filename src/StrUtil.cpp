#ifdef _WIN32
    #include <windows.h>    // to evade "No Target Architecture" error
#endif
#include "StrUtil.h"
//------------------------------------------------------------------------
#include <cstring>          // strstr(), strlen()
#ifdef __APPLE__
    #include <TargetConditionals.h> // TARGET_OS_OSX
#endif
#ifdef _WIN32
    #include <processenv.h> // ExpandEnvironmentStringsA()
#elif __has_include(<wordexp.h>) && (!defined(__APPLE__) || TARGET_OS_OSX)
    // Bionic has no <wordexp.h>. Every Apple SDK has it, yet marks wordexp() unavailable anywhere but on macOS.
    #include <wordexp.h>    // wordexp(), wordfree(), WRDE_NOCMD, WRDE_NOSPACE
#else
    #define DISABLE_EXPAND_ENV_
#endif
#if __has_include(<cxxabi.h>)
    #include <cstdlib>      // free()
    #include <cxxabi.h>     // abi::__cxa_demangle()
#endif


namespace bux {

//
//      Functions
//
const char *ord_suffix(size_t i)
/*! \param [in] i Ordinal number
    \retval "st" if \em i == 1
    \retval "nd" if \em i == 2
    \retval "rd" if \em i == 3
    \retval "th" else
*/
{
    switch (i)
    {
    case 1:
        return "st";
    case 2:
        return "nd";
    case 3:
        return "rd";
    }
    return "th";
}

#ifndef DISABLE_EXPAND_ENV_
std::string expand_env(const char *s)
/*! \param [in] s Input string containing environment variables.
    \return Expanded string
    \exception std::runtime_error if \em s can't be expanded. Where wordexp() does the job, i.e. anywhere but
        on Windows, \em s must expand to exactly one word and command substitution is refused instead of executed.
*/
{
#ifdef _WIN32
    std::string ret(2048, '\0');
    while (const auto n = ExpandEnvironmentStringsA(s, ret.data(), DWORD(ret.size())))
    {
        if (n < ret.size())
            // Fit in with a spare byte, which the ANSI version may need even when n == size
        {
            ret.resize(std::strlen(ret.c_str()));
            return ret;
        }
        ret.resize(n + 1);
    }
#else
    wordexp_t p{};
    const auto err = wordexp(s, &p, WRDE_NOCMD);    // No shell command is ever run for $(...) or `...`
    std::string ret;
    bool done{};
    if (!err && p.we_wordc == 1)
    {
        ret = p.we_wordv[0];
        done = true;
    }
    if (!err || err == WRDE_NOSPACE)
        // Any other failure leaves p as it was, i.e. with nothing to free
        wordfree(&p);

    if (done)
        return ret;
#endif
    throw std::runtime_error(std::string("Fail to expand \"")+s+'"');
}
#endif //DISABLE_EXPAND_ENV_

std::string _HRTN(const char *originalName)
/*! \param [in] originalName Compiler mangled or expanded type name, depending on which compiler you are using.
    \return Human readable type name
*/
{
    std::string ret;
#if __has_include(<cxxabi.h>)
    int status;
    char *const name = abi::__cxa_demangle(originalName, NULL, NULL, &status);
    if (!status)
    {
        ret = name;
        free(name);
    }
    else
    {
        ret.assign(originalName).append(" with demangling error ") += std::to_string(status);
    }
#else
    struct C_KeyMap // POD
    {
        const char      *m_Key;
        const char      *m_Value;
    };
    static const C_KeyMap MAP[] ={
        {typeid(std::string).name(), "std::string"}
    };

    for (auto i: MAP)
    {
        std::string t;
        const char *cur = originalName;
        const char *const key = i.m_Key;
        for (const char *pos; *cur && (pos = strstr(cur,key)) != 0;)
        {
            if (cur < pos)
                t.append(cur, pos);

            t.append(i.m_Value);
            cur = pos + strlen(key);
            while (*cur == ' ') ++cur;
        }

        if (!t.empty())
        {
            if (*cur)
                t.append(cur);

            ret = t;
            originalName = ret.c_str();
        }
    }
    if (ret.empty())
        ret = originalName;
#endif
    return ret;
}

std::string OXCPT(const std::exception &e)
/*! \param [in] e Instance of std::exception descent
    \return Printable form with reason
*/
{
    return HRTN(e) + ": " + e.what();
}

} // namespace bux
