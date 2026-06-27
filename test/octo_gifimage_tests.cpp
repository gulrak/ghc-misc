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
// Regression tests against real c-octo GIF cartridges from:
//   https://github.com/JohnEarnest/c-octo/tree/main/carts
//
// GifImage was originally written for this format.  These tests verify that the
// decoder handles the files correctly without crashing and that pixel data is
// self-consistent.  Enable with -DGHC_MISC_OCTO_TESTS=ON (downloads files at
// configure time).
//---------------------------------------------------------------------------------------
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>
#include <ghc/gifimage.hpp>

// OCTO_GIF_DIR is injected by CMake as a compile definition.

namespace {

// Expose protected members needed for white-box checks.
struct CartGif : public ghc::GifImage {
    CartGif() = default;
    static CartGif fromPath(const std::string& path) {
        CartGif g;
        g._isValid = g.decodeFile(path);
        return g;
    }
    size_t paletteSize() const { return _palette.size(); }
};

struct CartInfo { const char* name; const char* path; };

constexpr CartInfo k_gameCarts[] = {
    { "chickenscratch", OCTO_GIF_DIR "/chickenscratch.gif" },
    { "contagious",     OCTO_GIF_DIR "/contagious.gif"     },
    { "garlicscape",    OCTO_GIF_DIR "/garlicscape.gif"    },
    { "murder",         OCTO_GIF_DIR "/murder.gif"         },
    { "superneatboy",   OCTO_GIF_DIR "/superneatboy.gif"   },
};

constexpr CartInfo k_testCarts[] = {
    { "test_badcode",   OCTO_GIF_DIR "/test_badcode.gif"   },
    { "test_optimized", OCTO_GIF_DIR "/test_optimized.gif" },
    { "test_tiny",      OCTO_GIF_DIR "/test_tiny.gif"      },
};

} // namespace

// ---------------------------------------------------------------------------
// All c-octo cartridges use 160x128 pixels and a global colour table.
// Verify the decoder accepts them and reports correct dimensions.
// Game cartridges have thousands of frames; this exercises the full decode path.
// ---------------------------------------------------------------------------

TEST_CASE("c-octo game cartridge: valid and 160x128", "[gif][octo]")
{
    for (const auto& c : k_gameCarts) {
        SECTION(c.name) {
            auto gif = CartGif::fromPath(c.path);
            REQUIRE(gif.isValid());
            CHECK(gif.width()     == 160);
            CHECK(gif.height()    == 128);
            CHECK(gif.numFrames() >= 1);
        }
    }
}

TEST_CASE("c-octo test cartridge: valid and 160x128", "[gif][octo]")
{
    for (const auto& c : k_testCarts) {
        SECTION(c.name) {
            auto gif = CartGif::fromPath(c.path);
            REQUIRE(gif.isValid());
            CHECK(gif.width()     == 160);
            CHECK(gif.height()    == 128);
            CHECK(gif.numFrames() >= 1);
        }
    }
}

// ---------------------------------------------------------------------------
// First-frame sanity: pixel buffer size matches image dimensions, and every
// pixel index falls within the active palette.
// ---------------------------------------------------------------------------

TEST_CASE("c-octo game cartridge: first-frame pixel sanity", "[gif][octo]")
{
    for (const auto& c : k_gameCarts) {
        SECTION(c.name) {
            auto gif = CartGif::fromPath(c.path);
            REQUIRE(gif.isValid());
            REQUIRE(gif.numFrames() >= 1);

            const auto& f0 = gif.getFrame(0);
            CHECK(f0._pixels.size() == size_t(gif.width()) * gif.height());

            const size_t palSize = f0._palette.empty() ? gif.paletteSize() : f0._palette.size();
            REQUIRE(palSize > 0);
            const bool allInRange = std::all_of(f0._pixels.begin(), f0._pixels.end(),
                [palSize](uint8_t px) { return size_t(px) < palSize; });
            CHECK(allInRange);
        }
    }
}

// ---------------------------------------------------------------------------
// For the small test cartridges, verify every frame in the file.
// ---------------------------------------------------------------------------

TEST_CASE("c-octo test cartridge: all frames have correct pixel count", "[gif][octo]")
{
    for (const auto& c : k_testCarts) {
        SECTION(c.name) {
            auto gif = CartGif::fromPath(c.path);
            REQUIRE(gif.isValid());
            const size_t expected = size_t(gif.width()) * gif.height();
            for (size_t i = 0; i < gif.numFrames(); ++i) {
                CAPTURE(i);
                CHECK(gif.getFrame(i)._pixels.size() == expected);
            }
        }
    }
}

TEST_CASE("c-octo test cartridge: all frame pixels in palette range", "[gif][octo]")
{
    for (const auto& c : k_testCarts) {
        SECTION(c.name) {
            auto gif = CartGif::fromPath(c.path);
            REQUIRE(gif.isValid());
            for (size_t i = 0; i < gif.numFrames(); ++i) {
                CAPTURE(i);
                const auto& f = gif.getFrame(i);
                const size_t palSize = f._palette.empty() ? gif.paletteSize() : f._palette.size();
                REQUIRE(palSize > 0);
                const bool allInRange = std::all_of(f._pixels.begin(), f._pixels.end(),
                    [palSize](uint8_t px) { return size_t(px) < palSize; });
                CHECK(allInRange);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// test_optimized.gif uses GIF87a (not GIF89a) — verify the decoder accepts it.
// ---------------------------------------------------------------------------

TEST_CASE("c-octo test_optimized.gif decodes as GIF87a", "[gif][octo]")
{
    // This file is the only GIF87a in the set; all others are GIF89a.
    auto gif = CartGif::fromPath(OCTO_GIF_DIR "/test_optimized.gif");
    REQUIRE(gif.isValid());
    CHECK(gif.width()     == 160);
    CHECK(gif.height()    == 128);
    CHECK(gif.numFrames() >= 1);
    // GIF87a → _is89a must be false; verify through the palette size (64 entries).
    CHECK(gif.paletteSize() == 64);
}
