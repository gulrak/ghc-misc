//---------------------------------------------------------------------------------------
//
// Copyright (c) 2025, Steffen Schümann <s.schuemann@pobox.com>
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
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <ghc/fpscount.hpp>

#include <string>

using Catch::Approx;

// ---------------------------------------------------------------------------
// SMA
// ---------------------------------------------------------------------------

TEST_CASE("SMA<3>: running average over a sliding window", "[fpscount][sma]")
{
    ghc::detail::SMA<3> sma;
    CHECK(sma.get() == 0.0);

    sma.add(6);
    CHECK(sma.get() == Approx(6.0));

    sma.add(12);
    CHECK(sma.get() == Approx(9.0));   // (6+12)/2

    sma.add(18);
    CHECK(sma.get() == Approx(12.0));  // (6+12+18)/3

    // Window full: oldest (6) slides out.
    sma.add(24);
    CHECK(sma.get() == Approx(18.0));  // (12+18+24)/3
}

TEST_CASE("SMA<5>: min/max track extremes across all added values", "[fpscount][sma]")
{
    ghc::detail::SMA<5> sma;
    sma.add(10);
    sma.add(3);
    sma.add(7);
    CHECK(sma.getMin() == 3);
    CHECK(sma.getMax() == 10);

    sma.add(100);
    CHECK(sma.getMax() == 100);
}

TEST_CASE("SMA<3>: reset clears state", "[fpscount][sma]")
{
    ghc::detail::SMA<3> sma;
    sma.add(42);
    sma.add(42);
    sma.add(42);
    sma.reset();
    CHECK(sma.get() == 0.0);
}

// ---------------------------------------------------------------------------
// FPSCounter: warmup behaviour
// ---------------------------------------------------------------------------

TEST_CASE("FPSCounter: first WARMUP_FRAMES ticks all return false", "[fpscount]")
{
    ghc::FPSCounter fps;
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES; ++i) {
        INFO("tick " << i);
        CHECK_FALSE(fps.frameTick());
    }
}

TEST_CASE("FPSCounter: getStatsString returns just prefix before any update", "[fpscount]")
{
    ghc::FPSCounter fps;
    CHECK(std::string(fps.getStatsString("pfx")) == "pfx");
}

TEST_CASE("FPSCounter: getTotalStatsString is empty before first update", "[fpscount]")
{
    ghc::FPSCounter fps;
    CHECK(fps.getTotalStatsString().empty());

    // Still empty right after warmup but before the first 60-frame stats batch.
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES; ++i)
        fps.frameTick();
    CHECK(fps.getTotalStatsString().empty());
}

// ---------------------------------------------------------------------------
// FPSCounter: stats update cadence
// ---------------------------------------------------------------------------

TEST_CASE("FPSCounter: returns true every 60 frames after warmup", "[fpscount]")
{
    ghc::FPSCounter fps;
    // Drain warmup — all false.
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES; ++i)
        fps.frameTick();

    // First 60-frame batch: 59 false, then true on the 60th.
    for (int i = 0; i < 59; ++i) {
        INFO("sub-tick " << i);
        CHECK_FALSE(fps.frameTick());
    }
    CHECK(fps.frameTick());

    // Second batch: same pattern.
    for (int i = 0; i < 59; ++i)
        CHECK_FALSE(fps.frameTick());
    CHECK(fps.frameTick());
}

// ---------------------------------------------------------------------------
// FPSCounter: stats string format
// ---------------------------------------------------------------------------

TEST_CASE("FPSCounter: getStatsString contains 'fps' after first update", "[fpscount]")
{
    ghc::FPSCounter fps;
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES + 60; ++i)
        fps.frameTick();

    std::string s = fps.getStatsString("prefix");
    CHECK(s.starts_with("prefix ["));
    CHECK(s.find("fps") != std::string::npos);
    CHECK(s.back() == ']');
}

TEST_CASE("FPSCounter: getTotalStatsString contains 'fps' (not 'ps') after first update", "[fpscount]")
{
    ghc::FPSCounter fps;
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES + 60; ++i)
        fps.frameTick();

    std::string s = fps.getTotalStatsString();
    REQUIRE_FALSE(s.empty());
    // "Overall averages: X.XXfps, Y.YYMips"
    CHECK(s.find("fps") != std::string::npos);   // 'f' must be present
    CHECK(s.find("Mips") != std::string::npos);
    // Regression: the bug printed "X.XXps" (missing 'f')
    // Verify the character before "ps" is actually 'f'.
    auto pos = s.find("fps");
    REQUIRE(pos != std::string::npos);
    CHECK(s[pos] == 'f');
}

TEST_CASE("FPSCounter: getStatsString with instructions contains 'ips'", "[fpscount]")
{
    ghc::FPSCounter fps;
    uint64_t cycles = 0;
    const uint64_t cyclesPerFrame = 1'000'000;
    for (unsigned i = 0; i < ghc::FPSCounter::WARMUP_FRAMES + 60; ++i) {
        cycles += cyclesPerFrame;
        fps.frameTick(cycles);
    }

    std::string s = fps.getStatsString("emu");
    CHECK(s.find("fps") != std::string::npos);
    CHECK(s.find("ips") != std::string::npos);
}
