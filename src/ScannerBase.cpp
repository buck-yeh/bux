#include "ScannerBase.h"
#include <charconv>         // std::from_chars()
#include <system_error>     // std::errc

namespace bux {

std::string escseq2str(std::string s)
{
    for (size_t pos =0; pos < s.size();)
    {
        uint32_t c;
        const size_t n = parseEscapeChar(s, c, pos);
        if (n > 1)
        {
            const auto ucstr = to_utf8(c);
            s.replace(pos, n, ucstr);
            pos += ucstr.size();
        }
        else
            ++pos;
    }
    return s;
}

bool isIdentifier(std::string_view s) noexcept
{
    const size_t end = skipIdentifier(s, 0);
    return end && end == s.size();
}

size_t parseEscapeChar(std::string_view s, uint32_t &c, size_t pos)
{
    const size_t n = s.size();
    if (pos >= n)
        throw std::runtime_error{"Pos " + std::to_string(pos) + " passes end of string"};

    auto i = pos;
    c = static_cast<unsigned char>(s[i++]);
    if (c != '\\' || i >= n)
        return i - pos;

    const auto cc = static_cast<unsigned char>(s[i++]);
    if (const auto esc = g_escapeLetters.find(char(cc)); esc != g_escapeLetters.npos)
    {
        c = static_cast<unsigned char>(g_escapedChars[esc]);
        return i - pos;
    }
    const bool hex = cc == 'x' || cc == 'u' || cc == 'U';
    if (hex || ('0' <= cc && cc <= '7'))
    {
        const auto start = s.data() + i - (hex? 0: 1); // An octal sequence starts from cc itself
        if (const auto [end, ec] = std::from_chars(start, s.data() + n, c, hex? 16: 8); end != start)
        {
            const auto len = size_t(end - s.data()) - pos;
            if (ec == std::errc::result_out_of_range)
                // All digits are consumed but c is left untouched, i.e. there is no value to return
                throw std::runtime_error{"Escape sequence " + std::string{s.substr(pos, len)} + " out of range"};

            return len;
        }
    }
    c = cc; // Wasted backslash
    return i - pos;
}

size_t skipIdentifier(std::string_view s, size_t pos) noexcept
{
    for (bool first = true; pos < s.size(); ++pos, first = false)
    {
        auto c = s[pos];
        if (!isascii(c) || c != '_' && !(first? isalpha(c): isalnum(c)))
            break;
    }
    return pos;
}

} //namespace bux
