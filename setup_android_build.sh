#!/usr/bin/env bash

set -eo pipefail
source setup_android_vars.sh

ABI=${2:-${1:?Pass the Android ABI}}
BPATH=build_android_$ABI
dependency_args=()
if [[ -n ${ANDROID_DEPS_DIR:-} ]]; then
    dependency_args=(
        -DCURL_INC="$ANDROID_DEPS_DIR/include" -DCURL_LIB="$ANDROID_DEPS_DIR/lib/libcurl.so"
        -DOPENMPT_INC="$ANDROID_DEPS_DIR/include" -DOPENMPT_LIB="$ANDROID_DEPS_DIR/lib/libopenmpt.so"
        -DMICROHTTPD_INC="$ANDROID_DEPS_DIR/include" -DMICROHTTPD_LIB="$ANDROID_DEPS_DIR/lib/libmicrohttpd.so"
    )
fi

cmake -S . -B "$BPATH" \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$ABI" -DANDROID_PLATFORM="$APP_PLATFORM" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -DDISABLE_MP_SERVER=0 -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    "${dependency_args[@]}"
