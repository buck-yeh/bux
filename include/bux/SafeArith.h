#pragma once

#include <limits>       // std::numeric_limits<>

namespace bux {

//
//      Function Templates
//
template<class T>
constexpr T addNoWrap(T a, T b)
{
    using C_Limits = std::numeric_limits<T>;
    if constexpr (!C_Limits::is_signed)
        return T(C_Limits::max() - a) > b? T(a + b): C_Limits::max();
    else
    {
        const bool aneg = a < T();
        if (aneg != (b < T()))
            return T(a + b);

        if (aneg)
            return C_Limits::min() - a < b? T(a + b): C_Limits::min();

        // a == 0 || b == 0 is considered a rare case
        return C_Limits::max() - a > b? T(a + b): C_Limits::max();
    }
}

template<class T>
constexpr int compareReturn(T a)
{
    using C_Limits = std::numeric_limits<T>;
    using C_IntLimits = std::numeric_limits<int>;
    if constexpr (C_Limits::is_integer && !(C_Limits::radix == C_IntLimits::radix && C_Limits::digits > C_IntLimits::digits))
        return int(a);  // Every value of T fits in int
    else if constexpr (!C_Limits::is_signed)
        return a != T()? 1: 0;
    else
        return a < T()? -1: a > T()? 1: 0;
}

} //namespace bux
