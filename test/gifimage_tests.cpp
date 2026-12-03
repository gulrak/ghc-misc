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

#include <ghc/gifimage.hpp>

// Expose protected encode() for testing.
struct GifEncoder : public ghc::GifImage {
    using GifImage::GifImage;
    ByteArray encodeToBytes() {
        ByteArray out;
        encode(out);
        return out;
    }
    // Add a frame whose pixels use the given local palette (0x00RRGGBB format).
    bool addFrameWithLocalPalette(const std::vector<uint8_t>& pixels,
                                  const std::vector<uint32_t>& localPalette,
                                  uint16_t delayTime_ms = 0) {
        if (size_t(_width) * _height != pixels.size())
            return false;
        Frame f;
        f._left = 0; f._top = 0;
        f._width = _width; f._height = _height;
        f._pixels = pixels;
        f._palette = localPalette;
        if (delayTime_ms > 0) {
            Frame::ControlExtension ce{};
            ce._delayTime = static_cast<uint16_t>((delayTime_ms + 5) / 10);
            f._controlExtension = ce;
            _is89a = true;
        }
        _frames.push_back(std::move(f));
        return true;
    }
};

// Expose protected _palette for inspection after decode.
struct GifDecoded : public ghc::GifImage {
    using GifImage::GifImage;
    const std::vector<uint32_t>& globalPalette() const { return _palette; }
};

// Helpers to pull R/G/B out of a packed 0x00RRGGBB entry.
static uint8_t R(uint32_t c) { return (c >> 16) & 0xFF; }
static uint8_t G(uint32_t c) { return (c >>  8) & 0xFF; }
static uint8_t B(uint32_t c) { return  c        & 0xFF; }

TEST_CASE("GIF round-trip with global palette", "[gif]")
{
    // 4x2 image, 4-color palette.
    GifEncoder gif(4, 2);
    gif.setPalette(std::vector<ghc::GifImage::Color>{
        {255,   0,   0},   // 0 = red
        {  0, 255,   0},   // 1 = green
        {  0,   0, 255},   // 2 = blue
        {255, 255, 255},   // 3 = white
    });
    const std::vector<uint8_t> pixels = {0, 1, 2, 3,  3, 2, 1, 0};
    REQUIRE(gif.addFrame(pixels, 0));

    auto bytes = gif.encodeToBytes();
    REQUIRE(!bytes.empty());

    GifDecoded decoded(ghc::GifImage::ByteView{bytes});
    REQUIRE(decoded.isValid());
    CHECK(decoded.width()     == 4);
    CHECK(decoded.height()    == 2);
    CHECK(decoded.numFrames() == 1);

    // Pixel data survives the round-trip.
    CHECK(decoded.getFrame(0)._pixels == pixels);

    // Palette colours survive the round-trip.
    const auto& pal = decoded.globalPalette();
    REQUIRE(pal.size() >= 4);
    CHECK(R(pal[0]) == 255); CHECK(G(pal[0]) ==   0); CHECK(B(pal[0]) ==   0);
    CHECK(R(pal[1]) ==   0); CHECK(G(pal[1]) == 255); CHECK(B(pal[1]) ==   0);
    CHECK(R(pal[2]) ==   0); CHECK(G(pal[2]) ==   0); CHECK(B(pal[2]) == 255);
    CHECK(R(pal[3]) == 255); CHECK(G(pal[3]) == 255); CHECK(B(pal[3]) == 255);
}

TEST_CASE("GIF round-trip with local palette", "[gif]")
{
    // Frame carries its own palette; no global palette.
    // This specifically exercises the local-colour-table decode bug that stored
    // colours as 0xRRGGBBAA instead of the 0x00RRGGBB used everywhere else.
    GifEncoder gif(2, 2);
    const std::vector<uint32_t> localPal = {
        0x00FF0000,   // 0 = red
        0x000000FF,   // 1 = blue
        0x0000FF00,   // 2 = green
        0x00FFFFFF,   // 3 = white
    };
    const std::vector<uint8_t> pixels = {0, 1, 2, 3};
    REQUIRE(gif.addFrameWithLocalPalette(pixels, localPal));

    auto bytes = gif.encodeToBytes();

    GifDecoded decoded(ghc::GifImage::ByteView{bytes});
    REQUIRE(decoded.isValid());
    CHECK(decoded.numFrames() == 1);
    CHECK(decoded.getFrame(0)._pixels == pixels);

    // Local palette should round-trip correctly.
    const auto& fp = decoded.getFrame(0)._palette;
    REQUIRE(fp.size() >= 4);
    CHECK(R(fp[0]) == 0xFF); CHECK(G(fp[0]) == 0x00); CHECK(B(fp[0]) == 0x00);
    CHECK(R(fp[1]) == 0x00); CHECK(G(fp[1]) == 0x00); CHECK(B(fp[1]) == 0xFF);
    CHECK(R(fp[2]) == 0x00); CHECK(G(fp[2]) == 0xFF); CHECK(B(fp[2]) == 0x00);
    CHECK(R(fp[3]) == 0xFF); CHECK(G(fp[3]) == 0xFF); CHECK(B(fp[3]) == 0xFF);
}

