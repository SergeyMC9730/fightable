
export ANDROID_SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-/usr/lib/android-sdk}}"
export SDK="$ANDROID_SDK_ROOT"

export NDK_VERSION="${ANDROID_NDK_VERSION:-$(ls -1 "$SDK/ndk" 2>/dev/null | sort -V | tail -n1 || true)}"
export BUILD_TOOLS_VERSION="${ANDROID_BUILD_TOOLS_VERSION:-$(ls -1 "$SDK/build-tools" 2>/dev/null | sort -V | tail -n1 || true)}"
export NDK=$ANDROID_SDK_ROOT/ndk/$NDK_VERSION
export NDK_ROOT=$NDK

echo "NDK version: " $NDK_VERSION
echo "Build Tools version: " $BUILD_TOOLS_VERSION

export ANDROID_SDK=$SDK
export ANDROID_NDK=$NDK

export ANDROID_API=26
export APP_PLATFORM=android-$ANDROID_API

export APK_NAME=Fightable
export PACKAGE_NAME=dogotrigger.fightable

# export ANDROID_HOME=$ANDROID_SDK

export BUILD_TOOLS=$ANDROID_SDK_ROOT/build-tools/$BUILD_TOOLS_VERSION

export BUILD_TYPE=RelWithDebInfo
