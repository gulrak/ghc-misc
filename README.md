# ghc::misc

A set of small C++ utilities I use across projects. Previously I copied headers between repos; 
fixes would diverge and I'd end up with three versions of the same thing. This keeps them in one place.

All headers live in `include/ghc/`. `cprint.cpp` is the only compiled source — everything else is header-only.

One honest caveat: this is a personal toolbox, not a production library.
The components do what I need for my side projects; some have been sitting here for
years without seeing much use beyond my own code. If something breaks, patches are
welcome, but don't put this in a system where reliability actually matters.

## Contents

| Header | What it does |
|--------|-------------|
| `bit.hpp` | C++20 `<bit>` functions (`bit_cast`, `countl_zero`, `rotr`, etc.) backported to C++17 |
| `bitenum.hpp` | `GHC_ENUM_ENABLE_BIT_OPERATIONS(Enum)` macro — adds `&`, `\|`, `^`, `~` operators to a scoped enum |
| `cli.hpp` | Command-line argument parser |
| `cprint.hpp` | Colored terminal output using [fmtlib](https://github.com/fmtlib/fmt); includes a `ProgressBar` class |
| `fpscount.hpp` | FPS and Mips counter for real-time loops (emulators, games) |
| `gifimage.hpp` | GIF decoder |
| `hexdump.hpp` | `hexDump()` and `hexCode()` — write a byte buffer to an ostream as formatted hex |
| `lzw.hpp` | GIF-compatible LZW encoder and decoder |
| `random.hpp` | LCG and Mersenne Twister wrappers. Not for cryptographic use. |
| `sha1.hpp` | SHA-1 (public domain; see file header for full attribution) |
| `span.hpp` | `std::span` for C++17; falls back to the standard one on C++20 |
| `span2d.hpp` | Non-owning 2D view over contiguous memory with stride support, useful for image buffers |
| `utf8.hpp` | UTF-8 encode/decode utilities |

## Requirements

- CMake 3.20+
- A C++20 compiler
- [fmtlib](https://github.com/fmtlib/fmt) — fetched automatically via FetchContent if not installed

## Using it

### As a subdirectory

```cmake
add_subdirectory(path/to/ghc/misc)
target_link_libraries(myapp PRIVATE ghc::misc)
```

### Via find_package (after installing)

```cmake
find_package(ghc-misc REQUIRED)
target_link_libraries(myapp PRIVATE ghc::misc)
```

### Which target

- **`ghc::misc`** — static library; compiles `cprint.cpp` and links fmt. Use this if you want `cprint.hpp`.
- **`ghc::misc_headers`** — interface target, no compiled code. Use this for everything else.

Both targets require C++20 and bring in fmt transitively.

## Building

```sh
cmake -B build
cmake --build build
```

Tests and examples only build when this is the top-level project. To enable them explicitly:

```sh
cmake -B build -DGHC_MISC_BUILD_TESTS=ON -DGHC_MISC_BUILD_EXAMPLES=ON
cmake --build build
ctest --test-dir build
```

Tests use [Catch2](https://github.com/catchorg/Catch2), fetched automatically.

## License

MIT for everything I wrote. `sha1.hpp` is public domain — see the file header for the original authors.
