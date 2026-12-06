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

# The SDK library goes next to the executable, which finds it there: Windows looks in the directory of the executable,
# Linux and macOS by the rpath.
if (APPLE)
    set_target_properties(TapeSample PROPERTIES BUILD_RPATH "@loader_path")
elseif (UNIX)
    set_target_properties(TapeSample PROPERTIES BUILD_RPATH "$ORIGIN")
endif ()

add_custom_command(TARGET TapeSample POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:DxFeedGraalNativeSdk> $<TARGET_FILE_DIR:TapeSample>
        )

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
