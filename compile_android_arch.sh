#!/usr/bin/env bash

set -eo pipefail
source setup_android_vars.sh

abi=${2:-${1:?Pass the Android ABI}}
source translate_abi.sh "$abi"

build_dir="build_android_$abi"
lib_dir="lib/$abi"
sysroot_lib="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/$SYSROOT_LIB"

cmake --build "$build_dir" --target fightable --parallel "${ANDROID_BUILD_JOBS:-$(nproc)}"

mkdir -p "$lib_dir"
cp "$build_dir/libfightable.so" "$lib_dir/"
if [[ -f "$build_dir/ext/cJSON/libcjson.so" ]]; then
    cp "$build_dir/ext/cJSON/libcjson.so" "$lib_dir/"
fi
dependency_lib="$sysroot_lib"
if [[ -n ${ANDROID_DEPS_DIR:-} ]]; then
    dependency_lib="$ANDROID_DEPS_DIR/lib"
fi
cp "$sysroot_lib/libc++_shared.so" "$dependency_lib"/lib{microhttpd,openmpt,curl,ssl,crypto}.so "$lib_dir/"
