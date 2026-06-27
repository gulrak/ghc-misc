//---------------------------------------------------------------------------------------
//
// Copyright (c) 2024, Steffen Schümann <s.schuemann@pobox.com>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//---------------------------------------------------------------------------------------
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <ghc/bit.hpp>

TEST_CASE("bit_cast", "[bit]")
{
    double f64v = 19880124.0;
    auto u64v = ghc::bit_cast<std::uint64_t>(f64v);
    CHECK(ghc::bit_cast<double>(u64v) == f64v);

    std::uint64_t u64v2 = 0x3fe9000000000000ull;
    auto f64v2 = ghc::bit_cast<double>(u64v2);
    CHECK(ghc::bit_cast<std::uint64_t>(f64v2) == u64v2);
}

TEST_CASE("has_single_bit", "[bit]")
{
    for (unsigned i = 0; i < 1000; ++i) {
        if (ghc::has_single_bit(i))
            CHECK((1u << static_cast<unsigned>(std::log2(i))) == i);
        else
            CHECK((1u << static_cast<unsigned>(std::log2(i))) != i);
    }
    CHECK(ghc::has_single_bit(0x80000000));
    CHECK(ghc::has_single_bit(0x8000000000000000ull));
}

TEMPLATE_TEST_CASE("countl_zero", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    constexpr auto d = std::numeric_limits<T>::digits;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::countl_zero(T{}) == d);
    static_assert(ghc::countl_zero(T{1}) == d - 1);
    static_assert(ghc::countl_zero(T{2}) == d - 2);
#endif
    CHECK(ghc::countl_zero(T{}) == d);
    CHECK(ghc::countl_zero(T{1}) == d - 1);
    CHECK(ghc::countl_zero(T{2}) == d - 2);
}

TEMPLATE_TEST_CASE("countl_one", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    constexpr auto d = std::numeric_limits<T>::digits;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::countl_one(T{}) == 0);
    static_assert(ghc::countl_one(T{1}) == 0);
    static_assert(ghc::countl_one(T{std::numeric_limits<T>::max() - 1}) == (d - 1));
    static_assert(ghc::countl_one(std::numeric_limits<T>::max()) == d);
#endif
    CHECK(ghc::countl_one(T{}) == 0);
    CHECK(ghc::countl_one(T{1}) == 0);
    CHECK(ghc::countl_one(T{std::numeric_limits<T>::max() - 1}) == (d - 1));
    CHECK(ghc::countl_one(std::numeric_limits<T>::max()) == d);
}

TEMPLATE_TEST_CASE("countr_zero", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
#ifdef COMPILE_TIME_TESTS
    constexpr auto d = std::numeric_limits<T>::digits;
    static_assert(ghc::countr_zero(T{}) == d);
    static_assert(ghc::countr_zero(T{1}) == 0);
    static_assert(ghc::countr_zero(T{2}) == 1);
#endif
    CHECK(ghc::countr_zero(T{}) == d);
    CHECK(ghc::countr_zero(T{1}) == 0);
    CHECK(ghc::countr_zero(T{2}) == 1);
}

TEMPLATE_TEST_CASE("countr_one", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    constexpr auto d = std::numeric_limits<T>::digits;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::countr_one(T{}) == 0);
    static_assert(ghc::countr_one(T{1}) == 1);
    static_assert(ghc::countr_one(T{2}) == 0);
    static_assert(ghc::countr_one(T{0x07f}) == 7);
    static_assert(ghc::countr_one(T{std::numeric_limits<T>::max() - 1}) == 0);
    static_assert(ghc::countr_one(std::numeric_limits<T>::max()) == d);
#endif
    CHECK(ghc::countr_one(T{}) == 0);
    CHECK(ghc::countr_one(T{1}) == 1);
    CHECK(ghc::countr_one(T{2}) == 0);
    CHECK(ghc::countr_one(T{0x07f}) == 7);
    CHECK(ghc::countr_one(T{std::numeric_limits<T>::max() - 1}) == 0);
    CHECK(ghc::countr_one(std::numeric_limits<T>::max()) == d);
}

TEMPLATE_TEST_CASE("bit_width", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::bit_width(T{}) == 0);
    static_assert(ghc::bit_width(T{1}) == 1);
    static_assert(ghc::bit_width(T{2}) == 2);
    static_assert(ghc::bit_width(T{3}) == 2);
    static_assert(ghc::bit_width(T{0x42}) == 7);
    static_assert(ghc::bit_width(T{0xff}) == 8);
