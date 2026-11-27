#!/usr/bin/env bash

set -euo pipefail
cd "${1:?Pass the repository path}"
source setup_android_vars.sh

bash android_setup.sh

apk_entries=$(unzip -Z1 bin/app.apk)
for entry in classes.dex assets/fightable-assets.list; do
    if ! grep -Fxq "$entry" <<< "$apk_entries"; then
        echo "Missing APK entry: $entry" >&2
        exit 1
    fi
done
for abi in arm64-v8a armeabi-v7a x86_64; do
    if ! grep -Fxq "lib/$abi/libfightable.so" <<< "$apk_entries"; then
        echo "Missing native library for $abi" >&2
        exit 1
    fi
done

# Use the configured signing key when available. Other builds use a disposable key.
signing_dir=$(mktemp -d)
trap 'rm -rf -- "$signing_dir"' EXIT
if [[ -n ${SIGNING_KEY:-} ]]; then
    printf '%s' "$SIGNING_KEY" | base64 --decode > "$signing_dir/fightable.keystore"
    signing_args=(--ks-pass env:KEY_STORE_PASSWORD)
    if [[ -n ${KEY_PASSWORD:-} ]]; then
        signing_args+=(--key-pass env:KEY_PASSWORD)
    fi
    if [[ -n ${ALIAS:-} ]]; then
        signing_args+=(--ks-key-alias "$ALIAS")
    fi
else
    keytool -genkeypair -keystore "$signing_dir/fightable.keystore" -storepass android \
        -alias androiddebugkey -keypass android -dname 'CN=Android Debug' \
        -keyalg RSA -keysize 2048 -validity 365 -storetype JKS
    signing_args=(--ks-pass pass:android --key-pass pass:android --ks-key-alias androiddebugkey)
fi

"$BUILD_TOOLS/apksigner" sign --ks "$signing_dir/fightable.keystore" "${signing_args[@]}" bin/app.apk
"$BUILD_TOOLS/apksigner" verify bin/app.apk
