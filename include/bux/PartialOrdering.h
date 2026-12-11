#pragma once

#include <algorithm>    // std::ranges::any_of(), std::ranges::find()
#include <concepts>     // std::constructible_from<>, std::equality_comparable<>, std::invocable<>
#include <iterator>     // std::advance()
#include <list>         // std::list<>
#include <utility>      // std::move(), std::pair<>

namespace bux {

//
//      Types
//
enum E_MakeLinearPolicy
{
    MLP_BREADTH_FIRST,
    MLP_DEPTH_FIRST
};

template<std::equality_comparable T>
class C_PartialOrdering
/*! \e DEFINITIONs:
    Let R be a partial ordering and aRb. Then a is said to be "left-related"
    to b, and similarly b is "right-related" to a. If no x in fld R satisfies
    xRa, a is said to be a "leftmost" in R. "Rightmost" is defined similarly.
*/
{
public:

    // Types
    typedef std::list<T> C_ValList;

    // Nonvirtuals
    template<class T1, class T2>
    [[nodiscard]]bool addOrder(T1 a, T2 b);
        // Return true if given order (a,b) is successfully added
    template<class T2>
    bool anyLeft(const T2 &R) const;
    template<class T2>
    bool anyRight(const T2 &L) const;
    void clear()                        { m_Relation.clear(); }
    std::size_t depthToLeft(T t) const;
        // Return 0 for the leftmosts.
    bool empty() const { return m_Relation.empty(); }
    template<class T2, class F>
    void getRelated(T2 L, F R, std::size_t maxDepth = 0) const requires std::constructible_from<T,T2> && std::invocable<F,T>;
    template<class F>
    void getRelated(C_ValList L, F R, std::size_t maxDepth = 0) const requires std::invocable<F,T>;
    template<class F, class T2>
    void getRelated(F L, T2 R, std::size_t maxDepth = 0) const requires std::constructible_from<T,T2> && std::invocable<F,T>;
    template<class F>
    void getRelated(F L, C_ValList R, std::size_t maxDepth = 0) const requires std::invocable<F,T>;
    template<class F>
    void makeLinear(F apply, E_MakeLinearPolicy policy = MLP_BREADTH_FIRST) const requires std::invocable<F,T>;
    bool related(const T &a, const T &b) const;

private:

    // Data
    std::list<std::pair<T,T>>   m_Relation;

    // Nonvirtuals
    C_ValList collectRelated(C_ValList from, T std::pair<T,T>::*key, T std::pair<T,T>::*value, std::size_t maxDepth) const;
    void pruneLeftmost(C_ValList &l, const C_ValList &r) const;
};

//
//      Function Templates
//
template<class C, class T>
void addUnique(C &c, T &&value)
{
    for (auto &i: c)
        if (i == value)
            return;

    c.emplace_back(std::forward<T>(value));
}

//
//      Implement Class Templates
//
template<std::equality_comparable T>
template<class T1, class T2>
bool C_PartialOrdering<T>::addOrder(T1 a, T2 b)
{
    if (a == b)
        return false;

    if (related(b, a))
        // Looping
        return false;

    for (auto &i: m_Relation)
        if (a == i.first && b == i.second)
            // Already added
            return true;

    m_Relation.emplace_back(a, b);
    return true;
}

template<std::equality_comparable T>
std::size_t C_PartialOrdering<T>::depthToLeft(T t) const
{
    std::size_t ret =0;
    for (auto &i: m_Relation)
        if (t == i.second)
        {
            const std::size_t cur = depthToLeft(i.first) +1;
            if (cur > ret)
                ret = cur;
        }
    return ret;
}

template<std::equality_comparable T>
template<class T2>
bool C_PartialOrdering<T>::anyLeft(const T2 &R) const
{
    return std::ranges::any_of(m_Relation, [&R](auto &i){ return i.second == R; });
}

template<std::equality_comparable T>
template<class T2>
bool C_PartialOrdering<T>::anyRight(const T2 &L) const
{
    return std::ranges::any_of(m_Relation, [&L](auto &i){ return L == i.first; });
}

template<std::equality_comparable T>
template<class T2, class F>
void C_PartialOrdering<T>::getRelated(T2 L, F R, std::size_t maxDepth) const requires std::constructible_from<T,T2> && std::invocable<F,T>
{
    getRelated(C_ValList{T(std::forward<T2>(L))}, R, maxDepth); // {1, L} would be a 2-element list for arithmetic T
}

template<std::equality_comparable T>
template<class F, class T2>
void C_PartialOrdering<T>::getRelated(F L, T2 R, std::size_t maxDepth) const requires std::constructible_from<T,T2> && std::invocable<F,T>
{
    getRelated(L, C_ValList{T(std::forward<T2>(R))}, maxDepth); // {1, R} would be a 2-element list for arithmetic T
}

template<std::equality_comparable T>
template<class F>
void C_PartialOrdering<T>::getRelated(C_ValList L, F R, std::size_t maxDepth) const requires std::invocable<F,T>
{
    for (auto &i: collectRelated(std::move(L), &std::pair<T,T>::first, &std::pair<T,T>::second, maxDepth))
        R(i);
}

template<std::equality_comparable T>
template<class F>
void C_PartialOrdering<T>::getRelated(F L, C_ValList R, std::size_t maxDepth) const requires std::invocable<F,T>
{
    for (auto &i: collectRelated(std::move(R), &std::pair<T,T>::second, &std::pair<T,T>::first, maxDepth))
        L(i);
}

template<std::equality_comparable T>
auto C_PartialOrdering<T>::collectRelated(C_ValList from, T std::pair<T,T>::*key, T std::pair<T,T>::*value, std::size_t maxDepth) const -> C_ValList
/*! \param [in] from Nodes to start with
    \param [in] key Member of relation pair to match nodes in \em from
    \param [in] value Member of relation pair to collect as related
    \param [in] maxDepth Max count of relations to follow, 0 for unlimited
    \return Related nodes in the order of discovery
*/
{
    std::size_t oldSize = 0;
    C_ValList dst;
    for (std::size_t depth = 0; !maxDepth || depth < maxDepth; ++depth)
    {
        for (auto &i: m_Relation)
            for (auto &j: from)
                if (j == i.*key)
                    addUnique(dst, i.*value);

        if (oldSize == dst.size())
            break;

        auto iDst = dst.begin();
        std::advance(iDst, oldSize);
        from.assign(iDst, dst.end());
        oldSize = dst.size();
    }
    return dst;
}

template<std::equality_comparable T>
template<class F>
void C_PartialOrdering<T>::makeLinear(F apply, E_MakeLinearPolicy policy) const requires std::invocable<F,T>
{
/*! \param [in] apply Node visitor.
    \param [in] policy How to serialize the lattice ? Breadth first or depth first.

    [Excerpt from <a href="https://en.wikipedia.org/wiki/Topological_sorting" target="_blank">here</a>]
    The usual algorithm for topological sorting has running time linear in the
    number of nodes plus the number of edges (<tt>O(|V|+|E|)</tt>). It uses depth-first
    search. First, find a list of "start nodes" which have no incoming edges and
    insert them into a queue Q. Then,

    \code
    while Q is nonempty do
        remove a node n from Q
        output n
        for each node m with an edge e from n to m do
            remove edge e from the graph
            if m has no other incoming edges then
                insert m into Q \endcode

    If this algorithm terminates without outputting all the nodes of the graph,
    it means the graph has at least one cycle and therefore is not a
    <a href="http://en.wikipedia.org/wiki/Directed_acyclic_graph" target="_blank">DAG</a>,
    so the algorithm can report an error.
*/
    C_ValList   q, r;
    auto        mapping = m_Relation;
    for (auto &i: mapping)
    {
        addUnique(q, i.first);
        addUnique(r, i.second);
    }
    pruneLeftmost(q, r);

    while (!q.empty())
    {
        const T t =q.front();
        q.pop_front();
        apply(t);

        C_ValList l;
        r.clear();
        for (auto i = mapping.begin(), end = mapping.end(); i != end;)
        {
            if (t == i->first)
            {
                addUnique(l, i->second);
                i = mapping.erase(i);
            }
            else
            {
                addUnique(r, i->second);
                ++i;
            }
        }

        pruneLeftmost(l, r);
        q.splice(policy == MLP_DEPTH_FIRST? q.begin(): q.end(), l);
    }
}

template<std::equality_comparable T>
void C_PartialOrdering<T>::pruneLeftmost(C_ValList &l, const C_ValList &r) const
{
    l.remove_if([&r](const T &t){ return std::ranges::find(r, t) != r.end(); });
}

template<std::equality_comparable T>
bool C_PartialOrdering<T>::related(const T &a, const T &b) const
{
    for (auto &i: m_Relation)
        if (a == i.first)
        {
            if (i.second == b)
                // aRb
                return true;

            if (related(i.second, b))
                // aRt && tRb
                return true;
        }
    return false;
}

} // namespace bux
