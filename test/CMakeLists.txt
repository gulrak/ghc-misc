cmake_minimum_required(VERSION 3.20)
project(ghc-misc-tests)

include(FetchContent)
FetchContent_Declare(
    Catch2
    URL "https://github.com/catchorg/Catch2/archive/refs/tags/v3.9.0.tar.gz"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(ghc-misc-tests bit_tests.cpp span_tests.cpp lzw_tests.cpp cli_test.cpp gifimage_tests.cpp fpscount_tests.cpp utf8_tests.cpp)
target_link_libraries(ghc-misc-tests PRIVATE ghc::misc Catch2::Catch2WithMain)
target_compile_definitions(ghc-misc-tests PRIVATE COMPILE_TIME_TESTS)
catch_discover_tests(ghc-misc-tests)

if(GHC_MISC_OCTO_TESTS)
    set(OCTO_GIF_DIR "${CMAKE_CURRENT_BINARY_DIR}/octo_carts")
    file(MAKE_DIRECTORY "${OCTO_GIF_DIR}")

    set(_OCTO_BASE "https://raw.githubusercontent.com/JohnEarnest/c-octo/main/carts")
    set(_OCTO_CARTS
        chickenscratch
        contagious
        garlicscape
        murder
        superneatboy
        test_badcode
        test_optimized
        test_tiny
    )
    foreach(_cart IN LISTS _OCTO_CARTS)
        set(_dest "${OCTO_GIF_DIR}/${_cart}.gif")
        if(NOT EXISTS "${_dest}")
            message(STATUS "Downloading c-octo cart: ${_cart}.gif")
            file(DOWNLOAD "${_OCTO_BASE}/${_cart}.gif" "${_dest}"
                STATUS _status
                TLS_VERIFY ON)
            list(GET _status 0 _code)
            list(GET _status 1 _msg)
            if(NOT _code EQUAL 0)
                message(FATAL_ERROR "Failed to download ${_cart}.gif: ${_msg}")
            endif()
        endif()
    endforeach()

    add_executable(ghc-octo-tests octo_gifimage_tests.cpp)
    target_link_libraries(ghc-octo-tests PRIVATE ghc::misc Catch2::Catch2WithMain)
    target_compile_definitions(ghc-octo-tests PRIVATE
        OCTO_GIF_DIR="${OCTO_GIF_DIR}"
    )
    catch_discover_tests(ghc-octo-tests)
endif()
