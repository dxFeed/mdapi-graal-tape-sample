# Copyright (c) 2026 Devexperts LLC.
# SPDX-License-Identifier: MPL-2.0

# The release of the dxFeed Graal Native SDK that the sample is built and tested with, and the SHA-256 of its archives
# from the releases page of the SDK on GitHub. The build (DxFeedGraalNativeSdk.cmake) and the bundle
# (scripts/make-bundle.cmake) read them from here. The tape writer (dxfg_v4_tape_*) is in 3.20.0 and later.

set(DXFEED_GRAAL_NATIVE_SDK_PINNED_VERSION "3.20.0")
set(DXFEED_GRAAL_NATIVE_SDK_MINIMUM_VERSION "3.20.0")
set(DXFEED_GRAAL_NATIVE_SDK_RELEASES_URL "https://github.com/dxFeed/dxfeed-graal-native-sdk/releases/download/")

set(DXFEED_GRAAL_NATIVE_SDK_SHA256_amd64-windows "3b91aaa3f4067c4aabb3f7f2fe8123ded43bf67c10d6364226acbcd7b713fba9")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_amd64-linux "e25b24a8255efbbb9d5b46c7dc6fba1d53a177b353301682ad705b46ecae153a")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_aarch64-linux "0238ccd3755509d049e5536f3e185fb98926684eab97d64e587f4dd9db40daf2")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_x86_64-osx "0550a81d9d49696bb8c982b7416143a2dd26763fe823cf93606fb9d4776f7deb")
set(DXFEED_GRAAL_NATIVE_SDK_SHA256_aarch64-osx "6fbf39da2eec26fe78a0e64bd048909da2137873c50ae853494e09725c4be6d2")
