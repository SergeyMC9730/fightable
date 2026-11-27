#!/usr/bin/env bash
set -euo pipefail

usage() {
    cat <<'USAGE'
Usage: ./test_android.sh [--serial SERIAL] [--build-only ABI] [--fresh]

Build and sign bin/app.apk, then install it and check that Fightable starts.
Enable USB debugging and authorize the computer on the phone before running.
Use --serial or ANDROID_SERIAL to select a device when several are connected.
Use --fresh to rebuild dependencies from source and recompile the game.
Supported ABIs: arm64-v8a, armeabi-v7a, x86_64.

Set ANDROID_SDK_ROOT (or ANDROID_HOME) to an SDK with Platform 26, Build
Tools, and an NDK. A JDK, CMake, and the CI dependency build tools are needed.
ANDROID_DEPS_DIR can point to an ABI-specific prefix with include/ and lib/
containing prebuilt curl, openmpt, and microhttpd. It seeds an empty cache.
Otherwise dependencies are built by the CI script and cached under
.cache/fightable-android/. --fresh replaces the cache from source.
ANDROID_DEBUG_KEYSTORE defaults to bin/fightable-debug.keystore. To update a
previous debug install, use its existing key (androiddebugkey / android).
USAGE
}

fail() {
    printf '%s\n' "$*" >&2
    exit 1
}

serial=${ANDROID_SERIAL:-}
build_only=false
fresh=false
abi=
while (($#)); do
    case $1 in
        --fresh) fresh=true ;;
        --help|-h) usage; exit 0 ;;
        --serial) serial=${2:?Pass a device serial}; shift ;;
        --build-only) build_only=true; abi=${2:?Pass an ABI}; shift ;;
        *) usage >&2; exit 2 ;;
    esac
    shift
done

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd "$repo"
source setup_android_vars.sh
adb_cmd=(adb)
if [[ -x "$ANDROID_SDK/platform-tools/adb" ]]; then
    adb_cmd=("$ANDROID_SDK/platform-tools/adb")
fi
if [[ -n $serial ]]; then
    adb_cmd+=(-s "$serial")
fi

if ! $build_only; then
    "${adb_cmd[@]}" get-state >/dev/null ||
        fail 'Connect and authorize your phone in ADB, or select it with --serial.'
    device_abis=$("${adb_cmd[@]}" shell getprop ro.product.cpu.abilist | tr -d '\r')
    IFS=, read -ra supported_by_device <<< "$device_abis"
    for candidate in "${supported_by_device[@]}"; do
        case $candidate in
            arm64-v8a|armeabi-v7a|x86_64) abi=$candidate; break ;;
        esac
    done
fi

case $abi in
    arm64-v8a|armeabi-v7a|x86_64) ;;
    *) fail "No supported Android ABI selected (${abi:-${device_abis:-none}})." ;;
esac

for path in "$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
    "$ANDROID_SDK/platforms/android-$ANDROID_API/android.jar" \
    "$BUILD_TOOLS/"{aapt,d8,zipalign,apksigner}; do
    [[ -f $path ]] || fail "Missing Android SDK component: $path"
done

printf 'Building Fightable for %s\n' "$abi"
source translate_abi.sh "$abi"
sysroot_lib="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/$SYSROOT_LIB"
cache_root="$repo/.cache/fightable-android"
mkdir -p "$cache_root"
exec {build_lock}>"$cache_root/build.lock"
flock -n "$build_lock" || fail 'Another Android test build is running in this checkout.'

cache="$cache_root/$NDK_VERSION/$abi"
deps="$cache/deps"
build_dir="$repo/build/android-phone/$NDK_VERSION/$abi"
cache_ready() {
    [[ -f "$1/include/curl/curl.h" &&
       -f "$1/include/libopenmpt/libopenmpt.h" &&
       -f "$1/include/microhttpd.h" &&
       -f "$1/lib/libcurl.so" &&
       -f "$1/lib/libopenmpt.so" &&
       -f "$1/lib/libmicrohttpd.so" ]]
}

