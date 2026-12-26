#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""build_stamp.py <kit>: writes <kit>/games/<id>/build.txt, one line that changes when the sources of that game's program do.

An installed game keeps the one it was built with; the launcher offers an update when they differ. It covers the lifter,
the runtime, the overlay and the game's own files, not the launcher or the docs, so an update is offered only when a
rebuild gives another program."""
import hashlib, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHARED = ["recomp", "runtime", "overlay", "CMakeLists.txt"]


def digest(paths):
    h = hashlib.sha256()
    names = subprocess.run(["git", "-C", ROOT, "ls-files", "-z", "--"] + paths, stdout=subprocess.PIPE, check=True).stdout.decode()
    for n in sorted(filter(None, names.split("\0"))):
        with open(os.path.join(ROOT, n), "rb") as f:
            h.update(("%s\0%s\0" % (n, hashlib.sha256(f.read().replace(b"\r\n", b"\n")).hexdigest())).encode())
    return h.hexdigest()[:20]


def main(argv):
    kit = argv[1]
    ids = sorted(g for g in os.listdir(os.path.join(kit, "games")) if os.path.isfile(os.path.join(kit, "games", g, "game.json")))
    if not ids:
        sys.exit("build_stamp: no games in %s" % kit)
    for g in ids:
        with open(os.path.join(kit, "games", g, "build.txt"), "w", newline="\n") as f:
            f.write(digest(SHARED + ["games/" + g]) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
