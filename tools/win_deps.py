#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fetches what the Windows launcher and its kit are made of (tools/win_kit.py), each file checked by its SHA-256.

    python3 tools/win_deps.py <deps dir>

Files already in <deps dir>/files are used if their SHA-256 is right.
"""
import hashlib
import io
import os
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile

VULKAN_HEADERS = "b32b336a4e540ca06c830c48deee337b6f5bca20"      # 1.4.372
FILES = {
    # name in the deps: (file, SHA-256, where from; a PyPI project's name for a wheel)
    "ziglang-win": ("ziglang-0.17.1-py3-none-win_amd64.whl", "69c3dfc3aff6a297ec4017aa904782c0e450eb988982d7f675d83edce27526fb", "ziglang"),
    "ziglang": ("ziglang-0.17.1-py3-none-manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64.whl",
                "ea6cc5d87b033cf0aedfbc8f9549a908cae6c50ac31f1698188fa48a74524b54", "ziglang"),
    "capstone": ("capstone-5.0.9-py3-none-win_amd64.whl", "732cedbbb56d42e723f14d7af6387f1454194a820b4b96b56d1e53f865ef85d0", "capstone"),
    # only for Microsoft's WebView2Loader.dll in it
    "webview2": ("pywebview-6.2.1-py3-none-any.whl", "9d07275f53894ab4d5e2e0e996227193e7187dec276d9b624dccbce029216b46", "pywebview"),
    "python": ("python-3.13.14-embed-amd64.zip", "90b4e5b9898b72d744650524bff92377c367f44bd5fbd09e3148656c080ad907",
               "https://www.python.org/ftp/python/3.13.14/python-3.13.14-embed-amd64.zip"),
    "7zr.exe": ("7zr.exe", "56b8cc9f4971cef253644fafe54063ed7fdca551d4dee0f8c6baa81b855acd72",
                "https://github.com/ip7z/7zip/releases/download/26.02/7zr.exe"),
    "SDL3": ("SDL3-devel-3.4.20-mingw.tar.gz", "d2d3bf3fb97a90b22e908a306d7362631ef1bab229d988fe6669595dc29cd9ed",
             "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-devel-3.4.20-mingw.tar.gz"),
}
INNER = {"ziglang": "ziglang", "ziglang-win": "ziglang", "capstone": "capstone", "SDL3": "SDL3-3.4.20"}


def fetch(name, cache):
    file, sha, where = FILES[name]
    path = os.path.join(cache, file)
    if not os.path.exists(path):
        print("fetching %s" % file, flush=True)
        if where.startswith("https://"):
            with urllib.request.urlopen(where) as r, open(path + ".part", "wb") as f:
                shutil.copyfileobj(r, f)
            os.replace(path + ".part", path)
        else:
            project, version = file.split("-")[:2]
            tag = file[:-4].split("-")[-1].split(".")[0]
            subprocess.run([sys.executable, "-m", "pip", "download", "-q", "--no-deps", "--only-binary=:all:", "--platform", tag, "-d", cache,
                            "%s==%s" % (project, version)], check=True)
    with open(path, "rb") as f:
        data = f.read()
    got = hashlib.sha256(data).hexdigest()
    if got != sha:
        sys.exit("%s is not the file expected: SHA-256 %s, not %s" % (file, got, sha))
    return data


def main(argv):
    deps = os.path.abspath(argv[1])
    cache = os.path.join(deps, "files")
    os.makedirs(cache, exist_ok=True)
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        sys.exit("this runs on 64-bit Linux")
    for name in FILES:
        out = os.path.join(deps, name)
        if os.path.exists(out):
            continue
        data = fetch(name, cache)
        if name.endswith(".exe"):
            with open(out, "wb") as f:
                f.write(data)
            continue
        tmp = out + ".new"
        os.makedirs(tmp)
        if FILES[name][0].endswith(".tar.gz"):
            with tarfile.open(fileobj=io.BytesIO(data)) as t:
                t.extractall(tmp, filter="data")
        else:
            with zipfile.ZipFile(io.BytesIO(data)) as z:
                z.extractall(tmp)
        if name in INNER:
            os.rename(os.path.join(tmp, INNER[name]), out)
            shutil.rmtree(tmp)
        else:
            os.rename(tmp, out)
    os.chmod(os.path.join(deps, "ziglang", "zig"), 0o755)
    vulkan = os.path.join(deps, "Vulkan-Headers")
    if not os.path.isdir(vulkan):
        subprocess.run(["git", "init", "-q", vulkan], check=True)
        for a in (["fetch", "-q", "--depth", "1", "https://github.com/KhronosGroup/Vulkan-Headers", VULKAN_HEADERS],
                  ["checkout", "-q", "FETCH_HEAD"]):
            subprocess.run(["git", "-C", vulkan] + a, check=True)
    print("deps: %s" % deps)


if __name__ == "__main__":
    main(sys.argv)
