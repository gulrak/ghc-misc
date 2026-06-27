cmake_minimum_required(VERSION 3.20)
project(ghc-misc-tests)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY "https://github.com/catchorg/Catch2.git"
    GIT_TAG "v3.9.0"
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(ghc-misc-tests bit_tests.cpp span_tests.cpp lzw_tests.cpp cli_test.cpp)
target_link_libraries(ghc-misc-tests PRIVATE ghc::misc_headers Catch2::Catch2WithMain)
target_compile_definitions(ghc-misc-tests PRIVATE COMPILE_TIME_TESTS)
catch_discover_tests(ghc-misc-tests)
