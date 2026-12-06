//---------------------------------------------------------------------------------------
//
// Copyright (c) 2026, Steffen Schümann <s.schuemann@pobox.com>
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

#include <ghc/utf8.hpp>

#include <string>

using ghc::utf8::Ellipsis;
using ghc::utf8::truncateWithEllipsis;

TEST_CASE("truncateWithEllipsis keeps text that fits", "[utf8]")
{
    CHECK(truncateWithEllipsis("abcdef", 6, Ellipsis::AT_END) == "abcdef");
    CHECK(truncateWithEllipsis("abcdef", 6, Ellipsis::AT_START) == "abcdef");
    CHECK(truncateWithEllipsis("äöü", 3, Ellipsis::AT_END) == "äöü");
    CHECK(truncateWithEllipsis("abc", 0, Ellipsis::AT_END).empty());
}

TEST_CASE("truncateWithEllipsis cuts on the requested side", "[utf8]")
{
    CHECK(truncateWithEllipsis("abcdef", 4, Ellipsis::AT_END) == "abc…");
    CHECK(truncateWithEllipsis("abcdef", 4, Ellipsis::AT_START) == "…def");
    CHECK(truncateWithEllipsis("abcdef", 1, Ellipsis::AT_END) == "…");
    CHECK(truncateWithEllipsis("abcdef", 1, Ellipsis::AT_START) == "…");
}

TEST_CASE("truncateWithEllipsis counts codepoints, not bytes", "[utf8]")
{
    const std::string text = "äöüßéè";
    auto start = truncateWithEllipsis(text, 4, Ellipsis::AT_END);
    auto end = truncateWithEllipsis(text, 4, Ellipsis::AT_START);
    CHECK(start == "äöü…");
    CHECK(end == "…ßéè");
    CHECK(ghc::utf8::length(start) == 4);
    CHECK(ghc::utf8::length(end) == 4);
}
