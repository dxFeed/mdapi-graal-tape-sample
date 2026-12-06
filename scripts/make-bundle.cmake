# Copyright (c) 2026 Devexperts LLC.
# SPDX-License-Identifier: MPL-2.0

#
# Makes the source bundle mdapi-graal-tape-sample-<version>-sources.zip: the sources of the sample with the SDK archives
# of every platform in third_party, so that the sample builds on each of them without network access. Run it from any
# directory:
#
#   cmake [-DOUTPUT_DIR=<dir>] [-DBUNDLE_VERSION=<text>] [-DSDK_ARCHIVE_DIR=<dir>] [-DPLATFORMS=<list>]
#         -P scripts/make-bundle.cmake
#
#   OUTPUT_DIR       where the zip goes (default: dist in the sample)
#   BUNDLE_VERSION   the version in the name of the zip (default: sdk-<the SDK version>)
#   SDK_ARCHIVE_DIR  a directory that already has the SDK archives (searched recursively); the others are downloaded
#   PLATFORMS        the SDK archives to bundle (default: all of cmake/DxFeedGraalNativeSdkVersion.cmake)
#
# Every archive is checked against the SHA-256 of cmake/DxFeedGraalNativeSdkVersion.cmake.
#

cmake_minimum_required(VERSION 3.21)

get_filename_component(SAMPLE_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
include("${SAMPLE_DIR}/cmake/DxFeedGraalNativeSdkVersion.cmake")

set(VERSION "${DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION}")

if (NOT DEFINED OUTPUT_DIR)
    set(OUTPUT_DIR "${SAMPLE_DIR}/dist")
endif ()

if (NOT DEFINED BUNDLE_VERSION)
    set(BUNDLE_VERSION "sdk-${VERSION}")
endif ()

if (NOT DEFINED PLATFORMS)
    set(PLATFORMS amd64-windows amd64-linux aarch64-linux x86_64-osx aarch64-osx)
endif ()

get_filename_component(OUTPUT_DIR "${OUTPUT_DIR}" ABSOLUTE)

set(NAME "mdapi-graal-tape-sample-${BUNDLE_VERSION}-sources")
set(STAGE "${OUTPUT_DIR}/stage")
set(ROOT "${STAGE}/${NAME}")

file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${ROOT}/third_party")

# The sources: what the build needs and the texts.
foreach (item CMakeLists.txt LICENSE README.md cmake docs src scripts)
    file(COPY "${SAMPLE_DIR}/${item}" DESTINATION "${ROOT}")
endforeach ()

foreach (platform IN LISTS PLATFORMS)
    set(archive "graal-native-sdk-${VERSION}-${platform}.zip")
    set(hash "${DXFEED_GRAAL_NATIVE_SDK_SHA256_${platform}}")
    set(target "${ROOT}/third_party/${archive}")

    if (hash STREQUAL "")
        message(FATAL_ERROR "No SHA-256 of ${archive} in cmake/DxFeedGraalNativeSdkVersion.cmake")
    endif ()

    set(found "")

    if (DEFINED SDK_ARCHIVE_DIR)
        file(GLOB_RECURSE found "${SDK_ARCHIVE_DIR}/${archive}")
    endif ()

    if (found)
        list(GET found 0 found)
        message(STATUS "Bundling ${found}")
        file(COPY_FILE "${found}" "${target}")
    else ()
        set(url "${DXFEED_GRAAL_NATIVE_SDK_RELEASES_URL}v${VERSION}/${archive}")
        message(STATUS "Downloading ${url}")
        file(DOWNLOAD "${url}" "${target}" STATUS status TLS_VERIFY ON)
        list(GET status 0 code)

        if (NOT code EQUAL 0)
            message(FATAL_ERROR "Cannot download ${url}: ${status}")
        endif ()
    endif ()

    file(SHA256 "${target}" actual)

    if (NOT actual STREQUAL hash)
        message(FATAL_ERROR "The SHA-256 of ${archive} is ${actual}, not ${hash}")
    endif ()
endforeach ()

file(REMOVE "${OUTPUT_DIR}/${NAME}.zip")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${OUTPUT_DIR}/${NAME}.zip" --format=zip "${NAME}"
        WORKING_DIRECTORY "${STAGE}" RESULT_VARIABLE result)

if (NOT result EQUAL 0)
    message(FATAL_ERROR "Cannot make ${OUTPUT_DIR}/${NAME}.zip")
endif ()

file(REMOVE_RECURSE "${STAGE}")
file(SHA256 "${OUTPUT_DIR}/${NAME}.zip" bundleHash)
message(STATUS "The bundle: ${OUTPUT_DIR}/${NAME}.zip (SHA-256 ${bundleHash})")
