/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/Serialize.h>  // bux::append(), bux::read()
#include <bux/XAutoPtr.h>   // bux::C_AutoNode<>, bux::C_NewNode<>
#include <bux/XQue.h>       // bux::C_Queue<>
#include <bux/Xtack.h>      // bux::C_ResourceStack<>, bux::C_Stack<>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>          // size_t, std::max_align_t
#include <cstdint>          // std::uintptr_t
#include <string>           // std::string
#include <type_traits>      // std::is_standard_layout_v<>, std::is_trivially_copyable_v<>

// Every non-template member must be instantiable
template class bux::C_ResourceStack<bux::C_AutoNode<int>>;
template class bux::C_Stack<int*>;

namespace {

//
//      In-Module Types
//
struct alignas(64) C_OverAligned
{
    char m_c{};
};

class C_Mixed   // Trivially copyable though not standard-layout due to its mixed access control
{
public:

    // Data
    int m_a{};

    // Nonvirtuals
    C_Mixed() = default;
    C_Mixed(int a, int b): m_a(a), m_b(b) {}
    int b() const { return m_b; }

private:

    // Data
    int m_b{};
};

//
//      In-Module Functions
//
template<class T>
bool aligned_in_queue()
{
    bux::C_Queue<T> q;
    for (int i = 0; i < 5; ++i)
    {
        // Volatile, or the compiler may take the alignment of what a T& refers to for granted
        volatile auto addr = reinterpret_cast<std::uintptr_t>(&q.push());
        if (addr % alignof(T))
            return false;

        if (i & 1)
            q.pop();    // So that recycled nodes get checked too
    }
    return true;
}

} // namespace

TEST_CASE("Resource stack assigned from another takes over the resources", "[O][I]")
{
    bux::C_ResourceStack<bux::C_AutoNode<int>> src, dst;
    bux::C_NewNode<int> one{1}, two{2};
    src.push(one);
    src.push(two);
    dst.push();     // To be discarded by the assignment
    dst = src;
    REQUIRE(dst.size() == 2);
    CHECK(*dst[0] == 1);
    CHECK(*dst[1] == 2);
    CHECK(dst[0].owned());
    CHECK(dst[1].owned());
    REQUIRE(src.size() == 2);
    CHECK_FALSE(src[0].owned());
    CHECK_FALSE(src[1].owned());
}

TEST_CASE("Stack of pointers", "[O][M][I]")
{
    int x = 1, y = 2;
    bux::C_Stack<int*> a;
    a.push(&x);
    a.push(&y);

    const bux::C_Stack<int*> copied{a};
    REQUIRE(copied.size() == 2);
    CHECK(copied[0] == &x);
    CHECK(copied.top() == &y);

    bux::C_Stack<int*> assigned;
    assigned.push(&y);
    assigned = a;
    REQUIRE(assigned.size() == 2);
    CHECK(assigned[0] == &x);
    CHECK(assigned.top() == &y);

    const bux::C_Stack<int*> ranged{a.begin(), a.end()};
    REQUIRE(ranged.size() == 2);
    CHECK(ranged[0] == &x);
    CHECK(ranged.top() == &y);

#ifndef _MSC_VER    // The specialization for pointers, hence the members below, are not available for MSVC
    int *const null_terminated[]{&y, &x, nullptr};
    const bux::C_Stack<int*> counted{null_terminated, 1};
    REQUIRE(counted.size() == 1);
    CHECK(counted.top() == &y);

    bux::C_Stack<int*> scanned{null_terminated};
    REQUIRE(scanned.size() == 2);
    CHECK(scanned[0] == &y);
    CHECK(scanned.top() == &x);

    assigned = null_terminated;
    REQUIRE(assigned.size() == 2);
    CHECK(assigned[0] == &y);
    CHECK(assigned.top() == &x);

    scanned += null_terminated;
    scanned <<null_terminated <<a;
    REQUIRE(scanned.size() == 8);
    CHECK(scanned[5] == &x);
    CHECK(scanned.top() == &y);
#endif
}

TEST_CASE("Queue elements are aligned as their type requires", "[B]")
{
    CHECK(aligned_in_queue<char>());
    CHECK(aligned_in_queue<void*>());
    CHECK(aligned_in_queue<long double>());
    CHECK(aligned_in_queue<std::max_align_t>());
    CHECK(aligned_in_queue<C_OverAligned>());
}

TEST_CASE("Queue of a type with the strictest fundamental alignment", "[M]")
{
    bux::C_Queue<long double> a, b;
    for (int i = 1; i <= 3; ++i)
        a.push(static_cast<long double>(i));

    a.pop();
    a.push(4.0L);       // In a recycled node
    b.push(5.0L);
    a.splice(b);
    CHECK(b.empty());
    for (int i = 2; i <= 5; ++i)
    {
        REQUIRE_FALSE(a.empty());
        CHECK(a.front() == static_cast<long double>(i));
        a.pop();
    }
    CHECK(a.empty());
}

TEST_CASE("Serialize whatever is trivially copyable", "[O]")
{
    STATIC_REQUIRE(std::is_trivially_copyable_v<C_Mixed>);
    STATIC_REQUIRE_FALSE(std::is_standard_layout_v<C_Mixed>);

    std::string buf;
    bux::append(C_Mixed{3, 4}, buf);
    bux::append(5L, buf);
    REQUIRE(buf.size() == sizeof(C_Mixed) + sizeof(long));

    C_Mixed mixed;
    long n{};
    size_t off = 0;
    bux::read(buf, off, mixed);
    bux::read(buf, off, n);
    CHECK(mixed.m_a == 3);
    CHECK(mixed.b() == 4);
    CHECK(n == 5);
    CHECK(off == buf.size());
}
