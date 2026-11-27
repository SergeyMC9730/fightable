# Fightable

Fightable is an indie 2D game written in C and C++17. The game includes single-player and multiplayer modes and an in-game level editor. The repository also contains a standalone animation editor and interactive prototypes for movement, collision, input, and shooting.

## Build and run on Linux

Install Git, CMake 3.26 or newer, a C and C++17 compiler, and a build tool such as Make or Ninja. The default build needs the development files for libcurl, libopenmpt, libmicrohttpd, and the X11 and OpenGL libraries used by raylib. On Ubuntu and Debian, the corresponding packages include:

```sh
sudo apt install build-essential cmake git libcurl4-openssl-dev libopenmpt-dev \
  libmicrohttpd-dev libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev \
  libxi-dev libxcursor-dev libxxf86vm-dev
```

Check the installed CMake version with `cmake --version`. From the repository root, initialize the dependencies in `ext/`, then configure and build:

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target fightable
cd build
./fightable
```

CMake copies `src/assets` into the build directory during configuration. Launch from that directory so paths such as `assets/textures/fightable1.png` resolve. After editing a source asset, run the configure command again from the repository root to refresh the copy.

From the build directory, `./fightable --session editor` opens the level editor at startup. Use `--level /path/to/level.bin` to load a level file at startup.

The default renderer is raylib. Configure with `-DDISABLE_MP_SERVER=ON` to omit the multiplayer server and its libmicrohttpd dependency, or `-DDISABLE_PORTAUDIO=ON` to omit PortAudio. The repository's CI workflow also shows how Windows and Android builds are configured. [.github/workflows/cmake-single-platform.yml](.github/workflows/cmake-single-platform.yml)

## Package for Android

Build the native libraries for each target ABI and stage them in `lib/<abi>/` using [compile_android_arch.sh](compile_android_arch.sh). Install Android SDK Platform 26, SDK Build Tools with `aapt`, `d8`, and `zipalign`, and a JDK. Set `ANDROID_SDK_ROOT` and run `bash android_setup.sh` from the repository. Sign the resulting `bin/app.apk` with `apksigner` before installing it.

Tap the address or username field in the multiplayer join menu to open the system keyboard. Android displays a text dialog with paste and selection support. Done or Back returns the edited value to the game.

## Source and tools

The [source guide](src/README.md) links to every source component. The [client guide](src/client/README.md) traces startup and points to the gameplay, editor, and multiplayer code.

| CMake target | Purpose |
| --- | --- |
| `fightable` | Main game and in-game level editor |
| `anim_editor` | [Standalone animation editor](src/anim_editor/README.md) |
| `physics-test` | [Movement and physics prototype](src/physics_test/README.md) |
| `collide-test` | [Collision prototype](src/collide_test/README.md) |
| `keyboard-test` | [Keyboard input prototype](src/keyboard_test/README.md) |
| `gun-test` | [Shooting prototype](src/shooting_system_test/README.md) |
| `fightable-simple-window` | [Minimal renderer demo](src/simple_window/README.md) |

Build a tool with `cmake --build build --target <target>` from the repository root.

## Licensing

The source code uses the [Boost Software License 1.0](LICENSE.txt). See the [asset guide](src/assets/README.md) for asset credits and license files.
