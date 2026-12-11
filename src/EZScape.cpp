#include "EZScape.h"
#include "XException.h" // THROW_AS()
#include <cctype>       // std::isalnum()
#include <charconv>     // std::from_chars()
#include <cstring>      // std::strchr()

namespace bux {

//
//      Externals
//
std::string easy_escape(std::string_view src)
/*! Replacement of `curl_easy_escape()` in `curl` library
*/
{
    constexpr char HEX_DIGITS[] = "0123456789ABCDEF";
    std::string ret;
    ret.reserve(src.size());
    for (unsigned char c: src)
    {
        if (c && (std::isalnum(c) || std::strchr("-_.~", c)))
            ret += c;
        else
            ret.append({'%', HEX_DIGITS[c >> 4], HEX_DIGITS[c & 0xF]});
    }
    return ret;
}

std::string easy_unescape(std::string_view src)
/*! Replacement of `curl_easy_unescape()` in `curl` library
*/
{
    std::string ret;
    ret.reserve(src.size());
    for (size_t i = 0, n = src.size(); i < n;)
    {
        const char ch = src[i++];
        if (ch == '%')
        {
            // Convert the two hexadecimal digits after '%'
            unsigned t{};
            const auto p = src.data() + i;
            if (i + 2 <= n && std::from_chars(p, p+2, t, 16).ptr == p+2) // Both digits consumed
                ret += char(t);
            else
                THROW_AS(std::invalid_argument, "Invalid percent-encoded string.");

            i += 2;
        }
        else
            ret += ch;
    }
    return ret;
}

} //namespace bux
