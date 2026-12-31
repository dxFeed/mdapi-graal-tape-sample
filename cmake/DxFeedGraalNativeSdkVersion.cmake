# Copyright (c) 2026 Devexperts LLC.
# SPDX-License-Identifier: MPL-2.0

# The release of the dxFeed Graal Native SDK that the sample is built and tested with, and the SHA-256 of its archives
# from the releases page of the SDK on GitHub. The build (DxFeedGraalNativeSdk.cmake) and the bundle
# (scripts/make-bundle.cmake) read them from here. The QTP writer (dxfg_v4_qtp_*) is in 3.21.0 and later.

set(DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION "4.0.0")
set(DXFEED_GRAAL_NATIVE_SDK_MINIMUM_VERSION "3.21.0")
set(DXFEED_GRAAL_NATIVE_SDK_RELEASES_URL "https://github.com/dxFeed/dxfeed-graal-native-sdk/releases/download/")

set(DXFEED_GRAAL_NATIVE_SDK_SHA256_amd64-windows "1645a09b76273ed9948ab77d43986eecec86071827bc430d42eb5f5e3610eeb7")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_amd64-linux "e06410baf4a7ccf3c7993067848b8b4976f3dc2700c9c6cfe9a358787657b702")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_aarch64-linux "1987ac4c71b91910f9ab87443634549afc4c964e93f96c599ec9d7307a2d7621")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_aarch64-osx "3793e021fff0c2e4872c3b4a0205ef6335c8cdc1dff52a39eca66848efc8ea1b")
