# Copyright (c) 2026 Devexperts LLC.
# SPDX-License-Identifier: MPL-2.0

#
# Gets the dxFeed Graal Native SDK and defines its imported target DxFeedGraalNativeSdk (the shared library and the
# headers of the C API). The archive comes from the first of these that is given:
#
#   1. DXFEED_GRAAL_NATIVE_SDK_URL, a CMake variable or an environment variable: the URL or the local path of an SDK
#      archive, for any SDK build (a snapshot, a build of your own). Its SHA-256 may be given with
#      DXFEED_GRAAL_NATIVE_SDK_URL_SHA256; without it the archive is not verified.
#   2. third_party/graal-native-sdk-<version>-<platform>.zip, where third_party is next to the directory of this file:
#      the archives of the bundle, so that the bundle builds without network access. Verified with the SHA-256 of
#      DxFeedGraalNativeSdkVersion.cmake.
#   3. The archive of the platform on the releases page of the SDK on GitHub, verified with the same SHA-256.
#
# An unpacked SDK archive is used as it is with the standard variable of FetchContent:
#   -DFETCHCONTENT_SOURCE_DIR_DXFEEDGRAALNATIVESDK=<the directory with CMakeLists.txt and dxfg_api.h>
#
# Copy this file and DxFeedGraalNativeSdkVersion.cmake into your project to get the SDK the same way.
#

include_guard(GLOBAL)
include(FetchContent)
include("${CMAKE_CURRENT_LIST_DIR}/DxFeedGraalNativeSdkVersion.cmake")

# Empty means the pinned version, so a build directory follows a change of the pin.
set(DXFEED_GRAAL_NATIVE_SDK_VERSION "" CACHE STRING
        "The version of the dxFeed Graal Native SDK (empty: ${DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION}, the pinned one)")

if (DXFEED_GRAAL_NATIVE_SDK_VERSION STREQUAL "")
    set(DXFEED_GRAAL_NATIVE_SDK_VERSION "${DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION}")
endif ()
set(DXFEED_GRAAL_NATIVE_SDK_BASE_URL "${DXFEED_GRAAL_NATIVE_SDK_RELEASES_URL}" CACHE STRING
        "The releases page of the SDK: the archives are <base>v<version>/graal-native-sdk-<version>-<platform>.zip")
set(DXFEED_GRAAL_NATIVE_SDK_URL "$ENV{DXFEED_GRAAL_NATIVE_SDK_URL}" CACHE STRING
        "The URL or the local path of an SDK archive to use instead of the release archive")
set(DXFEED_GRAAL_NATIVE_SDK_URL_SHA256 "" CACHE STRING "The SHA-256 of the archive of DXFEED_GRAAL_NATIVE_SDK_URL")

if (DXFEED_GRAAL_NATIVE_SDK_VERSION VERSION_LESS DXFEED_GRAAL_NATIVE_SDK_MINIMUM_VERSION)
    message(FATAL_ERROR "The QTP writer needs the dxFeed Graal Native SDK ${DXFEED_GRAAL_NATIVE_SDK_MINIMUM_VERSION} "
            "or newer, not ${DXFEED_GRAAL_NATIVE_SDK_VERSION}")
endif ()

# The platform of the archive: <cpu>-<os> as the SDK names its archives.
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _dxfg_cpu)

if (_dxfg_cpu MATCHES "^(amd64|x86_64|x64)$")
    set(_dxfg_cpu amd64)
elseif (_dxfg_cpu MATCHES "^(aarch64|arm64)$")
    set(_dxfg_cpu aarch64)
endif ()

if (WIN32)
    set(DXFEED_GRAAL_NATIVE_SDK_PLATFORM "${_dxfg_cpu}-windows")
elseif (APPLE)
    # The macOS archives name the Intel CPU x86_64; the SDK has none for it since 4.0.0.
    if (_dxfg_cpu STREQUAL "amd64")
        set(_dxfg_cpu x86_64)
    endif ()

    set(DXFEED_GRAAL_NATIVE_SDK_PLATFORM "${_dxfg_cpu}-osx")
else ()
    set(DXFEED_GRAAL_NATIVE_SDK_PLATFORM "${_dxfg_cpu}-linux")
endif ()

set(_dxfg_archive "graal-native-sdk-${DXFEED_GRAAL_NATIVE_SDK_VERSION}-${DXFEED_GRAAL_NATIVE_SDK_PLATFORM}.zip")
get_filename_component(_dxfg_bundled "${CMAKE_CURRENT_LIST_DIR}/../third_party/${_dxfg_archive}" ABSOLUTE)
set(_dxfg_hash "")

if (NOT DXFEED_GRAAL_NATIVE_SDK_URL STREQUAL "")
    # FetchContent takes the backslashes of a Windows path for escapes.
    string(REPLACE "\\" "/" _dxfg_url "${DXFEED_GRAAL_NATIVE_SDK_URL}")

    if (NOT DXFEED_GRAAL_NATIVE_SDK_URL_SHA256 STREQUAL "")
        set(_dxfg_hash URL_HASH "SHA256=${DXFEED_GRAAL_NATIVE_SDK_URL_SHA256}")
    endif ()
else ()
    if (EXISTS "${_dxfg_bundled}")
        set(_dxfg_url "${_dxfg_bundled}")
    else ()
        set(_dxfg_url "${DXFEED_GRAAL_NATIVE_SDK_BASE_URL}v${DXFEED_GRAAL_NATIVE_SDK_VERSION}/${_dxfg_archive}")
    endif ()

    if (DXFEED_GRAAL_NATIVE_SDK_VERSION STREQUAL DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION)
        if (NOT DEFINED DXFEED_GRAAL_NATIVE_SDK_SHA256_${DXFEED_GRAAL_NATIVE_SDK_PLATFORM})
            message(FATAL_ERROR "The dxFeed Graal Native SDK has no archive for ${DXFEED_GRAAL_NATIVE_SDK_PLATFORM}: "
                    "set DXFEED_GRAAL_NATIVE_SDK_URL to an SDK archive built for it")
        endif ()

        set(_dxfg_hash URL_HASH "SHA256=${DXFEED_GRAAL_NATIVE_SDK_SHA256_${DXFEED_GRAAL_NATIVE_SDK_PLATFORM}}")
    else ()
        message(WARNING "No SHA-256 for the dxFeed Graal Native SDK ${DXFEED_GRAAL_NATIVE_SDK_VERSION} (pinned: "
                "${DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION}): the archive is not verified")
    endif ()
endif ()

message(STATUS "dxFeed Graal Native SDK: ${_dxfg_url}")

FetchContent_Declare(DxFeedGraalNativeSdk
        URL "${_dxfg_url}"
        ${_dxfg_hash}
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )

# The archive installs its library only when asked: the sample copies it next to the executable instead.
set(GRAAL_NATIVE_SDK_INSTALL OFF)
FetchContent_MakeAvailable(DxFeedGraalNativeSdk)

if (NOT TARGET DxFeedGraalNativeSdk)
    message(FATAL_ERROR "The SDK archive '${_dxfg_url}' defines no target DxFeedGraalNativeSdk: is it an archive of "
            "the dxFeed Graal Native SDK?")
endif ()
