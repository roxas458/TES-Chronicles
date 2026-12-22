# Manual build guide

## Standard CMake (C++20 and SDL3 3.2.0)

CMake 3.20+, a C++20 compiler and SDL3 development package are required for the SDL apps.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/SDL3
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

For offline SDL source, pass `-DCHRONICLES_SDL_SOURCE=/path/to/SDL-release-3.2.0`.
Use `-DCHRONICLES_BUILD_GAME=OFF` for headless tests and pack checker without SDL.

Windows Visual Studio 2022 x64:

```powershell
cmake -S . -B build-win -A x64 -DCMAKE_PREFIX_PATH=C:/SDL3
cmake --build build-win --config Release
ctest --test-dir build-win -C Release --output-on-failure
```

Copy `SDL3.dll` and any compiler runtime DLLs beside each EXE. Preserve the generated assets directory. The 0.13.0 Linux release was compiled with this CMake configuration and SDL 3.2.0. Use the same version of SDL for local validation.

## Manual compiler driver (tested)

Headless Linux:

```sh
python3 tools/manual_build.py --build build-release --jobs 4
python3 tools/manual_build.py --build build-debug --debug --sanitize --jobs 4
```

This compiles every engine/game-rule source, runs native regressions and validates both content packs. No downloads or CI.

Windows cross-build from Linux:

```sh
python3 tools/manual_build.py --build build-win --windows \
  --compiler /path/to/llvm-mingw/bin/x86_64-w64-mingw32-clang++ \
  --sdl-include /path/to/SDL/include --sdl-library /path/to/libSDL3.dll.a
```

The previous 0.12 Windows build used the previously supplied SDL3 3.2.0 Windows runtime and corresponding SDL source headers, with an import library generated from the DLL export table. Copy matching SDL3.dll, libc++.dll and libunwind.dll (and licenses) beside each game. Result is a Windows x64 PE binary. The sample is in its own folder.

`lost_dwemer.exe --validate` validates content without opening a game window; `--smoke` opens the menu and exits after eight frames. Actual runtime testing on Windows, touch hardware and gamepad hardware must still be done by a tester.

## Checking the interface

`lost_dwemer --capture-ui menu menu.bmp 1280 720` captures the title screen, and `lost_dwemer --capture-ui inventory bag-ru.bmp 1024 768 ru` captures the Russian inventory. The optional Python-driven `interface_capture` CTest checks all twelve unique screens on the real SDL renderer, a second language and a non-widescreen viewport without needing a GPU.

## Checking co-op

In a CMake build with Python 3, `ctest -R "transport_test|coop_world_test|party_process_test" --output-on-failure` runs the framed-socket, authority and multi-process checks. The last starts independent child processes over IPv4 loopback; a fifth player and a mismatched content pack must be rejected. For manual testing run the normal SDL executable in multiple windows (host once, then join `127.0.0.1`); to test a real LAN or VPN, run identical builds on separate machines and join the host's private IPv4. Windows links its built-in Winsock 2 library, not a new game DLL.

## Mobile

The core has no platform graphics dependencies. SDL handles the presentation layer and basic touch/gamepad input. Android Gradle/NDK and iOS Xcode packaging, signing and real-device validation are not implemented. APK and IPA are not part of this release.
