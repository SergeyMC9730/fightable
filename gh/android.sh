#!/usr/bin/env bash

set -eo pipefail
repo=$(cd "${1:?Pass the repository path}" && pwd)
abi=${2:?Pass the Android ABI}
cd "$repo"
source setup_android_vars.sh
source translate_abi.sh "$abi"

jobs=${ANDROID_BUILD_JOBS:-$(nproc)}
toolchain="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64"
sysroot="$toolchain/sysroot/usr"
sysroot_lib="$sysroot/lib/$SYSROOT_LIB"
dependency_include="$sysroot/include"
dependency_lib="$sysroot_lib"
dependency_logs="$repo/logs"
if [[ -n ${ANDROID_DEPENDENCY_OUTPUT:-} ]]; then
    dependency_include="$ANDROID_DEPENDENCY_OUTPUT/include"
    dependency_lib="$ANDROID_DEPENDENCY_OUTPUT/lib"
    dependency_logs=${ANDROID_DEPENDENCY_LOGS:-"$(dirname "$ANDROID_DEPENDENCY_OUTPUT")/logs"}
    mkdir -p "$dependency_include" "$dependency_lib"
fi

deps=$(mktemp -d)
trap 'rm -rf -- "$deps"' EXIT
mkdir -p "$dependency_logs"
cd "$deps"

wget -nv --timeout=30 --tries=3 https://lib.openmpt.org/files/libopenmpt/src/libopenmpt-0.7.13+release.makefile.tar.gz
wget -nv --timeout=30 --tries=3 https://ftp.gnu.org/gnu/libmicrohttpd/libmicrohttpd-1.0.5.tar.gz
git init -q libcurl-android
git -C libcurl-android fetch --depth 1 https://github.com/ibaoger/libcurl-android.git bd9025ff91604f3e43115054c608fccc92f98815
git -C libcurl-android checkout -q --detach FETCH_HEAD
git -C libcurl-android submodule update --init --depth 1

compile_mpt() (
    mkdir -p openmpt/jni
    tar -xf libopenmpt-0.7.13+release.makefile.tar.gz --strip-components=1 -C openmpt/jni
    cd openmpt
    cp jni/build/android_ndk/*.mk jni/
    "$ANDROID_NDK/ndk-build" -j "$jobs" APP_ABI="$abi" APP_PLATFORM="$APP_PLATFORM"
    cp "libs/$abi/libopenmpt.so" "$dependency_lib/"
    mkdir -p "$dependency_include/libopenmpt"
    cp jni/libopenmpt/*.h* "$dependency_include/libopenmpt/"
)

compile_mhd() (
    tar -xf libmicrohttpd-1.0.5.tar.gz
    cd libmicrohttpd-1.0.5
    export CC="$toolchain/bin/$CLANG_TARGET$ANDROID_API-clang"
    export AR="$toolchain/bin/llvm-ar"
    export RANLIB="$toolchain/bin/llvm-ranlib"
    ./configure --host="$SYSROOT_LIB" --prefix="$deps/microhttpd" \
        --enable-shared --disable-static --disable-https --disable-doc --disable-examples
    make -j "$jobs"
    make install
    cp "$deps/microhttpd/lib/libmicrohttpd.so" "$dependency_lib/"
    cp "$deps/microhttpd/include/microhttpd.h" "$dependency_include/"
)

compile_curl() (
    cd libcurl-android
    bash build_for_android.sh
    cp -R jni/curl/include/curl "$dependency_include/"
    cp "libs/$NDK_ABI_B/libcurl.so" "$dependency_lib/"
    cp "jni/build/openssl/$NDK_ABI_B/lib/"lib{ssl,crypto}.{a,so} "$dependency_lib/"
    if [[ -z ${ANDROID_DEPENDENCY_OUTPUT:-} ]]; then
        cp "jni/build/zlib/$NDK_ABI_B/lib/"libz.{a,so} "$dependency_lib/"
    fi
)

compile_mpt 2>&1 | tee "$dependency_logs/compile_mpt.txt"
compile_mhd 2>&1 | tee "$dependency_logs/compile_mhd.txt"
compile_curl 2>&1 | tee "$dependency_logs/compile_curl.txt"

if [[ -n ${ANDROID_DEPENDENCY_OUTPUT:-} ]]; then
    exit 0
fi

cd "$repo"
bash setup_android_build.sh "$abi" 2>&1 | tee logs/configure_fightable.txt
bash compile_android_arch.sh "$abi" 2>&1 | tee logs/compile_fightable.txt
