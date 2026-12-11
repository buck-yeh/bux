#include "ParaLog.h"
#include <mutex>        // std::lock_guard<>, std::unique_lock<>, std::adopt_lock
#include <utility>      // std::move()

namespace bux {

//
//      Class Implementation
//
auto C_ParaLog::C_NodeArrayProxy::operator[](size_t i) const -> C_NodeProxy
{
    std::lock_guard _{*m_lock};
    return create_proxy(i < m_nodePart->m_filteredNodes.size()?
        m_nodePart->m_filteredNodes.at(i).second:
        m_nodePart->m_elseNode);
}

auto C_ParaLog::C_NodeArrayProxy::create_proxy(C_NodePtr &holder) const -> C_NodeProxy
{
    if (!holder)
        holder = std::make_unique<C_Node>();

    return {*m_lock, *holder};
}

auto C_ParaLog::C_NodeArrayProxy::matchedNone() const -> C_NodeProxy
{
    std::lock_guard _{*m_lock};
    return create_proxy(m_nodePart->m_elseNode);
}

void C_ParaLog::C_LockedNode::create_from(const C_Node &node, const std::function<std::ostream*(I_ReenterableLog&)> &to_log)
{
    for (auto &i: node.m_loggers)
    {
        if (const auto ret = to_log(*i))
            m_loggers.emplace_back(C_UsedLog{i.get()}, ret);
    }
    m_partitions.reserve(node.m_partitions.size());
    for (auto &i: node.m_partitions)
    {
        auto &dstPart = m_partitions.emplace_back();
        dstPart.m_filteredNodes.reserve(i.m_filteredNodes.size());
        for (auto &j: i.m_filteredNodes)
        {
            auto &dst_node = dstPart.m_filteredNodes.emplace_back(C_LockedFilteredNode{j.first, {}}).m_node;
            if (j.second)
                dst_node.create_from(*j.second, to_log);
        }

        if (i.m_elseNode)
            dstPart.m_elseNode.create_from(*i.m_elseNode, to_log);
        if (dstPart.m_elseNode.empty())
            while (!dstPart.m_filteredNodes.empty() && dstPart.m_filteredNodes.back().m_node.empty())
                dstPart.m_filteredNodes.pop_back();
        if (dstPart.empty())
            m_partitions.pop_back();
    }
}

void C_ParaLog::C_LockedNode::log(std::string_view s, bool flush)
/*! Loggers of the unmatched branches stay used until this node is destroyed.
*/
{
    for (auto &i: m_loggers)
    {
        *i.second <<s;
        i.first.release()->unuseLog(flush);
    }
    for (auto &i: m_partitions)
    {
        auto matched = &i.m_elseNode;
        for (auto &j: i.m_filteredNodes)
            if (j.m_accept(s))
            {
                matched = &j.m_node;
                break;
            }

        matched->log(s, flush);
    }
}

std::ostream *C_ParaLog::lockLog(const std::function<std::ostream*(I_ReenterableLog&)> &to_log)
{
    std::unique_lock lock{m_lock};
    C_LockedNode node;
    node.create_from(m_root, to_log);
    if (node.empty())
        return nullptr;

    auto &dst = m_lockedStack.emplace_back();
    dst.first = std::move(node);
    (void)lock.release(); // Stay locked until unlockLog()
    return &dst.second;
}

std::ostream *C_ParaLog::lockLog()
{
    return lockLog([](auto &child){ return child.useLog(); });
}

std::ostream *C_ParaLog::lockLog(E_LogLevel ll)
{
    return lockLog([ll](auto &child){ return child.useLog(ll); });
}

void C_ParaLog::unlockLog(bool flush)
{
    std::lock_guard _{m_lock, std::adopt_lock};
    const struct C_Popper   // Even if log() throws
    {
        decltype(m_lockedStack) &m_stack;
        ~C_Popper() { m_stack.pop_back(); } // Loggers of the unmatched branches are unused with it
    } popper{m_lockedStack};
    auto &back = m_lockedStack.back();
    back.first.log(back.second.view(), flush);
}

} // namespace bux
