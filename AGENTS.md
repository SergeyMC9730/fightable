# Repository Guidelines

## Project Structure

Fightable is a C and C++17 game built with CMake and raylib. Gameplay, menus, multiplayer, and the in-game level editor live under `src/client/`. Shared code lives in `src/shared/`, HTTP server code in `src/http/`, and the renderer abstraction in `src/rfrontend/`. The standalone animation editor lives in `src/anim_editor/`. Edit game assets in `src/assets/` and Android activity code in `android/`. Dependencies live in `ext/`, and CI helper scripts live in `gh/`.

## Build and Run

Install CMake 3.26 or newer, a C/C++17 toolchain, and the platform dependencies listed in the README. From the repository root, initialize submodules, configure, and build:

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target fightable
(cd build && ./fightable)
```

Run from `build/` so the game finds its assets. Reconfigure after editing assets because CMake copies them during configuration. Use `./fightable --session editor` from the build directory to open the level editor.

## Coding Style

Follow the surrounding C or C++ style. Four spaces and same-line opening braces are common. Preserve local indentation in files that use tabs. Use descriptive filenames such as `fs_file.c` and follow existing module prefixes such as `_fMp` for multiplayer functions. Keep formatting changes scoped to the code you touch.

Function names are written in camelCase format and following this standard:
`_[first letters of each word in project's name, lowercase][subproject name](component of that subproject)[aciton]`.
These function names are correct: `_fExampleRunCode`, `_fFsFileLoad`, `_fGuiButtonCreate`, `_fMain`, `_aeInit`, `_sstInit`. Subproject name can be shortened to a few letters (example: functions from `_fMp` group, where "Mp" stands for "Multiplayer"). Subproject name can be skipped if there is none.

Variable names are written in snake_case format.

## Testing

Use the relevant interactive prototype for focused checks. For example, build with `cmake --build build --target collide-test`, then run `./collide-test` from `build/`. Other targets include `physics-test`, `keyboard-test`, and `gun-test`. For Android, `./test_android.sh` builds, installs, and smoke-tests startup on an ADB-authorized phone. Use `--build-only arm64-v8a` to skip installation or `--fresh` to rebuild cached dependencies. Exercise the affected flow in-game and report which platforms you tested.

## Commits and Pull Requests

Use short, area-prefixed subjects like `client: fix Android input`, following the existing `client:` and `gh:` history. In the PR description, summarize the behavior change and validation, link relevant issues, and include screenshots for visible changes when helpful. Check the Linux, Windows, and Android build results in GitHub Actions.
