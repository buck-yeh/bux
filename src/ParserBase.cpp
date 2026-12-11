#include "ParserBase.h"
//----------------------------------------------------------
#include <format>       // std::format()
#include <ostream>      // std::ostream

namespace bux {

//
//      Implement Classes
//
void C_ParserLogCount::log(E_LogLevel ll, const C_SourcePos &pos, std::string_view message)
{
    ++m_count.at(ll);
    println(std::format("{} {}: {}", toStr(pos), g_logLevelNames[ll], message));
}

std::string C_ParserLogCount::toStr(const C_SourcePos &pos) const
{
    if (pos.m_Source.empty())
        return std::format("({},{})", pos.m_Line, pos.m_Col);
    else
        return std::format("{}@({},{})", pos.m_Source, pos.m_Line, pos.m_Col);
}

void C_ParserOStreamCount::println(const std::string &line)
{
    m_out <<line <<'\n';
}

//
//      Functions
//
std::string defaultTokenName(T_LexID token)
/*! \param [in] token Token id which the parser policy doesn't name
    \return Printable form of \em token shared by all parsers
*/
{
    switch (token)
    {
    case TID_EOF:
        return "bux::TID_EOF";
    case ROOT_NID:
        return "<@> aka bux::ROOT_NID";
    default:
        if (token >= TOKENGEN_LB)
            return std::format("bux::TOKENGEN_LB+{}", token - TOKENGEN_LB);

        auto out = std::format("0x{:x}", token);
        if (token < 0x80)
            // ASCII
            out.append(" or \'").append(asciiLiteral(token)) += '\'';

        return out;
    }
}

} //namespace bux
