#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Every game's own files and the loader compile for an Apple Silicon Mac, as mac/build_game.sh compiles them on the
player's Mac, without one: Zig's Clang has the Mac's C headers. (The Windows build includes more by itself, so a missing
#include does not show there.)
    python3 tests/mac_compile_test.py <zig>
"""
import glob
import os
import subprocess
import sys
import tempfile

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
files = sorted(glob.glob(os.path.join(root, "games", "*", "*.c"))) + [os.path.join(root, "runtime", "win32", "main.c")]
bad = 0
with tempfile.TemporaryDirectory() as d:
    for f in files:
        r = subprocess.run([sys.argv[1], "cc", "-target", "aarch64-macos", "-std=gnu11", "-O2", "-w", "-DNDEBUG",
                            "-I" + os.path.join(root, "runtime", "x86"), "-I" + os.path.join(root, "overlay"), "-c", f,
                            "-o", os.path.join(d, "o.o")], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if r.returncode:
            bad += 1
            print(r.stdout)
print("mac compile: %d files, %d failed" % (len(files), bad))
sys.exit(bad != 0)
