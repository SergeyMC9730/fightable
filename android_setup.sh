#!/usr/bin/env bash

set -eo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
source setup_android_vars.sh

android_jar="$ANDROID_SDK/platforms/android-$ANDROID_API/android.jar"
for path in "$android_jar" "$BUILD_TOOLS/aapt" "$BUILD_TOOLS/d8" "$BUILD_TOOLS/zipalign"; do
    if [[ ! -f "$path" ]]; then
        echo "Missing Android SDK component: $path" >&2
        exit 1
    fi
done

mkdir -p bin
stage=$(mktemp -d "$PWD/bin/apk.XXXXXX")
trap 'rm -r -- "$stage"' EXIT
mkdir -p "$stage/assets" "$stage/classes"
cp -R src/assets/. "$stage/assets/"

(
    cd "$stage/assets"
    find . -type f -print0 | LC_ALL=C sort -z |
        while IFS= read -r -d '' asset; do
            digest=$(sha256sum < "$asset")
            printf '%s %s\n' "${digest%% *}" "${asset#./}"
        done > "$stage/assets.list"
)
mv "$stage/assets.list" "$stage/assets/fightable-assets.list"

javac -source 8 -target 8 -classpath "$android_jar" -d "$stage/classes" android/FightableActivity.java
jar cf "$stage/fightable.jar" -C "$stage/classes" .
"$BUILD_TOOLS/d8" --lib "$android_jar" --min-api "$ANDROID_API" --output "$stage" "$stage/fightable.jar"

shopt -s nullglob
native_lib_root=${ANDROID_APK_LIB_ROOT:-lib}
abis=0
for abi in arm64-v8a armeabi-v7a x86_64 x86; do
    for directory in "$native_lib_root/$abi" "$native_lib_root"/android-artifact-*/"$abi"; do
        if [[ -f "$directory/libfightable.so" ]]; then
            mkdir -p "$stage/lib/$abi"
            cp "$directory/"*.so "$stage/lib/$abi/"
            abis=$((abis + 1))
            break
        fi
    done
done
if (( abis == 0 )); then
    echo "No Android libfightable.so found under $native_lib_root/" >&2
    exit 1
fi

"$BUILD_TOOLS/aapt" package -f -I "$android_jar" -M AndroidManifest.xml \
    -A "$stage/assets" -S res -F "$stage/unsigned.apk"
(
    cd "$stage"
    "$BUILD_TOOLS/aapt" add unsigned.apk classes.dex lib/*/*.so
)
"$BUILD_TOOLS/zipalign" -f 4 "$stage/unsigned.apk" bin/app.apk