#endif
    CHECK(ghc::bit_width(T{}) == 0);
    CHECK(ghc::bit_width(T{1}) == 1);
    CHECK(ghc::bit_width(T{2}) == 2);
    CHECK(ghc::bit_width(T{3}) == 2);
    CHECK(ghc::bit_width(T{0x42}) == 7);
    CHECK(ghc::bit_width(T{0xff}) == 8);
}

TEMPLATE_TEST_CASE("bit_ceil", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::bit_ceil(T{}) == 1);
    static_assert(ghc::bit_ceil(T{1}) == 1);
    static_assert(ghc::bit_ceil(T{42}) == 64);
#endif
    CHECK(ghc::bit_ceil(T{}) == 1);
    CHECK(ghc::bit_ceil(T{1}) == 1);
    CHECK(ghc::bit_ceil(T{42}) == 64);
}

TEMPLATE_TEST_CASE("bit_floor", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::bit_floor(T{}) == 0);
    static_assert(ghc::bit_floor(T{1}) == 1);
    static_assert(ghc::bit_floor(T{42}) == 32);
#endif
    CHECK(ghc::bit_floor(T{}) == 0);
    CHECK(ghc::bit_floor(T{1}) == 1);
    CHECK(ghc::bit_floor(T{42}) == 32);
}

TEMPLATE_TEST_CASE("rotl", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    const T i = 0b00011101;
    CHECK(ghc::rotl(i, 0) == 0b00011101);
    CHECK(ghc::rotl(i, 1) == 0b00111010);
    if(!std::is_same_v<T, uint8_t>) {
        CHECK(ghc::rotl(i, 4) == 0b111010000);
        CHECK(ghc::rotl(i, 9) == 0b11101000000000);
    }
    CHECK(ghc::rotl(i, -1) == (0b0001110 | (T{1} << (std::numeric_limits<T>::digits - 1))));
}

TEMPLATE_TEST_CASE("rotr", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    const T i = 0b00011101;
    CHECK(ghc::rotr(i, 0) == 0b00011101);
    CHECK(ghc::rotr(i, 1) == (0b0001110 | (T{1} << (std::numeric_limits<T>::digits - 1))));
    CHECK(ghc::rotr(i, -1) == 0b00111010);
}

TEMPLATE_TEST_CASE("popcount", "[bit]", uint8_t, uint16_t, uint32_t, uint64_t)
{
    using T = TestType;
    constexpr auto d = std::numeric_limits<T>::digits;
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::popcount(T{0}) == 0);
    static_assert(ghc::popcount(T{1}) == 1);
    static_assert(ghc::popcount(std::numeric_limits<T>::max()) == d);
#endif
    CHECK(ghc::popcount(T{0}) == 0);
    CHECK(ghc::popcount(T{1}) == 1);
    CHECK(ghc::popcount(T{0xff}) == 8);
    CHECK(ghc::popcount(std::numeric_limits<T>::max()) == d);
    // alternating bit pattern: 0xAA...AA
    T alternating{};
    int expected = 0;
    for (int bit = 0; bit < d; ++bit) {
        if (bit & 1) { alternating |= T{1} << bit; ++expected; }
    }
    CHECK(ghc::popcount(alternating) == expected);
}

TEST_CASE("byteswap", "[bit]")
{
    CHECK(ghc::byteswap(uint8_t{0xAB}) == uint8_t{0xAB});
    CHECK(ghc::byteswap(uint16_t{0x1234}) == uint16_t{0x3412});
    CHECK(ghc::byteswap(uint32_t{0x12345678u}) == uint32_t{0x78563412u});
    CHECK(ghc::byteswap(uint64_t{0x0102030405060708ULL}) == uint64_t{0x0807060504030201ULL});
    // round-trip
    CHECK(ghc::byteswap(ghc::byteswap(uint32_t{0xDEADBEEFu})) == uint32_t{0xDEADBEEFu});
    CHECK(ghc::byteswap(ghc::byteswap(uint64_t{0xCAFEBABEDEADBEEFULL})) == uint64_t{0xCAFEBABEDEADBEEFULL});
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::byteswap(uint16_t{0x1234}) == uint16_t{0x3412});
    static_assert(ghc::byteswap(uint32_t{0x12345678u}) == uint32_t{0x78563412u});
    static_assert(ghc::byteswap(uint64_t{0x0102030405060708ULL}) == uint64_t{0x0807060504030201ULL});
