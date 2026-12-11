#include "GLR.h"
#include "StrUtil.h"    // HRTN()
#include <format>       // std::format()
#include <functional>   // std::cref()
#include <memory>       // std::make_shared<>()
#include <utility>      // std::exchange(), std::move()

namespace bux {
namespace GLR {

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

C_Parser::C_Parser(const I_ParserPolicy &policy): m_policy(policy)
{
}

C_Parser::C_Parser(C_Parser &root, const C_StateLR1Ptr &nestedTop):
    m_policy(root.m_policy),
    m_userData(root.m_userData)
{
    m_curTops.emplace_back(nestedTop);
}

void C_Parser::add(T_LexID token, unsigned line, unsigned col, I_LexAttr *unownedAttr)
{
    C_LexInfo   info;
    info.m_attr.reset(unownedAttr);
    info.m_pos = {m_srcPath, line, col};

    if (!m_accepted.empty())
        onError(info, "Already accepted");

    std::vector<T_Reduced> reduced;
    C_StateLR1Ptrs  nextTops;
Again:
    C_StateLR1Ptrs  curTops{m_curTops};
    auto start_pending = !m_added;  // Nothing consumed so far - the empty stack, i.e. the starting state, is yet to be tried
    while (!reduced.empty() || !curTops.empty() || start_pending)
    {
        start_pending = false;

        C_StateLR1Ptr iTop;
        F_OncePostShift iPostShift;
        if (!reduced.empty())
        {
            std::tie(iTop,iPostShift) = std::move(reduced.back());
            reduced.pop_back();
        }
        else if (!curTops.empty())
        {
            iTop = std::move(curTops.back());
            curTops.pop_back();
        }
        const auto fromState = state(iTop);
        for (auto j: m_policy.action(fromState, token))
            switch (j)
            {
            case ACTION_SHIFT:
                {
                    auto t = std::make_shared<C_StateLR1>();
                    t->m_prev = iTop;
                    t->m_StateID = m_policy.nextState(fromState, token);
                    t->m_TokenID = token;
                    static_cast<C_LexInfo&>(*t) = info;
                    if (!iPostShift)
                        nextTops.emplace_back(std::move(t));
                    else
                    {
                        C_Parser nestedGLR{*this, t};
                        iPostShift(nestedGLR);
                        nextTops.insert(nextTops.end(), nestedGLR.m_curTops.begin(), nestedGLR.m_curTops.end());
                        m_accepted.insert(m_accepted.end(), nestedGLR.m_accepted.begin(), nestedGLR.m_accepted.end());
                    }
                }
                break;
            case ACTION_ACCEPT:
                if (!iPostShift)
                {
                    if (auto ret = reduceOn(m_policy.getAcceptId(), iTop, info))
                        m_accepted.push_back(std::move(ret->first)); // ret->second not checked
                    else
                        onError(info, "Reduction error on acception");
                }
                else
                {
                    C_Parser nestedGLR{*this, iTop};
                    iPostShift(nestedGLR);
                    m_accepted.insert(m_accepted.end(), nestedGLR.m_curTops.begin(), nestedGLR.m_curTops.end());

                    if (!nestedGLR.m_accepted.empty())
                        onError(info, "Doubly accepted");
                }
                break;
            default:
                if (j >= ACTION_REDUCE_MIN)
                {
                    const size_t prodId = j - ACTION_REDUCE_MIN;
                    if (auto ret = reduceOn(prodId, iTop, info))
                    {
                        if (ret->second)
                            reduced.emplace_back(std::move(*ret));
                        else
                            curTops.emplace_back(std::move(ret->first));
                    }
                    else
                        onError(info, "Reduction error on production "+std::to_string(prodId));
                }
                else
                    onError(info, "Unknown action id "+std::to_string(j));
            }
    }
    if (nextTops.empty() && m_accepted.empty())
        // No action - Try recovery coups or claim error
    {
        if (m_policy.changeToken(token, info.m_attr))
            goto Again;

        auto out = "Syntax error on token=" + m_policy.printToken(token);
        if (auto *attr = info.m_attr.get())
            out.append(" of attr type ").append(HRTN(*attr));
        else
            out += " with null attr";

        if (const auto n = m_curTops.size())
        {
            out += "\nStack dump";
            if (n > 1)
                out += std::format(" on {} paths", n);

            out += ':';
            size_t ind{};
            for (auto i: m_curTops)
            {
                out += std::format("\nPath[{}]:", ind++);
                while (i)
                {
                    out += std::format("\n({},{})\t", i->m_pos.m_Line, i->m_pos.m_Col);
                    if (i->m_attr)
                        out += HRTN(*i->m_attr);

                    out += std::format("\ts={}\tt={}", i->m_StateID, m_policy.printToken(i->m_TokenID));
                    i = i->m_prev;
                }
            }
        }
        return onError(info, out);
    }
    m_added = true;
    m_curTops.swap(nextTops);
}

void C_Parser::eachAccepted(std::function<void(C_LexPtr &)> apply)
{
    for (auto &i: m_accepted)
        apply(i->m_attr);
}

void C_Parser::onError(const C_SourcePos &pos, std::string_view message)
{
    m_policy.onError(*this, pos, message);
}

auto C_Parser::reduceOn(size_t id, C_StateLR1Ptr iTop, const C_SourcePos &pos) -> std::optional<T_Reduced>
{
    I_ParserPolicy::C_ReduceInfo ri;
    m_policy.getReduceInfo(id, ri);
    C_StateLR1Ptrs arr;
    const size_t size = ri.m_PopLength;
    arr.reserve(size);
    while (arr.size() < size)
    {
        if (!iTop)
            return {};

        arr.emplace_back(iTop);
        iTop = iTop->m_prev;
    }

    auto r = std::make_shared<C_StateLR1>();
    F_OncePostShift ps;
    if (ri.m_Reduce)
    {
        const auto get_produced = [&](size_t n)->C_LexInfo& {
            if (n >= size)
                onError(pos, "Production["+std::to_string(id)+"] out of range "+std::to_string(n)+'/'+std::to_string(size));

            return *arr.rbegin()[int(n)];
        };
        ri.m_Reduce(*this, std::cref(get_produced), r->m_attr, ps); // std::cref() spares F_GetProduced a heap allocation
    }

    r->m_pos = size? arr.back()->m_pos: pos;
    const auto curStateId = state(iTop);
    r->m_prev = std::move(iTop);
    r->m_StateID = ri.m_ResultID != ROOT_NID? m_policy.nextState(curStateId, ri.m_ResultID): curStateId;
    r->m_TokenID = ri.m_ResultID;
    return std::optional<T_Reduced>{std::in_place, std::move(r), std::move(ps)};
}

std::string_view C_Parser::setSource(std::string_view src)
{
    return std::exchange(m_srcPath, src);
}

T_StateID C_Parser::state(C_StateLR1Ptr &p)
{
    return p? p->m_StateID: decltype(p->m_StateID){};
}

} // namespace GLR
} // namespace bux
