/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/FA.h>         // bux::C_NFA<>, bux::C_DFA<>, bux::C_FA_Traits<>, bux::FA_OPTIONAL, bux::FA_REPEATABLE
#include <catch2/catch_test_macros.hpp>
#include <cstddef>          // size_t
#include <set>              // std::set<>
#include <string_view>      // std::string_view

namespace {

using T_Letters = unsigned; // Bit n stands for letter 'a'+n

constexpr T_Letters letter(char c)
{
    return 1u << (c - 'a');
}

} // namespace

template<>
struct bux::C_FA_Traits<T_Letters>
{
    static bool equalInput(T_Letters a, T_Letters b)                { return a == b; }
    static void inputDifference(T_Letters &dst, T_Letters src)      { dst &= ~src; }
    static void inputIntersection(T_Letters &dst, T_Letters src)    { dst &= src; }
    static void inputUnion(T_Letters &dst, T_Letters src)           { dst |= src; }
    static bool isEmptyInput(T_Letters src)                         { return !src; }
};

namespace {

using C_Nfa = bux::C_NFA<T_Letters,int>;
using C_Dfa = bux::C_DFA<T_Letters,int>;

C_Nfa word(std::string_view letters, int action)
{
    C_Nfa ret;
    for (const char c: letters)
        ret += letter(c);

    ret.setAction(action);
    return ret;
}

C_Dfa minimized(const C_Nfa &nfa)
{
    return {nfa, [](int, const C_Dfa::C_Conflict &conflict) { return *conflict.begin(); }};
}

int run(const C_Dfa &dfa, std::string_view input)
/*! \return Action of the final state \em input ends at, or 0 if \em input is not accepted
*/
{
    auto state = C_Dfa::startingState();
    for (const char c: input)
    {
        auto next = -1;
        dfa.eachTransition([&](int from, T_Letters inputs, int to) {
            if (from == state && (inputs & letter(c)))
                next = to;
        });
        if (next < 0)
            return 0;

        state = next;
    }
    int action;
    return dfa.isFinal(state, action)? action: 0;
}

size_t count_states(const C_Dfa &dfa)
{
    std::set<int> states{C_Dfa::startingState()};
    dfa.eachFinalState([&](int state, int) { states.insert(state); });
    dfa.eachTransition([&](int from, T_Letters, int to) {
        states.insert(from);
        states.insert(to);
    });
    return states.size();
}

} // namespace

TEST_CASE("No final state", "[Z]")
{
    const auto dfa = minimized(C_Nfa{});
    CHECK(run(dfa, "") == 0);
    CHECK(run(dfa, "a") == 0);
    CHECK(count_states(dfa) == 1);
}

TEST_CASE("One word", "[O]")
{
    const auto dfa = minimized(word("abc", 7));
    CHECK(run(dfa, "abc") == 7);
    CHECK(run(dfa, "") == 0);
    CHECK(run(dfa, "ab") == 0);
    CHECK(run(dfa, "abcc") == 0);
    CHECK(run(dfa, "abd") == 0);
    CHECK(count_states(dfa) == 4);
}

TEST_CASE("Words sharing a suffix stay apart", "[M]")
{
    // "eax" was once accepted: the states after 'd' and after 'e' got merged
    C_Nfa nfa;
    for (const auto w: {"dax", "dbx", "ebx"})
        nfa |= word(w, 1);

    const auto dfa = minimized(nfa);
    for (const auto w: {"dax", "dbx", "ebx"})
        CHECK(run(dfa, w) == 1);
    for (const auto w: {"eax", "", "x", "da", "daxx", "ebxa"})
        CHECK(run(dfa, w) == 0);

    CHECK(count_states(dfa) == 5);
}

TEST_CASE("Equivalent states are merged whichever inputs lead on", "[M]")
{
    // (c|d)(a|b)x: the states after 'c' and after 'd' were once kept apart
    auto nfa = word("c", 1);
    nfa |= word("d", 1);
    auto middle = word("a", 1);
    middle |= word("b", 1);
    nfa.append(middle) += letter('x');
    nfa.setAction(1);

    const auto dfa = minimized(nfa);
    for (const auto w: {"cax", "cbx", "dax", "dbx"})
        CHECK(run(dfa, w) == 1);
    for (const auto w: {"", "ca", "ax", "ccx", "caxx"})
        CHECK(run(dfa, w) == 0);

    CHECK(count_states(dfa) == 4);
}

TEST_CASE("Words with different actions", "[M]")
{
    auto nfa = word("ab", 1);
    nfa |= word("ac", 2);
    nfa |= word("b", 2);

    const auto dfa = minimized(nfa);
    CHECK(run(dfa, "ab") == 1);
    CHECK(run(dfa, "ac") == 2);
    CHECK(run(dfa, "b") == 2);
    CHECK(run(dfa, "a") == 0);
    CHECK(run(dfa, "abc") == 0);
    CHECK(count_states(dfa) == 4);
}

TEST_CASE("Every state is final", "[B]")
{
    // With no state left non-final, minimization once stopped a round early
    SECTION("One action")
    {
        auto nfa = word("x", 1);
        nfa.changeTo(bux::FA_OPTIONAL);     // x?
        const auto dfa = minimized(nfa);
        CHECK(run(dfa, "") == 1);
        CHECK(run(dfa, "x") == 1);
        CHECK(run(dfa, "xx") == 0);         // Once accepted
        CHECK(count_states(dfa) == 2);
    }
    SECTION("Two actions")
    {
        auto nfa = word("x", 2);
        nfa.changeTo(bux::FA_OPTIONAL);     // x?
        nfa |= word("x", 1);
        const auto dfa = minimized(nfa);    // Once threw "a2c.size() == 2"
        CHECK(run(dfa, "") == 2);
        CHECK(run(dfa, "x") == 1);          // The lesser action wins the conflict
        CHECK(run(dfa, "xx") == 0);
        CHECK(count_states(dfa) == 2);
    }
}

TEST_CASE("Repetition", "[I]")
{
    auto nfa = word("ab", 1);
    nfa.changeTo(bux::FA_REPEATABLE);       // (ab)+
    nfa += letter('c');
    nfa.setAction(3);

    const auto dfa = minimized(nfa);
    CHECK(run(dfa, "abc") == 3);
    CHECK(run(dfa, "ababc") == 3);
    CHECK(run(dfa, "c") == 0);
    CHECK(run(dfa, "abab") == 0);
    CHECK(run(dfa, "abcc") == 0);
    CHECK(count_states(dfa) == 4);
}
