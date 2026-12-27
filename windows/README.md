# Windows build

The same games and the same runtime as on the Mac, for 64-bit Windows 10 (1903) or newer with a Vulkan graphics driver.
`runtime/compat/` maps the few POSIX and Apple calls to Win32; everything else is shared.

## The setup program

`tools/make_win_setup.sh` (64-bit Linux) makes it: the launcher (`launcher/win`), and the kit it builds games with
(`tools/win_kit.py`): Python, the lifter, the runtime as a library, and Clang with the C library's headers and libraries
(from Zig). On the player's PC only their game's own code is compiled. Every download is pinned by its SHA-256
(`tools/win_deps.py`). Installed for one user, in `%LOCALAPPDATA%\Programs\Need for Speed Classics`; the games go to
`%LOCALAPPDATA%\Need for Speed Classics PC\<game>\`, with `Installer\logs\install.log` beside them.

`installer/win/install.py` is the build; on Linux it runs with `NFSPC_ZIG=<zig> NFSPC_ROOT=<folder>` for tests.

Measured on two cores (2026-12-25), from a game folder: NFS SE 80 s, NFS II SE 61 s, NFS III 184 s, High Stakes 139 s,
Porsche Unleashed 137 s. All five start under Wine; NFS SE was also raced, and built with the kit's Windows compiler.
Built and raced on a real Windows PC on 2026-12-26. Not verified: other PCs and graphics cards.

## By hand

Cross-compile on Linux (or WSL) with MinGW-w64, `glslangValidator`, CMake, Ninja and Python with `capstone`:

```sh
python3 recomp/x86lift.py <game>/nfs3.exe gen/rec.c --hooks games/nfs3/hooks.txt
python3 recomp/x86lift.py <game>/eacsnd.dll   gen/mod_eacsnd/eacsnd.c   --base 0x10800000 --table eacsnd
python3 recomp/x86lift.py <game>/voodoo2a.dll gen/mod_voodoo2/voodoo2.c --base 0x10a00000 --table voodoo2
cmake -S . -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/windows/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Release \
      -DSDL3_DIR=<SDL3-devel-mingw>/x86_64-w64-mingw32/lib/cmake/SDL3 -DVULKAN_HEADERS=<Vulkan-Headers>/include \
      -DNFSPC_GEN=$PWD/gen -DNFSPC_GAME=nfs3
cmake --build build-win
```

Put `nfs3.exe`, `SDL3.dll` and the disc's files (in `game\`) in one folder. Saves, settings and logs go to
`%LOCALAPPDATA%\Need for Speed Classics PC\<game>\`.

**Never publish a built game .exe or the `gen/` folder: they hold the game's translated code.** Publish the source only.
