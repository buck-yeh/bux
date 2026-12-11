/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/LexBase.h>        // bux::addAsHex(), bux::asciiLiteral(), bux::TID_EOF
#include <bux/MemIn.h>          // bux::C_IMemStream
#include <bux/ScannerBase.h>    // bux::C_LexTraits<>, bux::C_LexUTF32, bux::I_Scanner<>, bux::escseq2str(), bux::parseEscapeChar(), bux::scanFile()
#include <bux/UnicodeCvt.h>     // bux::ENCODING_UTF8
#include <catch2/catch_test_macros.hpp>
#include <cstdint>              // uint32_t
#include <stdexcept>            // std::runtime_error
#include <string>               // std::string
#include <string_view>          // std::string_view
#include <vector>               // std::vector<>

TEST_CASE("Regression errors", "[S]")
{
    CHECK(bux::asciiLiteral("::") == "::");
    CHECK(bux::asciiLiteral("::=") == "::=");
}

TEST_CASE("Expectations", "[S]")
{
    CHECK(bux::asciiLiteral("\n") == "\\n");
    CHECK(bux::asciiLiteral("\r") == "\\r");
    CHECK(bux::asciiLiteral("\t") == "\\t");
    //
    CHECK(bux::asciiLiteral((const char*)u8"\u1234") == (const char*)u8"\u1234");
    CHECK(bux::asciiLiteral((const char*)u8"\uABCD") == (const char*)u8"\uABCD");
}

TEST_CASE("addAsHex() emits two digits per byte", "[B]")
{
    const auto as_hex = [](uint32_t utf32) {
        std::string ret;
        bux::addAsHex(ret, utf32);
        return ret;
    };
    CHECK(as_hex(0) == "00");
    CHECK(as_hex(0x2e) == "2e");
    CHECK(as_hex(0xff) == "ff");
    CHECK(as_hex(0x100) == "0100");
    CHECK(as_hex(0x4e2d) == "4e2d");
    CHECK(as_hex(0x10ffff) == "10ffff");
    CHECK(as_hex(0xffffffff) == "ffffffff");
    //
    CHECK(bux::asciiLiteral(0x1bU) == "\\x1b");
    CHECK(bux::asciiLiteral(0x7fU) == "\\x7f");
}

TEST_CASE("Numeric escape sequence out of range", "[B][E]")
{
    uint32_t c{};
    CHECK(bux::parseEscapeChar("\\x41", c) == 4U);
    CHECK(c == 0x41U);
    CHECK(bux::parseEscapeChar("\\101", c) == 4U);
    CHECK(c == 0x41U);
    CHECK(bux::parseEscapeChar("\\xffffffff", c) == 10U);
    CHECK(c == 0xffffffffU);
    CHECK(bux::parseEscapeChar("\\37777777777", c) == 12U);
    CHECK(c == 0xffffffffU);
    CHECK(bux::escseq2str("\\x41\\102\\n") == "AB\n");
    //
    CHECK_THROWS_AS(bux::parseEscapeChar("\\x100000000", c), std::runtime_error);
    CHECK_THROWS_AS(bux::parseEscapeChar("\\u123456789", c), std::runtime_error);
    CHECK_THROWS_AS(bux::parseEscapeChar("\\U123456789", c), std::runtime_error);
    CHECK_THROWS_AS(bux::parseEscapeChar("\\40000000000", c), std::runtime_error);
    CHECK_THROWS_AS(bux::escseq2str("a\\x100000000z"), std::runtime_error);
}

TEST_CASE("Column never goes backwards", "[B]")
{
    using C_Traits = bux::C_LexTraits<bux::C_LexUTF32>;
    static constexpr uint32_t NONPRINTABLE_ASCII[]{0x07, 0x0d, 0x1b, 0x7f};
    for (const auto ch: NONPRINTABLE_ASCII)
        CHECK(C_Traits::columnsInDisplay({ch}) == 1U);

    static constexpr uint32_t NON_ASCII[]{0x85, 0x4e2d, 0xffff};
    for (const auto ch: NON_ASCII)
        // Width depends on platform and locale
    {
        const auto width = C_Traits::columnsInDisplay({ch});
        CHECK(0U < width);
        CHECK(width <= 2U);
    }

    struct C_ColRecorder: bux::I_Scanner<bux::C_LexUTF32>
    {
        std::vector<unsigned> m_cols;

        void add(unsigned col, bux::C_LexUTF32) override { m_cols.emplace_back(col); }
        void setLine(unsigned) override {}
        void setSource(std::string_view) override {}
    } recorder;
    bux::C_IMemStream in{"a\rb\x1b" "c"};
    bux::scanFile("", in, recorder, bux::TID_EOF, bux::ENCODING_UTF8); // Explicit encoding spares guessing from so few bytes
    CHECK(recorder.m_cols == std::vector<unsigned>{1, 2, 3, 4, 5, 6}); // 5 chars and the end token
}