#endif
}

TEST_CASE("bit_ceil and bit_floor for 64-bit values", "[bit]")
{
    // These would UB with `1u <<` since shift count exceeds 31 bits.
    CHECK(ghc::bit_ceil(uint64_t{0x80000001ULL}) == uint64_t{0x100000000ULL});
    CHECK(ghc::bit_ceil(uint64_t{0x100000000ULL}) == uint64_t{0x100000000ULL});
    CHECK(ghc::bit_ceil(uint64_t{0x100000001ULL}) == uint64_t{0x200000000ULL});
    CHECK(ghc::bit_ceil(uint64_t{0x4000000000000000ULL}) == uint64_t{0x4000000000000000ULL});
    CHECK(ghc::bit_ceil(uint64_t{0x4000000000000001ULL}) == uint64_t{0x8000000000000000ULL});

    CHECK(ghc::bit_floor(uint64_t{0x100000000ULL}) == uint64_t{0x100000000ULL});
    CHECK(ghc::bit_floor(uint64_t{0x100000001ULL}) == uint64_t{0x100000000ULL});
    CHECK(ghc::bit_floor(uint64_t{0x8000000000000000ULL}) == uint64_t{0x8000000000000000ULL});
    CHECK(ghc::bit_floor(uint64_t{0xFFFFFFFFFFFFFFFFULL}) == uint64_t{0x8000000000000000ULL});
#ifdef COMPILE_TIME_TESTS
    static_assert(ghc::bit_ceil(uint64_t{0x100000000ULL}) == uint64_t{0x100000000ULL});
    static_assert(ghc::bit_ceil(uint64_t{0x4000000000000001ULL}) == uint64_t{0x8000000000000000ULL});
    static_assert(ghc::bit_floor(uint64_t{0x8000000000000000ULL}) == uint64_t{0x8000000000000000ULL});
#endif
}

// Test endian conversion properties without assuming native byte order.
// On little-endian: native_to_be and be_to_native both swap; native_to_le and le_to_native are identity.
// On big-endian:    the opposite.
// In both cases, round-trips and consistency with byteswap are verifiable.
TEST_CASE("endian conversions", "[bit]")
{
    constexpr uint32_t v32 = 0x12345678u;
    constexpr uint64_t v64 = 0x0102030405060708ULL;

    // Round-trip invariants hold on every platform.
    CHECK(ghc::be_to_native(ghc::native_to_be(v32)) == v32);
    CHECK(ghc::native_to_be(ghc::be_to_native(v32)) == v32);
    CHECK(ghc::le_to_native(ghc::native_to_le(v32)) == v32);
    CHECK(ghc::native_to_le(ghc::le_to_native(v32)) == v32);
    CHECK(ghc::be_to_native(ghc::native_to_be(v64)) == v64);
    CHECK(ghc::le_to_native(ghc::native_to_le(v64)) == v64);

    // BE and LE are always opposites of each other.
    CHECK(ghc::native_to_be(v32) == ghc::byteswap(ghc::native_to_le(v32)));
    CHECK(ghc::native_to_be(v64) == ghc::byteswap(ghc::native_to_le(v64)));

    // Platform-specific: verify the correct direction swaps.
    if constexpr (ghc::endian::native == ghc::endian::little) {
        CHECK(ghc::native_to_be(v32) == ghc::byteswap(v32));
        CHECK(ghc::be_to_native(v32) == ghc::byteswap(v32));
        CHECK(ghc::native_to_le(v32) == v32);
        CHECK(ghc::le_to_native(v32) == v32);
        CHECK(ghc::native_to_be(v64) == ghc::byteswap(v64));
        CHECK(ghc::le_to_native(v64) == v64);
    }
    if constexpr (ghc::endian::native == ghc::endian::big) {
        CHECK(ghc::native_to_le(v32) == ghc::byteswap(v32));
        CHECK(ghc::le_to_native(v32) == ghc::byteswap(v32));
        CHECK(ghc::native_to_be(v32) == v32);
        CHECK(ghc::be_to_native(v32) == v32);
        CHECK(ghc::native_to_le(v64) == ghc::byteswap(v64));
        CHECK(ghc::be_to_native(v64) == v64);
    }
}
