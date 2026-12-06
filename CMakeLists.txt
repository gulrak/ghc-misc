cmake_minimum_required(VERSION 3.20)
project(ghc-misc VERSION 0.2.0 LANGUAGES CXX)

option(GHC_MISC_BUILD_TESTS    "Build tests"    ${PROJECT_IS_TOP_LEVEL})
option(GHC_MISC_BUILD_EXAMPLES "Build examples" ${PROJECT_IS_TOP_LEVEL})
option(GHC_MISC_INSTALL        "Generate install targets" ${PROJECT_IS_TOP_LEVEL})
option(GHC_MISC_OCTO_TESTS     "Download c-octo GIF cartridges and run regression tests against them" OFF)

# A parent project that already provides fmt::fmt (e.g. via FetchContent) keeps its fmt
if(NOT TARGET fmt::fmt)
    find_package(fmt QUIET)
    if(NOT fmt_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            fmt
            URL "https://github.com/fmtlib/fmt/releases/download/11.1.4/fmt-11.1.4.zip"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(fmt)
    endif()
endif()

# Interface library: all headers (no compiled code)
add_library(ghc_misc_headers INTERFACE)
add_library(ghc::misc_headers ALIAS ghc_misc_headers)
set_target_properties(ghc_misc_headers PROPERTIES EXPORT_NAME misc_headers)
target_include_directories(ghc_misc_headers
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(ghc_misc_headers INTERFACE fmt::fmt)
target_compile_features(ghc_misc_headers INTERFACE cxx_std_20)

# Static library: compiled parts (cprint) + all headers via ghc_misc_headers
add_library(ghc_misc STATIC src/cprint.cpp)
add_library(ghc::misc ALIAS ghc_misc)
set_target_properties(ghc_misc PROPERTIES EXPORT_NAME misc)
target_link_libraries(ghc_misc PUBLIC ghc_misc_headers)

if(GHC_MISC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

if(GHC_MISC_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(GHC_MISC_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    install(TARGETS ghc_misc ghc_misc_headers
        EXPORT ghc-misc-targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(EXPORT ghc-misc-targets
        FILE ghc-misc-targets.cmake
        NAMESPACE ghc::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ghc-misc
    )

    configure_package_config_file(
        cmake/ghc-misc-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/ghc-misc-config.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ghc-misc
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/ghc-misc-config-version.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ghc-misc-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ghc-misc-config-version.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ghc-misc
    )
endif()