TEST_CASE("GIF two-frame animated round-trip", "[gif]")
{
    GifEncoder gif(3, 1);
    gif.setPalette(std::vector<ghc::GifImage::Color>{
        {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {0, 0, 0},
    });
    const std::vector<uint8_t> frame1 = {0, 1, 2};
    const std::vector<uint8_t> frame2 = {2, 0, 1};
    REQUIRE(gif.addFrame(frame1, 100));
    REQUIRE(gif.addFrame(frame2, 200));

    auto bytes = gif.encodeToBytes();

    GifDecoded decoded(ghc::GifImage::ByteView{bytes});
    REQUIRE(decoded.isValid());
    REQUIRE(decoded.numFrames() == 2);
    CHECK(decoded.getFrame(0)._pixels == frame1);
    CHECK(decoded.getFrame(1)._pixels == frame2);
    // Delay times: 100ms → 10cs, 200ms → 20cs
    REQUIRE(decoded.getFrame(0)._controlExtension.has_value());
    REQUIRE(decoded.getFrame(1)._controlExtension.has_value());
    CHECK(decoded.getFrame(0)._controlExtension->_delayTime == 10);
    CHECK(decoded.getFrame(1)._controlExtension->_delayTime == 20);
}

TEST_CASE("GIF addFrame rejects wrong pixel count", "[gif]")
{
    GifEncoder gif(4, 4);
    gif.setPalette(std::vector<ghc::GifImage::Color>{{0,0,0},{255,255,255}});
    CHECK_FALSE(gif.addFrame(std::vector<uint8_t>{0, 1, 0}, 0));   // too few
    CHECK_FALSE(gif.addFrame(std::vector<uint8_t>(20, 0), 0));    // too many
}

TEST_CASE("GIF invalid data is rejected", "[gif]")
{
    const std::vector<uint8_t> garbage = {0xDE, 0xAD, 0xBE, 0xEF, 0x00};
    ghc::GifImage from_garbage(ghc::GifImage::ByteView{garbage});
    CHECK_FALSE(from_garbage.isValid());

    const std::vector<uint8_t> empty;
    ghc::GifImage from_empty(ghc::GifImage::ByteView{empty});
    CHECK_FALSE(from_empty.isValid());
}

TEST_CASE("GIF round-trip with two colors", "[gif]")
{
    GifEncoder gif(2, 2);
    gif.setPalette(std::vector<ghc::GifImage::Color>{{0, 0, 0}, {255, 255, 255}});
    const std::vector<uint8_t> pixels = {0, 1, 1, 0};
    REQUIRE(gif.addFrame(pixels, 0));
    auto bytes = gif.encodeToBytes();
    // header, screen descriptor, color table, image descriptor
    CHECK(bytes[13 + 2 * 3 + 10] == 2);
    GifDecoded decoded(ghc::GifImage::ByteView{bytes});
    REQUIRE(decoded.numFrames() == 1);
    CHECK(decoded.getFrame(0)._pixels == pixels);
}

TEST_CASE("GIF round-trip with pixels outside of the color table", "[gif]")
{
    GifEncoder gif(2, 2);
    gif.setPalette(std::vector<ghc::GifImage::Color>{{0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {3, 3, 3}});
    const std::vector<uint8_t> pixels = {0, 4, 1, 4};
    REQUIRE(gif.addFrame(pixels, 0));
    auto bytes = gif.encodeToBytes();
    GifDecoded decoded(ghc::GifImage::ByteView{bytes});
    REQUIRE(decoded.numFrames() == 1);
    CHECK(decoded.getFrame(0)._pixels == pixels);
}

TEST_CASE("GIF color resolution survives a rewrite", "[gif]")
{
    GifEncoder gif(1, 1);
    gif.setPalette(std::vector<ghc::GifImage::Color>{{0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {3, 3, 3}});
    REQUIRE(gif.addFrame(std::vector<uint8_t>{1}, 0));
    auto bytes = gif.encodeToBytes();
    CHECK(bytes[10] == 0xF1);  // color table, 8 bits per primary color, 4 entries
    for (int bits = 0; bits < 8; ++bits) {
        bytes[10] = static_cast<uint8_t>(0x81 | (bits << 4));
        GifEncoder decoded(ghc::GifImage::ByteView{bytes});
        REQUIRE(decoded.isValid());
        CHECK(decoded.encodeToBytes() == bytes);
    }
}

TEST_CASE("GIF with an invalid code size is rejected", "[gif]")
{
    GifEncoder gif(1, 1);
    gif.setPalette(std::vector<ghc::GifImage::Color>{{0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {3, 3, 3}});
    REQUIRE(gif.addFrame(std::vector<uint8_t>{1}, 0));
    auto bytes = gif.encodeToBytes();
    for (int minCode : {0, 12, 255}) {
        bytes[13 + 4 * 3 + 10] = static_cast<uint8_t>(minCode);
        ghc::GifImage decoded{ghc::GifImage::ByteView{bytes}};
        CHECK_FALSE(decoded.isValid());
    }
}
