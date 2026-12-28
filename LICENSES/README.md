# Licenses

One license text per dependency, named `<Project>-<License>.txt`. The installer copies this folder into the kit
(`Contents/Resources/kit/licenses/`), so a player who has the app has every text. When a dependency is added, add its text
here and a row to `THIRD_PARTY_NOTICES.md`; when one is removed, remove both.

| File | For | Used by |
|---|---|---|
| `GPL-3.0.txt` | the GNU General Public License v3 (same text as `COPYING`) | this project |
| `MIT-imgui.txt` | Dear ImGui by Omar Cornut | the settings menu (`overlay/third_party/imgui`) |
| `Apache-2.0-Roboto.txt` | Roboto Medium, the build shipped in Dear ImGui's [`misc/fonts`](https://github.com/ocornut/imgui/tree/master/misc/fonts) (Apache License 2.0; `overlay/fonts/LICENSE-Apache-2.0.txt` is the same text) | the settings menu's font |
| `OFL-Archivo.txt` | Archivo by the Archivo Project Authors (SIL Open Font License 1.1) | the launcher's font (`launcher/ui/archivo.woff2`) |
| `Zlib-SDL3.txt` | SDL3 | window, input, sound (`libSDL3.0.dylib` in the app) |
| `Apache-2.0-MoltenVK.txt` | MoltenVK by the Khronos Group | Vulkan on Metal (`libMoltenVK.dylib` in the app) |
| `BSD-3-Clause-Capstone.txt` | Capstone by Nguyen Anh Quynh | the lifter's x86 decoder (kit) |
| `MIT-NFSU2Deadware.txt` | NFSU2Deadware by LeoDeadware | the installer model: kit builder, disc import, build and icon scripts |
| `MIT-nfs-classics.txt` | Need for Speed Classics 0.2.0 by sanyokkua and contributors, the project this one is a fork of (MIT since its 0.2.0) | five fixes taken from it (`NOTICE`) |
| `LGPL-2.1-7-Zip.txt` | 7-Zip by Igor Pavlov, `7zr.exe`, unchanged; source: https://github.com/ip7z/7zip/releases/tag/26.02 | Windows only: opens a patch in a .7z |
| `BSD-3-Clause-WebView2.txt` | Microsoft's WebView2 loader | Windows only: the launcher's window |

The Windows kit's Zig, LLVM, MinGW-w64 and Python licenses are copied from their own packages (`tools/win_kit.py`). No part of
the Mac's kit is LGPL, so no source archive is published next to the DMG.
