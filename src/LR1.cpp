#include "LR1.h"
#include "StrUtil.h"    // HRTN()
#include <algorithm>    // std::ranges::find()
#include <format>       // std::format()
#include <functional>   // std::cref()
#include <limits>       // std::numeric_limits<>
#include <ranges>       // std::views::drop()
#include <utility>      // std::exchange()

namespace {

//
//      In-Module Constants
//
constexpr auto g_noErrState = std::numeric_limits<bux::T_StateID>::max();   // m_ErrState when no syntax error is pending

} // namespace

namespace bux {
namespace LR1 {

//
//      Implement Classes
//
bool I_ParserPolicy::changeToken(T_LexID &, C_LexPtr &) const
{
    return false;
}

bool I_ParserPolicy::getTokenName(T_LexID, std::string &) const
{
    return false;
}

std::string I_ParserPolicy::printToken(T_LexID token) const
{
    std::string name;
    if (getTokenName(token, name))
        return name;

    return defaultTokenName(token);
}

C_Parser::C_Parser(const I_ParserPolicy &policy):
    m_Policy(policy),
    m_ErrState(g_noErrState),
    m_ShiftCountdown(0),
    m_Accepted(false)
{
}

void C_Parser::add(T_LexID token, unsigned line, unsigned col, I_LexAttr *unownedAttr)
{
    C_LexInfo   info;
    info.m_attr.assign(unownedAttr, true);
    info.m_pos = {m_CurSrc, line, col};

    C_StateStackLR1 unreadStack;
    add(token, info, unreadStack);
}

void C_Parser::add(T_LexID token, C_LexInfo &info, C_StateStackLR1 &unreadStack)
{
    size_t actionid;
Again:
    if (m_Accepted)
        onError(info, "Already accepted");

    actionid = m_Policy.action(currentState(), token);
    switch (actionid)
    {
    case ACTION_SHIFT:
        shift(token, info);
        if (m_ShiftCountdown && !--m_ShiftCountdown)
            std::exchange(m_OnPostShift, {})(); // Call and forget

        break;
    case ACTION_ACCEPT:
        if (m_OnPostShift)
        {
            m_ShiftCountdown = 0;
            std::exchange(m_OnPostShift, {})(); // Call and forget
        }
        if (!reduceOn(m_Policy.getAcceptId(), info))
            onError(info, "Reduction error on acception");

        m_Accepted = true;
        break;
    case ACTION_ERROR: // Error
        if (m_Policy.changeToken(token, info.m_attr))
            goto Again;

        if (m_ErrState == g_noErrState)
        {
            m_ErrState = currentState();
            m_ErrToken = token;
            m_ErrPos   = info.m_pos;
        }

        if (recover(token, info, unreadStack))
            // Recoverable
        {
            info.m_attr.assign(0, false);
            add(m_Policy.m_IdError, info, unreadStack);
        }
        else
            // Unrecoverable
        {
            auto out = std::format("Syntax error on state={} token={}", m_ErrState, m_Policy.printToken(m_ErrToken));
            if (auto *attr =info.m_attr.get())
                out.append(" of attr type ").append(HRTN(*attr));
            else
                out += " with null attr";

            if (m_CurStack.empty())
                out += "\nEmpty stack";
            else
            {
                out += std::format("\nStack[{}] Dump:", m_CurStack.size()-1);
                for (const auto &i: m_CurStack | std::views::drop(1))
                    out += std::format("\n({},{})\t{}\ts={}\tt={}",
                            i.m_pos.m_Line, i.m_pos.m_Col, i.m_attr?HRTN(*i):"", i.m_StateID, m_Policy.printToken(i.m_TokenID));
            }
            onError(m_ErrPos, out);
            if (token == TID_EOF)
                m_Accepted = true;
            else
            {
                panicRollback(unreadStack); // panic mode the cheapest
                m_ErrState = g_noErrState;
            }
        }
        break;
    default:
        if (actionid >= ACTION_REDUCE_MIN)
        {
            const size_t prodId = actionid - ACTION_REDUCE_MIN;
            if (reduceOn(prodId, info.m_pos))
            {
                m_ErrState = g_noErrState;
                goto Again;
            }
            onError(info, "Reduction error on production "+std::to_string(prodId));
        }
        else
            onError(info, "Unknown action id "+std::to_string(actionid));
    } // switch (actionid)

    // Consume unread
    if (!unreadStack.empty())
    {
       token = unreadStack.top().m_TokenID;
       info = unreadStack.top();
       unreadStack.pop();
       goto Again;
    }
}

T_StateID C_Parser::currentState() const
{
    if (m_CurStack.empty())
        return 0; // 0 is reserved as the ID of [ S' -> .S ]

    return m_CurStack.top().m_StateID;
}

void C_Parser::onError(const C_SourcePos &pos, std::string_view message)
{
    m_Policy.onError(*this, pos, message);
}

void C_Parser::panicRollback(C_StateStackLR1 &unreadStack)
{
    const auto finalSize = size_t(std::ranges::find(m_CurStack, m_Policy.m_IdError, &C_StateLR1::m_TokenID) - m_CurStack.begin());
    while (!unreadStack.empty())
    {
        m_CurStack.push(unreadStack.top());
        unreadStack.pop();
    }
    while (m_CurStack.size() > finalSize)
    {
        C_StateLR1 &top = m_CurStack.top();
        if (top.m_TokenID != m_Policy.m_IdError)
            unreadStack.push(top);

        m_CurStack.pop();
    }
}

bool C_Parser::recover(T_LexID token, C_LexInfo &info, C_StateStackLR1 &unreadStack)
{
    bool isLast = true;
    for (auto i = m_CurStack.size(); i; --i, isLast = false)
    {
        if (!isLast && m_CurStack[i].m_TokenID == m_Policy.m_IdError)
            // No crossing old m_Policy.m_IdError
            break;

        if (m_Policy.action(m_CurStack[i-1].m_StateID, m_Policy.m_IdError) != ACTION_ERROR)
        {
            if (!isLast && info.m_pos == m_CurStack[i].m_pos)
                // Total length of nonempty ungotten tokens is zero.
                continue;

            for (size_t j = i; j; --j, isLast = false)
            {
                if (m_CurStack[j-1].m_pos < (isLast?info.m_pos:m_CurStack[j].m_pos))
                    break;
                if (m_CurStack[j-1].m_TokenID == m_Policy.m_IdError)
                    return false;
            }

            auto &t = unreadStack.push();
            t.m_TokenID = token;
            static_cast<C_LexInfo &>(t) = info;
            while (m_CurStack.size() > i)
            {
                unreadStack.push(m_CurStack.top());
                m_CurStack.pop();
            }
            info.m_pos = unreadStack.top().m_pos;
            return true;
        }
    }
    return false;
}

bool C_Parser::reduceOn(size_t id, const C_SourcePos &pos)
{
    I_ParserPolicy::C_ReduceInfo ri;
    m_Policy.getReduceInfo(id, ri);
    if (m_CurStack.size() < ri.m_PopLength)
        return false;

    const auto base = m_CurStack.end() - ri.m_PopLength;
    C_LexInfo li;
    if (ri.m_Reduce)
    {
        const auto get_produced = [=,this,size=ri.m_PopLength](size_t n)->C_LexInfo& {
            if (n >= size)
                onError(pos, "Production["+std::to_string(id)+"] out of range "+std::to_string(n)+'/'+std::to_string(size));

            return base[n];
        };
        ri.m_Reduce(*this, std::cref(get_produced), li.m_attr); // std::cref() spares F_GetProduced a heap allocation
    }
    if (ri.m_PopLength)
    {
        li.m_pos = base->m_pos;
        m_CurStack.pop(ri.m_PopLength);
    }
    else
        li.m_pos = pos;

    shift(ri.m_ResultID, li);
    return true;
}

void C_Parser::reservePostShift(std::function<void()> calledOnce, unsigned shifts)
{
    m_ShiftCountdown = shifts;
    m_OnPostShift = std::move(calledOnce);
}

std::string_view C_Parser::setSource(std::string_view src)
{
    return std::exchange(m_CurSrc, src);
}

void C_Parser::shift(T_LexID token, C_LexInfo &info)
{
    const auto state = currentState();
    auto &t = m_CurStack.push();
    t.m_StateID = token != ROOT_NID? m_Policy.nextState(state, token): state;
    t.m_TokenID = token;
    static_cast<C_LexInfo&>(t) = info;
}

} // namespace LR1
} // namespace bux