if $fresh || ! cache_ready "$deps"; then
    mkdir -p "$cache"
    pending=$(mktemp -d "$cache/deps.XXXXXX")
    trap 'rm -rf -- "$pending"' EXIT
    if ! $fresh && [[ -n ${ANDROID_DEPS_DIR:-} ]]; then
        cache_ready "$ANDROID_DEPS_DIR" || fail "Incomplete dependency prefix: $ANDROID_DEPS_DIR"
        printf 'Seeding dependency cache from %s\n' "$ANDROID_DEPS_DIR"
        cp -RL "$ANDROID_DEPS_DIR/include" "$ANDROID_DEPS_DIR/lib" "$pending/"
    else
        printf 'Building Android dependencies from source\n'
        ANDROID_DEPENDENCY_OUTPUT="$pending" bash gh/android.sh "$repo" "$abi"
    fi
    cache_ready "$pending" || fail 'Dependency build did not produce the required headers and libraries.'
    rm -rf -- "$deps" "$build_dir"
    mv -- "$pending" "$deps"
    trap - EXIT
else
    printf 'Using cached Android dependencies in %s\n' "$deps"
fi

cmake -S . -B "$build_dir" \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$abi" -DANDROID_PLATFORM="$APP_PLATFORM" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -DDISABLE_MP_SERVER=OFF \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCURL_INC="$deps/include" -DCURL_LIB="$deps/lib/libcurl.so" \
    -DOPENMPT_INC="$deps/include" -DOPENMPT_LIB="$deps/lib/libopenmpt.so" \
    -DMICROHTTPD_INC="$deps/include" -DMICROHTTPD_LIB="$deps/lib/libmicrohttpd.so"
cmake --build "$build_dir" --target fightable --parallel "${ANDROID_BUILD_JOBS:-$(nproc)}"

stage=$(mktemp -d "$build_dir/apk-libs.XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
mkdir -p "$stage/$abi"
cp "$build_dir/libfightable.so" "$sysroot_lib/libc++_shared.so" "$deps/lib/"*.so "$stage/$abi/"
if [[ -f "$build_dir/ext/cJSON/libcjson.so" ]]; then
    cp "$build_dir/ext/cJSON/libcjson.so" "$stage/$abi/"
fi

ANDROID_APK_LIB_ROOT="$stage" bash android_setup.sh
apk="$repo/bin/app.apk"
keystore=${ANDROID_DEBUG_KEYSTORE:-"$repo/bin/fightable-debug.keystore"}
if [[ ! -f "$keystore" ]]; then
    mkdir -p -- "$(dirname -- "$keystore")"
    (umask 077
     keytool -genkeypair -keystore "$keystore" -storepass android \
        -alias androiddebugkey -keypass android -dname 'CN=Android Debug' \
        -keyalg RSA -keysize 2048 -validity 10000 -storetype JKS)
fi
"$BUILD_TOOLS/apksigner" sign --ks "$keystore" --ks-pass pass:android \
    --key-pass pass:android --ks-key-alias androiddebugkey "$apk"
"$BUILD_TOOLS/apksigner" verify "$apk"
apk_entries=$(unzip -Z1 "$apk")
for entry in classes.dex assets/fightable-assets.list "lib/$abi/libfightable.so"; do
    grep -Fxq "$entry" <<< "$apk_entries" || fail "Missing $entry in $apk."
done
printf 'Signed APK written to %s\n' "$apk"

if ! $build_only; then
    "${adb_cmd[@]}" install -r "$apk" ||
        fail 'Install failed. If Android reports a signature mismatch, set ANDROID_DEBUG_KEYSTORE to the key used for the installed APK.'
    "${adb_cmd[@]}" shell am force-stop "$PACKAGE_NAME"
    if launch=$("${adb_cmd[@]}" shell am start -W -n "$PACKAGE_NAME/.FightableActivity" 2>&1); then
        printf '%s\n' "$launch"
        if grep -q '^Status: ok' <<< "$launch"; then
            sleep 3
            if "${adb_cmd[@]}" shell pidof "$PACKAGE_NAME" >/dev/null; then
                printf 'Fightable passed the startup smoke test. The game is open on your phone.\n'
                exit 0
            fi
        fi
    else
        printf '%s\n' "$launch" >&2
    fi
    "${adb_cmd[@]}" logcat -d -b crash -t 80 >&2 || true
    fail 'Fightable failed the startup smoke test.'
fi
