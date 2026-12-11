#pragma once

#include <algorithm>    // std::max(), std::ranges::merge()
#include <concepts>     // std::integral<>
#include <iterator>     // std::input_iterator<>, std::iter_reference_t<>, std::back_inserter()
#include <limits>       // std::numeric_limits<>
#include <ostream>      // std::basic_ostream<>
#include <stdexcept>    // std::runtime_error
#include <utility>      // std::pair<>, std::swap()
#include <vector>       // std::vector<>

namespace bux {

//
//      Types
//
template<class T>
concept IntervalPt = std::integral<T> && !std::same_as<char,T>;

template<IntervalPt T>
class C_Intervals
{
public:

    // Types
    typedef std::pair<T,T> value_type;
    typedef typename std::vector<value_type>::const_iterator const_iterator;

    // Ctors
    C_Intervals() = default;
    C_Intervals(T id);
    C_Intervals(value_type i);
    C_Intervals(T start, T end): C_Intervals(value_type(start, end)) {}
    template<std::input_iterator I, class T_Elem = std::remove_cvref_t<std::iter_reference_t<I>>>
    C_Intervals(I start, I end) requires std::same_as<char, T_Elem>
    {
        while (start != end)
            operator|=(T(*start++)); // The cast can be an undefined behavior but I don't care for now.
    }
    template<std::input_iterator I, class T_Elem = std::remove_cvref_t<std::iter_reference_t<I>>>
    C_Intervals(I start, I end) requires
        std::same_as<value_type, T_Elem> ||
        (   // Every T_Elem value fits in T. std::in_range() can't tell for bool & character types.
            IntervalPt<T_Elem> &&
            std::numeric_limits<T_Elem>::digits <= std::numeric_limits<T>::digits &&
            (std::numeric_limits<T>::is_signed || !std::numeric_limits<T_Elem>::is_signed)
        )
    {
        while (start != end)
            if constexpr (IntervalPt<T_Elem>)
                operator|=(T(*start++));    // Explicitly, as some compilers frown on mixing character types
            else
                operator|=(*start++);
    }

    // Nonvirtuals - Assignments
    void operator|=(const C_Intervals &other);
    void operator&=(const C_Intervals &other);
    void operator-=(const C_Intervals &other);
    bool operator==(const C_Intervals &other) const = default;

    // Nonvirtuals - Immutables
    const_iterator begin() const    { return m_Intervals.begin(); }
    const_iterator end() const      { return m_Intervals.end(); }
    bool empty() const              { return m_Intervals.empty(); }
    size_t size() const             { return m_Intervals.size(); }

    // Nonvirtuals - Mutables
    void complement();
    void swap(C_Intervals &other) { m_Intervals.swap(other.m_Intervals); }

private:

    // Data
    std::vector<value_type> m_Intervals;
};

//
//      Function Templates
//
template<IntervalPt T, class charT, class traits=std::char_traits<charT>>
std::basic_ostream<charT,traits> &
operator<<(std::basic_ostream<charT,traits> &out, const C_Intervals<T> &x)
{
    bool first =true;
    for (auto i: x)
    {
        out <<(first?"{[":", [") <<i.first <<',' <<i.second <<']';
        first =false;
    }
    if (first)
        out <<'{';

    return out <<'}';
}

//
//      Implement Class Templates
//
template<IntervalPt T>
C_Intervals<T>::C_Intervals(T id)
{
    m_Intervals.emplace_back(id, id);
}

template<IntervalPt T>
C_Intervals<T>::C_Intervals(value_type i)
{
    if (i.first > i.second)
        throw std::runtime_error{'('+std::to_string(i.first)+','+std::to_string(i.second)+')'};

    m_Intervals.emplace_back(i);
}

template<IntervalPt T>
void C_Intervals<T>::operator|=(const C_Intervals<T> &other)
{
    decltype(m_Intervals) merged, dst;
    merged.reserve(m_Intervals.size() + other.m_Intervals.size());
    std::ranges::merge(m_Intervals, other.m_Intervals, std::back_inserter(merged));
    for (const auto &i: merged)
        if (!dst.empty() && (dst.back().second >= i.first || T(dst.back().second + 1) == i.first))
            // Overlapped or adjacent
            dst.back().second = std::max(dst.back().second, i.second);
        else
            dst.emplace_back(i);

    dst.swap(m_Intervals);
}

template<IntervalPt T>
void C_Intervals<T>::operator&=(const C_Intervals<T> &other)
{
    decltype(m_Intervals) dst;
    const_iterator ia = other.m_Intervals.begin();
    const_iterator ea =other.m_Intervals.end();
    const_iterator ib =m_Intervals.begin();
    const_iterator eb =m_Intervals.end();

    while (ia != ea && ib != eb)
    {
        if (ia->first > ib->first)
        {
            std::swap(ia, ib);
            std::swap(ea, eb);
        }
        // ia->first <= ib->first for sure
        if (ia->second >= ib->second)
            // (*ib) devoured
            dst.emplace_back(*ib++);
        else if (ia->second < ib->first)
            // (*ia) and (*ib) disjointed
            ++ia;
        else
            // ia->first <= ib->first <= ia->second < ib->second
        {
            dst.emplace_back(ib->first, ia->second);
            ++ia;
        }
    }
    dst.swap(m_Intervals);
}

template<IntervalPt T>
void C_Intervals<T>::operator-=(const C_Intervals<T> &other)
{
    auto ib =other.m_Intervals.begin(),
         eb =other.m_Intervals.end();

    for (auto ia =m_Intervals.begin(); ia != m_Intervals.end() && ib != eb;)
    {
        if (ib->second < ia->first)
        {
            ++ib;
            continue;
        }

        // ib->first <= ib->second
        // ia->first <= ib->second
        // ia->first <= ia->second
        if (ib->first <= ia->first)
        {
            if (ia->second <= ib->second)
                // (*ia) devoured by (*ib)
                ia = m_Intervals.erase(ia);
            else
                // LB of (*ia) is increased
            {
                ia->first = ib->second +1;
                ++ib;
            }
        }
        else // ib->first > ia->first
        {
            if (ia->second <= ib->second)
            {
                if (ia->second >= ib->first)
                    ia->second = ib->first -1;

                ++ia;
            }
            else // ia->second > ib->second
            {
                ia = m_Intervals.insert(ia, value_type(ia->first, ib->first-1));
                (++ia)->first = ib->second +1;
                ++ib;
            }
        }
    } // for (auto ia =m_Intervals.begin(); ia != m_Intervals.end() && ib != eb;)
}

template<IntervalPt T>
void C_Intervals<T>::complement()
{
    using C_Limits = std::numeric_limits<T>;
    decltype(m_Intervals) dst;
    auto lb = C_Limits::min();  // Lower bound of the next gap
    for (const auto &i: m_Intervals)
    {
        if (lb < i.first)
            dst.emplace_back(lb, T(i.first - 1));

        if (i.second == C_Limits::max())
            // No gap follows
        {
            dst.swap(m_Intervals);
            return;
        }
        lb = T(i.second + 1);
    }
    dst.emplace_back(lb, C_Limits::max());
    dst.swap(m_Intervals);
}

} // namespace bux
