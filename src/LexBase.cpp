#include "LexBase.h"
#include "UnicodeCvt.h" // bux::C_UnicodeIn
#include <cctype>       // isprint()
#include <cstring>      // strchr()

namespace {

using namespace bux;

//
//      Functions
//
void appendAsciiLiteral(uint32_t utf32, std::string &dst)
{
    if (utf32 >= 0x100U)
        dst += to_utf8(utf32);
    else if (isprint(int(utf32)))
    {
        if (strchr("\\\'\"", int(utf32)))
            dst += '\\';

        dst += char(utf32);
    }
    else if (const auto esc = g_escapedChars.find(char(utf32)); esc != g_escapedChars.npos)
        dst.append({'\\', g_escapeLetters[esc]});
    else
    {
        dst += "\\x";
        addAsHex(dst, utf32);
    }
}

}

namespace bux {

//
//      Functions
//
bool operator==(const C_SourcePos &a, const C_SourcePos &b) noexcept
{
    return  a.m_Col == b.m_Col &&
            a.m_Line == b.m_Line &&
            a.m_Source == b.m_Source;
}

bool operator<(const C_SourcePos &a, const C_SourcePos &b) noexcept
{
    if (a.m_Source == b.m_Source)
        return  a.m_Line < b.m_Line || a.m_Line == b.m_Line && a.m_Col < b.m_Col;

    return false;
}

std::string asciiLiteral(uint32_t utf32)
{
    std::string ret;
    appendAsciiLiteral(utf32, ret);
    return ret;
}

std::string asciiLiteral(std::string_view utf8)
{
    C_UnicodeIn             uin{utf8};
    std::string             ret;
    T_Utf32                 u32;
    while (const auto t = uin.get(u32))
    {
        if (t > 0)
            appendAsciiLiteral(u32, ret);
        else
            // On error
            throw std::runtime_error{"C_UnicodeIn::get() error " + std::to_string(t)};
    }
    return ret;
}

void addAsHex(std::string &dst, uint32_t ch32)
{
    static constexpr const char HEX[]{"0123456789abcdef"};
    if (const auto upper = ch32 >> 8)
        // Two digits per byte, the most significant byte first
        addAsHex(dst, upper);

    dst += HEX[(ch32 >> 4) & 0xf];
    dst += HEX[ch32 & 0xf];
}

//
//      Implement Classes
//
I_LexAttr::~I_LexAttr() {}

C_IntegerLex::C_IntegerLex(std::string_view numstr, int _radix) noexcept:
    m_numStr(numstr), m_radix(_radix)
{
}

void C_IntegerLex::negate()
{
    m_numStr.insert(std::string::size_type(), 1, '-');
}

void C_IntegerLex::prependPlus()
{
    m_numStr.insert(std::string::size_type(), 1, '+');
}

long long C_IntegerLex::value_() const
{
    size_t end;
    auto ret = std::stoll(m_numStr, &end, m_radix);
    if (end < m_numStr.size())
        throw std::runtime_error{"Not entirely number " + m_numStr};

    return ret;
}

} //namespace bux
