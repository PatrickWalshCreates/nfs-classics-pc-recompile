# Windows build

The same games and the same runtime as on the Mac, for 64-bit Windows 10 (1903) or newer with a Vulkan graphics driver.
`runtime/compat/` maps the few POSIX and Apple calls to Win32; everything else is shared.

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
