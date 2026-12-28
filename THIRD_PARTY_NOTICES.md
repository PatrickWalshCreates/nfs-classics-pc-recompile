# Third-party notices

Need for Speed Classics PC for Mac (GPL-3.0-or-later, `COPYING`) is built on the work below. The installer ships each one's license text in
`Contents/Resources/kit/licenses/`. One license text per dependency is in `LICENSES/` (see `LICENSES/README.md`).

| Project | What it gives | Where | License |
|---|---|---|---|
| This repository's own x86 runtime and Win32 layer | the runtime: x86 CPU state and memory, Windows kernel, user, DirectDraw, DirectSound and WinMM calls, the host (window, input, sound, Vulkan picture) | `runtime/` | GPL-3.0-or-later |
| This repository's own x86 lifter | the game's program as C | `recomp/`, the kit's `recomp/` | GPL-3.0-or-later |
| [Capstone](https://github.com/capstone-engine/capstone) 5.0.9 by Nguyen Anh Quynh | the lifter's x86 decoder (the published arm64 wheel: its Python module and `libcapstone.dylib`, unchanged) | the kit's `recomp/capstone/` | BSD-3-Clause (`LICENSES/BSD-3-Clause-Capstone.txt`) |
| [NFSU2Deadware](https://github.com/LeoDeadware/NFSU2Deadware) by LeoDeadware | the installer model: kit builder, disc import, build and icon scripts | `installer/`, `tools/`, `mac/` | MIT (`LICENSES/MIT-NFSU2Deadware.txt`) |
| [Need for Speed Classics](https://github.com/sanyokkua/nfs-classics-pc-recompile) by sanyokkua and contributors | the project this one is a fork of; five fixes from its 0.2.0 (`NOTICE`) | `games/`, `runtime/glide/` | MIT (`LICENSES/MIT-nfs-classics.txt`) |
| [Dear ImGui](https://github.com/ocornut/imgui) 1.92.9 by Omar Cornut | the settings menu's drawing (Metal or Vulkan backend) | `overlay/third_party/imgui` | MIT (`LICENSES/MIT-imgui.txt`) |
| [Roboto](https://fonts.google.com/specimen/Roboto) Medium, the copy shipped in Dear ImGui's [`misc/fonts`](https://github.com/ocornut/imgui/tree/master/misc/fonts) (byte-identical) | the settings menu's font, compiled in | `overlay/fonts` | Apache-2.0 (`LICENSES/Apache-2.0-Roboto.txt`) |
| [Archivo](https://github.com/Omnibus-Type/Archivo), the variable Latin build of Fontsource (`@fontsource-variable/archivo`) | the launcher's font | `launcher/ui/archivo.woff2` | OFL-1.1 (`LICENSES/OFL-Archivo.txt`) |
| [SpeedBreaker](https://github.com/SpeedBreakerProject) by project(u) | the settings menu's design (pages, rows, controller first, Quit Game) | `overlay/` (written for the series' ports) | GPL-3.0-or-later |
| [SDL3](https://github.com/libsdl-org/SDL) 3.4.20 | window, input, gamepads, sound | `libSDL3.0.dylib` in the app (built for macOS 15 by `tools/build_deps.sh`) | Zlib (`LICENSES/Zlib-SDL3.txt`) |
| [MoltenVK](https://github.com/KhronosGroup/MoltenVK) by the Khronos Group | Vulkan on Metal (the picture, post effects and the settings menu); loaded at run time | `libMoltenVK.dylib` in the app (Homebrew's build, version in the kit's `licenses/README-deps.txt`) | Apache-2.0 (`LICENSES/Apache-2.0-MoltenVK.txt`) |

The Windows setup program holds the same lifter, runtime, Dear ImGui, Roboto and Archivo, and these:

| Project | What it gives | Where | License |
|---|---|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) 3.4.20 | window, input, gamepads, sound (the published MinGW build) | the kit's `bin/SDL3.dll` | Zlib |
| [Capstone](https://github.com/capstone-engine/capstone) 5.0.9 | the lifter's x86 decoder (the published Windows wheel) | the kit's `recomp/capstone/` | BSD-3-Clause |
| [Zig](https://ziglang.org) 0.17.1, with [LLVM, Clang and LLD](https://llvm.org), libc++ and [MinGW-w64](https://www.mingw-w64.org) | the compiler that builds a game on the player's PC, with its headers and libraries | the kit's `cc/` | MIT; Apache-2.0 with LLVM exceptions; MinGW-w64's own (ZPL-2.1, public domain and others) (the kit's `licenses/`) |
| [Python](https://www.python.org) 3.13.14, the embeddable package | runs the kit's scripts | the kit's `python/` | PSF (the kit's `licenses/PSF-Python.txt`) |
| [7-Zip](https://www.7-zip.org) 26.02, `7zr.exe`, unchanged ([source](https://github.com/ip7z/7zip/releases/tag/26.02)) | opens a patch in a .7z | the kit's `win/7zr.exe` | LGPL-2.1-or-later (`LICENSES/LGPL-2.1-7-Zip.txt`) |
| [WebView2 loader](https://developer.microsoft.com/microsoft-edge/webview2/) by Microsoft | finds Windows' web view for the launcher's window | `WebView2Loader.dll` | BSD-3-Clause (`LICENSES/BSD-3-Clause-WebView2.txt`) |
