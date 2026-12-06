# ghc::misc — API Reference

A collection of single-header (and one compiled) C++20 utilities for use across
personal projects. All headers live under `include/ghc/`. Link against
`ghc::misc` (static library, needed for `cprint.hpp`) or `ghc::misc_headers`
(interface-only, for everything else).

---

## Contents

| Header | One-line summary |
|--------|-----------------|
| [`bit.hpp`](#bithpp) | Portable backport of `<bit>` — rotations, counts, byte-swap, endianness |
| [`bitenum.hpp`](#bitenumhpp) | Bitwise operators and `contains()` for `enum class` types |
| [`cli.hpp`](#clihpp) | Lightweight command-line argument parser |
| [`cprint.hpp`](#cprinthpp) | Coloured terminal output, diff display, progress bar |
| [`fpscount.hpp`](#fpscounthpp) | Sliding-window FPS / Mips counter |
| [`gifimage.hpp`](#gifimagehpp) | GIF87a / GIF89a encoder and decoder |
| [`hexdump.hpp`](#hexdumphpp) | Traditional hex dump and C-array formatter |
| [`lzw.hpp`](#lzwhpp) | Template LZW encoder and decoder |
| [`random.hpp`](#randomhpp) | Deterministic LCG and Mersenne-Twister wrappers |
| [`sha1.hpp`](#sha1hpp) | SHA-1 hash with hex/base64 output and a UDL |
| [`span.hpp`](#spanhpp) | `ghc::span` — alias for `std::span` with a C++17 fallback |
| [`span2d.hpp`](#span2dhpp) | Non-owning 2D view with stride, row access, and sub-regions |
| [`utf8.hpp`](#utf8hpp) | UTF-8 string utilities: length, validation, conversion, word-wrap |

---

## `bit.hpp`

A portable implementation of the C++20 `<bit>` header. On any platform with
`<bit>` available this header can be dropped in favour of the standard one; the
API is identical. All functions are `constexpr` and work with any unsigned
integral type unless noted otherwise.

```cpp
#include <ghc/bit.hpp>
```

### Type-punning

```cpp
// Reinterpret the bit-pattern of `from` as `To` (safe memcpy-based cast).
// Requires sizeof(To) == sizeof(From) and both types trivially copyable.
To ghc::bit_cast<To>(const From& from);
```

### Powers of two

```cpp
ghc::has_single_bit(x)   // true if exactly one bit is set (i.e. x is a power of two)
ghc::bit_width(x)        // minimum bits needed to represent x; 0 for x==0
ghc::bit_ceil(x)         // smallest power of two >= x
ghc::bit_floor(x)        // largest power of two <= x; 0 for x==0
```

### Rotations

```cpp
ghc::rotl(x, s)   // rotate left by s positions
ghc::rotr(x, s)   // rotate right by s positions
```

### Bit counting

```cpp
ghc::countl_zero(x)   // leading zeros
ghc::countl_one(x)    // leading ones
ghc::countr_zero(x)   // trailing zeros
ghc::countr_one(x)    // trailing ones
ghc::popcount(x)      // total set bits
```

### Endianness

```cpp
ghc::endian::little   // compile-time constant
ghc::endian::big
ghc::endian::native   // equals one of the above

ghc::byteswap(n)         // reverse byte order of any integral type
ghc::native_to_be(n)     // convert native → big-endian (no-op on big-endian hosts)
ghc::be_to_native(n)
ghc::native_to_le(n)     // convert native → little-endian (no-op on little-endian hosts)
ghc::le_to_native(n)
```

**Example — pack a 32-bit value into a big-endian byte stream:**
```cpp
uint32_t value = 0x12345678;
uint32_t be = ghc::native_to_be(value);
std::memcpy(buffer, &be, 4);
```

---

## `bitenum.hpp`

Adds the full set of bitwise operators (`&`, `|`, `^`, `~`, and their
`=` variants) to an `enum class` via a single macro, plus a `contains()`
helper.

```cpp
#include <ghc/bitenum.hpp>
```

### Macro

```cpp
GHC_ENUM_ENABLE_BIT_OPERATIONS(MyFlags)
```

Place this in the same namespace as `MyFlags`, right after the `enum class`
definition. It generates six `constexpr` free functions that operate on the
enum's underlying type.

### Helper

```cpp
// Returns true if every bit in `mask` is set in `value`.
bool ghc::contains(MyFlags value, MyFlags mask);
```

**Example:**
```cpp
enum class Perm : uint8_t { READ = 1, WRITE = 2, EXEC = 4 };
GHC_ENUM_ENABLE_BIT_OPERATIONS(Perm)

Perm p = Perm::READ | Perm::WRITE;
if (ghc::contains(p, Perm::READ))  { /* … */ }
p &= ~Perm::WRITE;
```

---

## `cli.hpp`

A simple command-line parser built around a `ghc::CLI` object. Options are
registered before calling `parse()`; the parser then fills the bound variables.

```cpp
#include <ghc/cli.hpp>
```

### Construction

```cpp
ghc::CLI cli(argc, argv);
```

### Registering options

```cpp
// T may be: bool, int, int64_t, std::string, std::vector<std::string>, or CLI::Combo.
cli.option({"-n", "--count"}, myInt,    "Number of iterations");
cli.option({"-o", "--output"}, myStr,   "Output path");
cli.option({"-v", "--verbose"}, myBool, "Enable verbose output");
cli.option({"-m", "--mode"}, myCombo,   "Mode: fast|slow|auto");

// Returns an Info& — allows chaining modifiers:
cli.option({"-n"}, n, "Count").range(1, 100);
```

`optionEnable` registers a `bool` flag that cannot be negated with `--no-`:
```cpp
cli.optionEnable({"--force"}, force, "Skip safety checks");
```

### Grouping options

```cpp
cli.category("Output");
cli.option({"-o"}, outPath, "Output path");
cli.category("Debugging");
cli.option({"-v"}, verbose, "Verbose");
```

Categories appear as section headers in `usage()`.

### Positional arguments

```cpp
std::vector<std::string> files;
cli.positional(files, "Input files");
```

### Parsing

```cpp
bool stop = cli.parse();
// stop == true  → -h / --help was printed; the caller should exit with 0.
// stop == false → all options parsed successfully.
// Throws std::runtime_error on unknown or malformed options.
```

### Help output

```cpp
cli.usage();              // writes to std::cout
cli.usage(std::cerr);     // or any std::ostream
```

Boolean options are shown as `--[no-]flag` unless registered with
`optionEnable`.

---

## `cprint.hpp`

Coloured terminal output via ANSI escape codes on Linux/macOS and the Windows
Console API on Windows, plus a diff helper and a progress bar. Requires
linking `ghc::misc` (the compiled part lives in `src/cprint.cpp`).

```cpp
#include <ghc/cprint.hpp>
```

### Colours

```cpp
enum class ghc::Color { DEFAULT, RED, GREEN, YELLOW, BLUE, MAGENTA, CYAN, BOLD };
```

### Coloured print

```cpp
// fmt-style format string, output goes to std::cout.
ghc::cprint(ghc::Color::GREEN, "Loaded {} files in {:.2f}s\n", count, elapsed);

// Same but writes to std::cerr.
ghc::cerror(ghc::Color::RED, "Error: {}\n", message);
```

### Diff utilities

```cpp
// Returns a human-readable string marking where `expected` and `actual` differ.
std::string ghc::formatDiff(std::string_view expected, std::string_view actual);

// Prints the diff directly to an ostream (default: std::cout).
ghc::showDiff(expected, actual);
ghc::showDiff(expected, actual, std::cerr);
```

### Progress bar

```cpp
ghc::ProgressBar bar;              // or ProgressBar bar(std::cerr);
bar.update(0.0, ghc::Color::CYAN, "Loading…");
// … do work …
bar.update(50.0, ghc::Color::CYAN, "Half way");
bar.update(100.0, ghc::Color::GREEN);
bar.finish(true);                  // prints ✓ or ✗ and a newline

auto ms = bar.elapsed();           // std::chrono::milliseconds since construction
```

`update()` renders a `[####----] 42% elapsed text` line in-place by
overwriting the current terminal line. Call `finish()` to end the bar and
move to the next line.

---

## `fpscount.hpp`

A per-frame statistics counter that reports frames-per-second and
(optionally) millions of instructions per second, smoothed over a 120-frame
sliding window. A 60-frame warmup period is discarded before any stats are
reported.

```cpp
#include <ghc/fpscount.hpp>
```

### `ghc::FPSCounter`

```cpp
ghc::FPSCounter fps;                // default update rate: every 60 frames

// Call once per simulated frame.
// Pass the running instruction count to also get Mips output.
bool updated = fps.frameTick();
bool updated = fps.frameTick(totalInstructions);
// Returns true every 60 frames (after warmup) to signal that displayed stats
// should be refreshed. Returns false during the 60-frame warmup.

double fps_value = fps.getFPS();           // current 120-frame average
double us        = fps.getFrameTime_us();  // average frame time in microseconds
double mips      = fps.getMips();          // average Mips (0 if no instructions given)

// Returns a C string like "prefix [59.92fps]" or "prefix [59.92fps,1.23Mips]".
// Returns just "prefix" before the first stats update.
const char* s = fps.getStatsString("Emu");

// Overall-average string since warmup; empty if not enough data yet.
std::string total = fps.getTotalStatsString();

fps.dumpTotalStats();   // prints getTotalStatsString() + newline to stdout
```

`constexpr static unsigned WARMUP_FRAMES = 60` is public and can be used in
tests to know how many initial ticks to discard.

### `ghc::detail::SMA<N>`

The underlying simple moving average, exposed for direct use.

```cpp
ghc::detail::SMA<120> avg;
avg.add(value);
double mean = avg.get();
ValueType lo = avg.getMin();
ValueType hi = avg.getMax();
avg.reset();
```

The window size `N` is a compile-time constant. The default `ValueType` is
`uint64_t`; a second template parameter selects the accumulator type
(`SMA<5, double, double>` is the Mips smoother inside `FPSCounter`).

---

## `gifimage.hpp`

GIF87a / GIF89a encoder and decoder. Supports global and local colour tables,
multi-frame animation, graphic control extensions (delay, disposal, transparency),
and the c-octo cartridge format (160×128, palette-indexed).

Depends on `lzw.hpp`, `bit.hpp`, and `hexdump.hpp`; also requires `fmt`.

```cpp
#include <ghc/gifimage.hpp>
```

### Type aliases

```cpp
ghc::GifImage::ByteArray   // std::vector<uint8_t>
ghc::GifImage::ByteView    // std::span<const uint8_t>
ghc::GifImage::Color       // struct { uint8_t r, g, b; }
```

### Decoding

```cpp
// From file:
auto gif = ghc::GifImage::fromFile("animation.gif");
if (!gif.isValid()) { /* failed */ }

// From memory:
ghc::GifImage gif(byteView);

uint16_t w = gif.width();
uint16_t h = gif.height();
size_t   n = gif.numFrames();

const ghc::GifImage::Frame& f = gif.getFrame(0);
// f._pixels  — palette indices, width*height bytes
// f._palette — per-frame local palette (0x00RRGGBB), empty if global palette applies
// f._controlExtension — optional animation metadata (delay, disposal, transparency)
```

Use the global palette when the frame's own `_palette` is empty:
```cpp
auto& pal = f._palette.empty() ? gif._palette : f._palette;
// Note: _palette is protected; expose it via a subclass if needed.
```

### Encoding

```cpp
ghc::GifImage gif(160, 128);           // width × height

// Set the global palette (up to 256 colours).
gif.setPalette(std::vector<ghc::GifImage::Color>{{0,0,0},{255,0,0},{0,255,0}});
// Or from a uint32_t span (0x00RRGGBB):
gif.setPalette(paletteSpan);

// Add frames.  delayTime_ms=0 → no animation control extension.
gif.addFrame(pixelView, /*delayTime_ms=*/100);   // returns false if size mismatch

gif.writeToFile("out.gif");

// Or encode to memory:
const std::vector<uint8_t>& bytes = gif.compressed();
```

### `Frame` fields

| Field | Type | Meaning |
|-------|------|---------|
| `_pixels` | `vector<uint8_t>` | Row-major palette indices |
| `_palette` | `vector<uint32_t>` | Local colour table (0x00RRGGBB), may be empty |
| `_width`, `_height` | `uint16_t` | Frame dimensions |
| `_left`, `_top` | `uint16_t` | Offset within the logical screen |
| `_isInterlaced` | `bool` | GIF interlacing flag |
| `_controlExtension` | `optional<ControlExtension>` | Animation/transparency metadata |

---

## `hexdump.hpp`

Two formatting helpers that write raw byte data to any `std::ostream`.

```cpp
#include <ghc/hexdump.hpp>
```

### `hexDump` — traditional hex dump

```cpp
ghc::hexDump(os, buffer, size);
// 0000  48 65 6c 6c 6f 20 57 6f  72 6c 64 0a           Hello Wo rld.
```

Parameters:
```cpp
std::ostream& ghc::hexDump(
    std::ostream& os,
    const uint8_t* buffer,
    size_t size,
    bool withChars = true,   // append ASCII column on the right
    uint32_t offset = 0      // base address shown in the left column
);
```

### `hexCode` — C-style initialiser list

```cpp
ghc::hexCode(os, buffer, size);
//    0x48, 0x65, 0x6c, 0x6c, 0x6f, 0x20, 0x57, 0x6f, ...
```

```cpp
std::ostream& ghc::hexCode(
    std::ostream& os,
    const uint8_t* buffer,
    size_t size,
    int fieldsPerLine = 16
);
```

Both functions save and restore the stream's `flags` and `fill` character.

---

## `lzw.hpp`

Template LZW encoder and decoder tuned for GIF (variable-width codes, clear
code, end code, 12-bit maximum dictionary). Used internally by `gifimage.hpp`
but available as a standalone component.

```cpp
#include <ghc/lzw.hpp>
```

All names live in `ghc::compression`.

### Encoding

```cpp
std::vector<uint8_t> output;
auto inserter = std::back_inserter(output);

ghc::compression::LzwEncoder<decltype(inserter)> enc(inserter, minCodeSize);
enc.encode(inputSpan);
// The CLEAR and END codes are written automatically in the constructor/destructor.
```

`minCodeSize` is the number of bits for the symbol alphabet (2–8 for GIF).
All input symbol values must be `< (1 << minCodeSize)`.

### Decoding

```cpp
auto from = compressedBytes.begin();
auto to   = compressedBytes.end();

ghc::compression::LzwDecoder<decltype(from)> dec(from, to, minCodeSize);
std::optional<ghc::compression::ByteArray> result = dec.decompress();
if (!result) { /* decode error */ }
```

`decompress()` returns an empty optional on malformed input.

### Low-level bit I/O

`BitWriter<OutputIter>` and `BitReader<InputIter>` are also public and can be
used independently for other variable-width bit-packed formats.

---

## `random.hpp`

Two simple random number generators for deterministic simulation use.
**Not suitable for cryptography or security.**

```cpp
#include <ghc/random.hpp>
```

### `ghc::RandomLCG`

A linear congruential generator that produces `uint16_t` values. `eSparse`
mode ANDs two successive outputs together, producing a distribution with
more zero bits — useful for emulating certain hardware RNG behaviours.

```cpp
ghc::RandomLCG rng(ghc::RandomLCG::Type::eNormal, seed);
ghc::RandomLCG sparse(ghc::RandomLCG::Type::eSparse, seed);

uint16_t value = rng();
```

Seed `0` is treated as `1` (a zero state would lock the generator).

### `ghc::RandomMT`

A thin wrapper around `std::mt19937` that also provides `uint16_t` output.

```cpp
ghc::RandomMT rng;           // seeded from std::random_device
ghc::RandomMT rng(42);       // fixed seed for reproducibility

uint16_t value = rng();
```

Both generators satisfy the `UniformRandomBitGenerator` concept (via
`operator()`), but they are not templated on a result type — callers always
receive a `uint16_t`.

---

## `sha1.hpp`

SHA-1 hash computation with a compact `Digest` value type. Not
production-security-critical — SHA-1 is cryptographically broken; use it for
checksums and content fingerprints only.

```cpp
#include <ghc/sha1.hpp>
```

### Computing a digest

```cpp
ghc::Sha1 h;
h.add("hello ");
h.add(moreData, byteCount);   // void* overload
h.add('\n');                  // single byte
h.finalize();

ghc::Sha1::Digest d = static_cast<ghc::Sha1::Digest>(h);

// Shorthand: pass text to the constructor.
auto d = static_cast<ghc::Sha1::Digest>(ghc::Sha1("hello world"));
```

`finalize()` must be called before casting to `Digest`. Calling `add()` after
`finalize()` produces undefined results.

### `ghc::Sha1::Digest`

```cpp
std::string hex = d.to_hex();        // 40-character lowercase hex string

// Comparison and ordering (suitable as map key or set element)
bool eq = (d1 == d2);
bool lt = (d1 <  d2);
bool ok = static_cast<bool>(d);      // false for the all-zero digest

// Extracting the raw words
uint64_t hi1 = d.getHigh1();
uint64_t hi2 = d.getHigh2();
uint32_t lo  = d.getLow();
```

### User-defined literal

```cpp
using namespace ghc;
auto expected = "aaf4c61ddcc5e8a2dabede0f3b482cd9aea9434d"_sha1;
```

The literal is `constexpr` and accepts exactly 40 hex characters.

### `std::hash` specialisation

`Sha1::Digest` can be used directly as a key in `std::unordered_map` and
`std::unordered_set`.

```cpp
std::unordered_map<ghc::Sha1::Digest, std::string> cache;
```

---

## `span.hpp`

On C++20 targets that provide `<span>`, this header simply aliases
`std::span` and `std::dynamic_extent` into the `ghc` namespace. On older
targets a compatible fallback implementation is provided. Either way the
public API is identical to `std::span`.

```cpp
#include <ghc/span.hpp>

ghc::span<const uint8_t>  view(buffer.data(), buffer.size());
ghc::span<int>            fixed_view(arr);         // deduces size from array

size_t n = ghc::dynamic_extent;                    // sentinel for "unbounded"
```

To force the built-in implementation even on C++20 (e.g. to test it), define
`USE_GHC_SPAN` before including the header.

---

## `span2d.hpp`

A non-owning 2D view over a contiguous buffer with optional row stride. It
models a rectangular region inside a larger buffer (e.g. a sub-rectangle of a
framebuffer) without copying data.

```cpp
#include <ghc/span2d.hpp>
```

### Construction

```cpp
// Tight packing: stride == width.
ghc::span2d<uint32_t> view(pixels.data(), 640, 480);

// Strided: rows are `pitch` elements apart (useful for sub-regions of a
// larger buffer where extra padding bytes exist between rows).
ghc::span2d<uint32_t> view(pixels.data(), 320, 240, /*rowStride=*/640);
```

### Element access

```cpp
// 2D indexing: (row, column) — note the order.
view(y, x) = 0xFF0000FF;
uint32_t px = view(10, 20);
```

### Row access

```cpp
std::span<uint32_t> row = view.row(y);
uint32_t* ptr           = view.rowPtr(y);
```

### Range-based iteration (row-major)

```cpp
for (auto& px : view)
    px = 0;

// Iterators expose the current position:
for (auto it = view.begin(); it != view.end(); ++it) {
    auto [x, y] = std::make_pair(it.x(), it.y());
    *it = makeColor(x, y);
}
```

### Sub-regions

```cpp
// Create a view into a rectangle; the backing stride stays the same.
auto region = view.subspan(/*x=*/100, /*y=*/50, /*w=*/200, /*h=*/100);
```

### Const conversion

```cpp
ghc::span2d<const uint32_t> cv = view.as_const();
```

### Observers

```cpp
view.width();    view.height();   view.stride();
view.data();     view.empty();
```

---

## `utf8.hpp`

UTF-8 string utilities in namespace `ghc::utf8`. All functions operate on
`std::string` / `std::string_view` / raw pointer ranges and never allocate
unless they return a new string.

```cpp
#include <ghc/utf8.hpp>
```

### Validation and length

```cpp
bool ok  = ghc::utf8::isValid(str);    // true if str is well-formed UTF-8
int  len = ghc::utf8::length(str);     // codepoint count (not byte count)
int  len = ghc::utf8::length(sv);      // std::string_view overload
int  len = ghc::utf8::length(ptr, end); // raw pointer range
```

### Codepoint iteration

```cpp
const char* p   = str.data();
const char* end = str.data() + str.size();

uint32_t cp = ghc::utf8::fetchCodepoint(p, end);
// p is now advanced past the decoded codepoint.
// Returns U+FFFD on invalid sequences.
```

### Encoding codepoints into a string

```cpp
std::string s;
ghc::utf8::append(s, 0x2026);      // appends U+2026 HORIZONTAL ELLIPSIS '…'
ghc::utf8::appendUTF8(s, 0x1F600); // same effect, alternate name
```

Both functions append the UTF-8 byte sequence for the given codepoint. Invalid
codepoints (surrogates, values above U+10FFFF) produce U+FFFD.

### Wide-string conversion

`wchar_t` is 2 bytes (UTF-16) on Windows and 4 bytes (UTF-32) on Linux/macOS;
the conversions handle both automatically.

```cpp
std::wstring ws  = ghc::utf8::toWString(utf8str);
std::string  u8  = ghc::utf8::toUtf8(ws);
std::string  u8  = ghc::utf8::toUtf8(wideCharPtr);
```

### Heuristic Latin-1 → UTF-8

```cpp
// Returns str unchanged if it is already valid UTF-8.
// Otherwise re-encodes each byte as its Unicode scalar value (Latin-1 → UTF-8).
std::string fixed = ghc::utf8::heuristicUtf8(str);
```

### Word-wrapping

```cpp
// Splits text into lines of at most `width` codepoints.
// Prefers to break at spaces or punctuation; hard-breaks words that are too long.
std::vector<std::string> lines = ghc::utf8::wordWrap(text, 80);
```

### Truncation with ellipsis

```cpp
// Shortens text to at most maxSize codepoints, including the U+2026 '…'.
// Returns the string unchanged if it already fits within maxSize codepoints.
// The side is not defaulted, as the right one depends on the text.
std::string title = ghc::utf8::truncateWithEllipsis(text, 40, ghc::utf8::Ellipsis::AT_END);   // "A long title…"
std::string path = ghc::utf8::truncateWithEllipsis(file, 40, ghc::utf8::Ellipsis::AT_START);  // "…/roms/game.ch8"
```
