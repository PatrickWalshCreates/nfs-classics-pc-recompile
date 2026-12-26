#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The Windows launcher's build kit: what a player's PC needs to build a game, no game code.

    python3 -I tools/win_kit.py <work dir> <deps dir> <kit dir>

Runs on Linux or Windows with CMake, Ninja, glslangValidator and git. tools/win_deps.py puts the deps there:
  ziglang/      the compiler (Zig's: Clang, LLD and MinGW-w64's headers in one program) for this computer
  ziglang-win/  the same for 64-bit Windows, which goes into the kit
  SDL3/, Vulkan-Headers/, python/ (Python's embeddable package), capstone/, 7zr.exe

The kit:
  python/               runs the scripts below
  cc/zig.exe            used as clang and as the linker only; cc/include, cc/lib: the C library's headers and libraries,
                        made here, so that nothing is compiled on the player's PC but their game
  lib/libpc_runtime.a   the runtime; bin/SDL3.dll goes beside each game
  recomp/, games/, runtime/, overlay/, mac/, tools/   as in the Mac's kit (tools/kit.py)
  win/install.py        builds and installs a game; win/7zr.exe opens a .7z patch
"""
import glob
import os
import shlex
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TARGET = "x86_64-windows-gnu"
# one of each library a game links: the import libraries and the C and C++ libraries are made for this program
PROBE = r"""
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
int main() { std::vector<std::string> v; std::mutex m; std::thread t([&] { std::lock_guard<std::mutex> l(m); v.push_back("x"); });
             t.join(); try { throw 1; } catch (int) { } return printf("%zu\n", v.size()) != 2; }
"""
SYSTEM = ("user32", "gdi32", "shell32", "ole32", "winmm", "advapi32", "bcrypt", "ws2_32")
HEADERS = ("include", "libc/include/x86_64-windows-gnu", "libc/include/generic-mingw", "libc/include/x86_64-windows-any",
           "libc/include/any-windows-any")


def run(args, **kw):
    print("+", " ".join(os.path.basename(a) if i == 0 else a for i, a in enumerate(args))[:160], flush=True)
    return subprocess.run(args, check=True, **kw)


def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)


def runtime(zig, deps, work):
    """libpc_runtime.a with the kit's compiler, no paths of this computer in it"""
    build = os.path.join(work, "runtime")
    flags = "-Wno-date-time -fno-sanitize=undefined -s -ffile-prefix-map=%s=. -ffile-prefix-map=%s=build" % (ROOT, build)
    sdl = glob.glob(os.path.join(deps, "SDL3", "x86_64-w64-mingw32", "lib", "cmake", "SDL3"))[0]
    run(["cmake", "-S", ROOT, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", "-DNFSPC_GEN=", "-DNFSPC_ZIG=" + zig,
         "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ROOT, "windows", "zig.cmake"), "-DCMAKE_C_FLAGS=" + flags, "-DCMAKE_CXX_FLAGS=" + flags,
         "-DSDL3_DIR=" + sdl, "-DVULKAN_HEADERS=" + os.path.join(deps, "Vulkan-Headers", "include")], stdout=subprocess.DEVNULL)
    run(["cmake", "--build", build, "--target", "pc_runtime"])
    return os.path.join(build, "libpc_runtime.a")


def libraries(zig, work, out):
    """The start-up object and every library Zig makes for a C++ program: read off its own link command"""
    src, exe = os.path.join(work, "probe.cpp"), os.path.join(work, "probe.exe")
    with open(src, "w") as f:
        f.write(PROBE)
    r = subprocess.run([zig, "build-exe", "-target", TARGET, "-O", "ReleaseFast", "-fstrip", "-lc", "-lc++"] + ["-l" + s for s in SYSTEM] +
                       ["-cflags", "-O2", "--", src, "-femit-bin=" + exe, "--verbose-link"], stderr=subprocess.PIPE, text=True)
    if r.returncode:
        sys.exit("the probe did not link:\n" + r.stderr[-3000:])
    line = next(ln for ln in r.stderr.splitlines() if ln.startswith("lld-link"))
    args = shlex.split(line, posix=os.name != "nt")
    libs = [a.strip('"') for a in args if a.lower().rstrip('"').endswith((".lib", ".obj")) and not a.startswith("-")]
    libs = [a for a in libs if os.path.basename(a) != "probe.obj"]
    os.makedirs(out)
    for a in libs:
        shutil.copy2(a, os.path.join(out, os.path.basename(a)))
    with open(os.path.join(out, "order.txt"), "w", newline="\n") as f:
        f.write("".join(os.path.basename(a) + "\n" for a in libs))
    print("kit: %d libraries" % len(libs))


def main(argv):
    work, deps, kit = (os.path.abspath(a) for a in argv[1:4])
    zig = os.path.join(deps, "ziglang", "zig.exe" if os.name == "nt" else "zig")
    win = os.path.join(deps, "ziglang-win")
    shutil.rmtree(kit, ignore_errors=True)
    os.makedirs(work, exist_ok=True)
    os.makedirs(kit)
    # the compiler
    copy(os.path.join(win, "zig.exe"), os.path.join(kit, "cc", "zig.exe"))
    for i, h in enumerate(HEADERS):
        src = os.path.join(win, "lib", *h.split("/"))
        if os.path.isdir(src):
            shutil.copytree(src, os.path.join(kit, "cc", "include", "%d" % i))
    # Clang's own headers are for every processor: only the ones for this one (and the small common ones) are kept
    for n in os.listdir(os.path.join(kit, "cc", "include", "0")):
        p = os.path.join(kit, "cc", "include", "0", n)
        if n.startswith(("riscv", "arm", "altivec", "hexagon", "hvx", "opencl", "cuda", "hlsl", "wasm", "s390", "vec", "sifive", "msa",
                         "larch", "lsx", "lasx", "spirv", "amdgpu", "nvptx", "openmp_wrappers", "zos_wrappers", "ppc_wrappers", "llvm_")):
            shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)
    libraries(zig, work, os.path.join(kit, "cc", "lib"))
    # the runtime
    copy(runtime(zig, deps, work), os.path.join(kit, "lib", "libpc_runtime.a"))
    sdl = os.path.join(deps, "SDL3", "x86_64-w64-mingw32")
    copy(os.path.join(sdl, "lib", "libSDL3.dll.a"), os.path.join(kit, "lib", "libSDL3.dll.a"))
    copy(os.path.join(sdl, "bin", "SDL3.dll"), os.path.join(kit, "bin", "SDL3.dll"))
    # the scripts and the lifter
    if os.path.isdir(os.path.join(deps, "python")):
        shutil.copytree(os.path.join(deps, "python"), os.path.join(kit, "python"))
    for f in glob.glob(os.path.join(ROOT, "recomp", "*.py")):
        copy(f, os.path.join(kit, "recomp", os.path.basename(f)))
    skip = shutil.ignore_patterns("__pycache__", "*.pyc", "include", "*.lib", "*.a")
    shutil.copytree(os.path.join(deps, "capstone"), os.path.join(kit, "recomp", "capstone"), ignore=skip)
    for f in ("import_disc.py", "game_variant.py", "launcher_copy.py"):
        copy(os.path.join(ROOT, "mac", f), os.path.join(kit, "mac", f))
    for f in ("install.py", "run.py"):
        copy(os.path.join(ROOT, "installer", "win", f), os.path.join(kit, "win", f))
    copy(os.path.join(ROOT, "windows", "app.manifest"), os.path.join(kit, "win", "app.manifest"))
    if os.path.exists(os.path.join(deps, "7zr.exe")):
        copy(os.path.join(deps, "7zr.exe"), os.path.join(kit, "win", "7zr.exe"))
    for g in sorted(glob.glob(os.path.join(ROOT, "games", "*", "game.json"))):
        src = os.path.dirname(g)
        for n in sorted(os.listdir(src)):
            if n == "game.json" or (n.startswith("hooks") and n.endswith(".txt")) or n.endswith((".c", ".h")):
                copy(os.path.join(src, n), os.path.join(kit, "games", os.path.basename(src), n))
    for h in glob.glob(os.path.join(ROOT, "runtime", "**", "*.h"), recursive=True) + glob.glob(os.path.join(ROOT, "overlay", "*.h")):
        copy(h, os.path.join(kit, os.path.relpath(h, ROOT)))
    copy(os.path.join(ROOT, "runtime", "win32", "main.c"), os.path.join(kit, "runtime", "win32", "main.c"))
    subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "build_stamp.py"), kit], check=True)
    # licences and notices
    shutil.copytree(os.path.join(ROOT, "LICENSES"), os.path.join(kit, "licenses"))
    for n in ("COPYING", "NOTICE", "THIRD_PARTY_NOTICES.md", "VERSION"):
        copy(os.path.join(ROOT, n), os.path.join(kit, n))
    for src, n in ((os.path.join(win, "LICENSE"), "MIT-Zig.txt"), (os.path.join(win, "lib", "libc", "mingw", "COPYING"), "MinGW-w64.txt"),
                   (os.path.join(deps, "python", "LICENSE.txt"), "PSF-Python.txt"), (os.path.join(deps, "SDL3", "LICENSE.txt"), "Zlib-SDL3.txt"),
                   (os.path.join(win, "lib", "libcxx", "LICENSE.TXT"), "Apache-2.0-LLVM.txt")):
        if os.path.exists(src):
            copy(src, os.path.join(kit, "licenses", n))
        else:
            print("note: no %s" % src)
    head = subprocess.run(["git", "-C", ROOT, "rev-parse", "HEAD"], stdout=subprocess.PIPE, text=True).stdout.strip()
    repo = os.environ.get("GITHUB_REPOSITORY", "PatrickWalshCreates/nfs-classics-pc-recompile")
    with open(os.path.join(kit, "SOURCE.txt"), "w") as f:
        f.write("The source of everything of this project in this kit: https://github.com/%s/tree/%s\n" % (repo, head))
    print("kit: %s" % kit)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
