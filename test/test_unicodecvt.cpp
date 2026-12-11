/*
    Test cases are organized according to ZOMBIES rules
    http://blog.wingman-sw.com/tdd-guided-by-zombies
*/
#include <bux/UnicodeCvt.h>             // bux::to_utf8(), bux::BOM()
#include <catch2/catch_test_macros.hpp>
#include <bit>                          // std::byteswap()
#include <string>                       // std::string, std::u8string
#include <string_view>                  // std::string_view, std::u8string_view

//#define INDEFINITE_UTF16_

namespace {

// The sample text is spelled in universal-character-names (U+4E00 U+5F8B U+8F49 U+6210, "convert all into"
// in Traditional Chinese) so that it stays the same whatever encoding a compiler takes this file for.
constexpr char8_t SAMPLE_U8[] = u8"\u4E00\u5F8B\u8F49\u6210 utf-8";
const auto SAMPLE_UTF8 = reinterpret_cast<const char*>(SAMPLE_U8);  // What every conversion is expected to give

} // namespace

TEST_CASE("Empty string to BOM", "[Z]")
{
    CHECK(bux::to_utf8(bux::BOM(L"")).empty());
    CHECK(bux::to_utf8(bux::BOM(U"")).empty());
    CHECK(bux::to_utf8(bux::BOM(u"")).empty());
    CHECK(bux::BOM(u8"") == u8"\uFEFF");
}

TEST_CASE("String to utf-8 vs stringview to utf-8", "[S]")
{
    wchar_t wstr[] = L"\u4E00\u5F8B\u8F49\u6210 utf-8";
    CHECK(bux::to_utf8(wstr) == SAMPLE_UTF8);
    for (auto &ch: wstr)
        ch = std::byteswap(ch);
    CHECK(bux::to_utf8(wstr) == SAMPLE_UTF8);

    char32_t u32str[] = U"\u4E00\u5F8B\u8F49\u6210 utf-8";
    CHECK(bux::to_utf8(u32str) == SAMPLE_UTF8);
    for (auto &ch: u32str)
        ch = std::byteswap(ch);
    CHECK(bux::to_utf8(u32str) == SAMPLE_UTF8);

    char16_t u16str[] = u"\u4E00\u5F8B\u8F49\u6210 utf-8";
    auto bomed_u16str = bux::BOM(u16str);
#ifndef _WIN32
    static constinit const char *const CHSETS_UTF16LE[] = {"UTF-16LE", "UTF16LE", "UCS-2LE", "USC2LE", 0};
    CHECK(bux::to_utf8(u16str, 0, CHSETS_UTF16LE) == SAMPLE_UTF8);

#ifdef INDEFINITE_UTF16_
    static constinit const char *const CHSETS_UTF16[] = {"UCS-2", "UTF-16", "USC2", "UTF16", 0};
    CHECK(bux::to_utf8(u16str, 0, CHSETS_UTF16) == SAMPLE_UTF8);
#endif
    CHECK(bux::to_utf8(bomed_u16str) == SAMPLE_UTF8);
#endif
#ifdef INDEFINITE_UTF16_
    CHECK(bux::to_utf8(u16str) == SAMPLE_UTF8);
#endif
    for (auto &ch: u16str)
        ch = std::byteswap(ch);
    for (auto &ch: bomed_u16str)
        ch = std::byteswap(ch);
#ifndef _WIN32
#ifdef INDEFINITE_UTF16_
    static constinit const char *const CHSETS_UTF16BE[] = {"UTF-16BE", "UTF16BE", "UCS-2BE", "USC2BE", 0};
    CHECK(bux::to_utf8(u16str, 0, CHSETS_UTF16BE) == SAMPLE_UTF8);
#endif
    CHECK(bux::to_utf8(bomed_u16str) == SAMPLE_UTF8);
#endif
#ifdef INDEFINITE_UTF16_
    CHECK(bux::to_utf8(u16str) == SAMPLE_UTF8);
#endif
    CHECK(bux::to_utf8(SAMPLE_U8, 0, bux::ENCODING_UTF8) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(bux::BOM(SAMPLE_U8)) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(SAMPLE_U8) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(std::u8string{SAMPLE_U8}) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(std::u8string_view{SAMPLE_U8}) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(SAMPLE_UTF8) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(std::string{SAMPLE_UTF8}) == SAMPLE_UTF8);
    CHECK(bux::to_utf8(std::string_view{SAMPLE_UTF8}) == SAMPLE_UTF8);
}

#ifndef _WIN32  // In Windows the guess starts from the ANSI code page of the machine, whatever that is
TEST_CASE("Guess the code page of what is not utf-8", "[S]")
{
    // The sample text in Shift-JIS, which is the first candidate after UTF-8
    static constexpr char SAMPLE_SJIS[] = "\x88\xEA\x97\xA5\xE7\x7A\x90\xAC utf-8";
    CHECK(bux::to_utf8(SAMPLE_SJIS) == SAMPLE_UTF8);                        // Neither BOM nor code page given
    CHECK(bux::to_utf8(SAMPLE_SJIS, 0, bux::ENCODING_UTF8) == SAMPLE_UTF8); // A code page the bytes contradict is as good as none
}
#endif
