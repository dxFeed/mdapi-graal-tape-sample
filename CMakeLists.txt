# Copyright (c) 2026 Devexperts LLC.
# SPDX-License-Identifier: MPL-2.0

cmake_minimum_required(VERSION 3.21)

project(MdapiGraalTapeSample LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "The build type" FORCE)
endif ()

# The SDK: the imported target DxFeedGraalNativeSdk (see the file for where the archive comes from).
include(cmake/DxFeedGraalNativeSdk.cmake)

add_executable(TapeSample
        src/main.cpp
        src/Options.cpp
        src/Options.hpp
        src/QuoteGenerator.hpp
        src/TapeWriter.hpp
        src/Verify.cpp
        src/Verify.hpp
        )

target_link_libraries(TapeSample PRIVATE DxFeedGraalNativeSdk)

if (MSVC)
    target_compile_options(TapeSample PRIVATE /W4 /permissive- /utf-8)
else ()
    target_compile_options(TapeSample PRIVATE -Wall -Wextra -Wpedantic)
endif ()

# Linux: the C++ runtime is linked in, so the executable needs only the glibc of the system (and the SDK library).
if (UNIX AND NOT APPLE)
    target_link_options(TapeSample PRIVATE -static-libstdc++ -static-libgcc)
endif ()

# The SDK library goes next to the executable, which finds it there: Windows looks in the directory of the executable,
# Linux and macOS by the rpath. The rpath is only that directory, in the build tree and in the binary bundle alike.
if (APPLE)
    set_target_properties(TapeSample PROPERTIES INSTALL_RPATH "@loader_path")
elseif (UNIX)
    set_target_properties(TapeSample PROPERTIES INSTALL_RPATH "$ORIGIN")
endif ()

set_target_properties(TapeSample PROPERTIES BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH_USE_LINK_PATH OFF)

add_custom_command(TARGET TapeSample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:DxFeedGraalNativeSdk> $<TARGET_FILE_DIR:TapeSample>
        )

# The binary bundle (cpack in the build directory): the executable, the SDK library, the run guide and the licenses in
# one directory, which runs wherever it is unpacked.
set(TAPE_SAMPLE_BUNDLE_VERSION "" CACHE STRING "The version in the name of the binary bundle (empty: sdk-<SDK version>)")
set(_bundle_version "${TAPE_SAMPLE_BUNDLE_VERSION}")

if (_bundle_version STREQUAL "")
    set(_bundle_version "sdk-${DXFEED_GRAAL_NATIVE_SDK_VERSION}")
endif ()

install(TARGETS TapeSample RUNTIME DESTINATION .)
install(FILES $<TARGET_FILE:DxFeedGraalNativeSdk> DESTINATION .)
install(FILES docs/RUNNING.md DESTINATION . RENAME README.md)
install(FILES LICENSE DESTINATION .)
install(FILES "${dxfeedgraalnativesdk_SOURCE_DIR}/LICENSE" DESTINATION . RENAME LICENSE-dxfeed-graal-native-sdk)

if (MSVC)
    # The SDK library and the executable need the Visual C++ runtime: it goes into the bundle, so that the bundle runs
    # where the Visual C++ Redistributable is not installed. The Universal CRT is a part of Windows 10 and newer.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    set(CMAKE_INSTALL_UCRT_LIBRARIES OFF)
    include(InstallRequiredSystemLibraries)
endif ()

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME "mdapi-graal-tape-sample-${_bundle_version}-${DXFEED_GRAAL_NATIVE_SDK_PLATFORM}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/dist")
include(CPack)

# ctest: write a binary and a text tape and read each back through the feed of the SDK. The "partial" tests end with a
# part of a batch and give the symbols unequal numbers of records; "empty" writes a tape of no records.
enable_testing()

add_test(NAME binary COMMAND TapeSample --format binary --records 200000 --verify tape-binary.qds)
add_test(NAME text COMMAND TapeSample --format text --records 200000 --verify tape-text.qds)
add_test(NAME binary-partial COMMAND TapeSample --format binary --records 1234 --symbols 7 --batch 10
        --verify tape-binary-partial.qds)
add_test(NAME text-partial COMMAND TapeSample --format text --records 1234 --symbols 7 --batch 10
        --verify tape-text-partial.qds)
add_test(NAME binary-few COMMAND TapeSample --format binary --records 3 --verify tape-binary-few.qds)
add_test(NAME binary-empty COMMAND TapeSample --format binary --records 0 --verify tape-binary-empty.qds)
