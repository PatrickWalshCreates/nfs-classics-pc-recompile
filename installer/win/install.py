# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds and installs a game on a Windows PC, from the player's own copy (the Mac's is installer/install.sh with
mac/build_game.sh). Run by the launcher (launcher/win) with the kit's Python:

    install.py --src <disc image | game folder> [--cd <disc image>]     a new copy of a game
    install.py --rebuild <game id>                                      from the files it already has
    install.py --check                                                  the kit's compiler makes a program and it runs

1. mac/import_disc.py finds the game by its program's SHA-1 and copies the files (to game.new until the build is done)
2. recomp/x86lift.py translates the program to C, the kit's Clang compiles it (one job per core, at low priority)
3. "<game's folder>/<title>.exe", with SDL3.dll beside it, replaces the one before
A game's folder is %LOCALAPPDATA%\\Need for Speed Classics PC\\<title>: the program, game\\, save\\, player\\, logs\\.
Progress lines "N text" go to <root>\\Installer\\build\\progress.txt, everything else to <root>\\Installer\\logs\\install.log.
Environment: NFSPC_ROOT (instead of the folder in %LOCALAPPDATA%), NFSPC_BUILD_JOBS, NFSPC_ZIG (another copy of the
compiler: tests on Linux).
"""
import concurrent.futures
import glob
import hashlib
import json
import os
import platform
import shutil
import struct
import subprocess
import sys
import threading
import time

sys.dont_write_bytecode = True
KIT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(KIT, "mac"))
import game_variant  # noqa: E402

NAME = "Need for Speed Classics PC"
ROOT = os.environ.get("NFSPC_ROOT") or os.path.join(os.environ.get("LOCALAPPDATA", os.path.expanduser("~")), NAME)
WORK = os.path.join(ROOT, "Installer", "build")
PROGRESS = os.path.join(WORK, "progress.txt")
LOG = os.path.join(ROOT, "Installer", "logs", "install.log")
ZIG = os.environ.get("NFSPC_ZIG") or os.path.join(KIT, "cc", "zig.exe")
QUIET = {"creationflags": 0x08000000 | 0x4000} if os.name == "nt" else {}     # no console window, below normal priority
TARGET = ["--target=x86_64-w64-windows-gnu", "-nostdinc", "-D__MSVCRT_VERSION__=0xE00", "-D_WIN32_WINNT=0x0a00", "-D__CRT__NO_INLINE"]


class Failed(Exception):
    """What went wrong, for the player"""


def say(pct, text):
    with open(PROGRESS, "a", encoding="utf-8") as f:
        f.write("%d %s\n" % (pct, text))
    print("== %s" % text, flush=True)


def script(path, *args):
    """A script of the kit: its exit code and what it prints on stdout (its messages go to the log)"""
    r = subprocess.run([sys.executable, "-X", "utf8", os.path.join(KIT, "win", "run.py"), os.path.join(KIT, *path.split("/"))] + list(args),
                       stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=sys.stdout, **QUIET)
    return r.returncode, r.stdout.decode("utf-8", "replace")


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def manifest(game_id):
    with open(os.path.join(KIT, "games", game_id, "game.json"), encoding="utf-8") as f:
        return json.load(f)


# ---- the compiler
def tool(args, what):
    """Runs the compiler or the linker; a long command line goes through a file"""
    r = subprocess.run([ZIG] + args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **QUIET)
    out = r.stdout.decode("utf-8", "replace").strip()
    if out:
        print(out, flush=True)
    if r.returncode:
        raise RuntimeError("%s: exit code %d" % (what, r.returncode))


def compile_c(src, obj, opt, extra=(), cxx=False):
    inc = [a for d in sorted(glob.glob(os.path.join(KIT, "cc", "include", "*"))) for a in ("-isystem", d)]
    tool(["clang"] + TARGET + inc + ["-std=gnu++17" if cxx else "-std=gnu11", opt, "-w", "-DNDEBUG"] + list(extra) + ["-c", src, "-o", obj],
         os.path.basename(src))


def link(out, objects, libs, gui, work, spare=()):
    """spare: objects used only for what nothing else defines (the lifter's stand-ins for hooked functions)"""
    d = os.path.join(KIT, "cc", "lib")
    with open(os.path.join(d, "order.txt")) as f:
        order = [os.path.join(d, n) for n in f.read().split()]
    args = ["-lldmingw", "-ERRORLIMIT:0", "-NOLOGO", "-STACK:16777216", "-BASE:5368709120", "-BUILD-ID:NO", "-MACHINE:X64", "-OPT:REF",
            "-SUBSYSTEM:" + ("WINDOWS" if gui else "CONSOLE"), "-ALTERNATENAME:__image_base__=__ImageBase", "-OUT:" + out]
    rsp = os.path.join(work, "link.rsp")
    with open(rsp, "w", encoding="utf-8") as f:
        f.write("\n".join('"%s"' % a for a in args + objects + ["-start-lib"] + list(spare) + ["-end-lib"] + libs + order))
    tool(["lld-link", "@" + rsp], "linking")


def jobs():
    n = int(os.environ.get("NFSPC_BUILD_JOBS") or 0)
    return n if n > 0 else max(1, min(os.cpu_count() or 2, 16))


# ---- the program's icon (the game's own, from the player's copy) and manifest, as a .res file
def resources(out, ico):
    def entry(kind, name, data, flags=0x1030):
        head = struct.pack("<HHHH", 0xFFFF, kind, 0xFFFF, name)
        size = 8 + len(head) + 16
        body = struct.pack("<II", len(data), size) + head + struct.pack("<IHHII", 0, flags, 0x409, 0, 0) + data
        return body + b"\0" * (-len(body) % 4)
    res = struct.pack("<II", 0, 32) + struct.pack("<HHHH", 0xFFFF, 0, 0xFFFF, 0) + b"\0" * 16
    with open(os.path.join(KIT, "win", "app.manifest"), "rb") as f:
        res += entry(24, 1, f.read())
    try:
        with open(ico, "rb") as f:
            data = f.read()
        zero, kind, count = struct.unpack_from("<HHH", data, 0)
        if zero or kind != 1 or not 0 < count < 64:
            raise ValueError("not an icon")
        group, icons = struct.pack("<HHH", 0, 1, count), b""
        for i in range(count):
            w, h, colors, _, planes, bits, size, at = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
            image = data[at:at + size]
            if len(image) != size:
                raise ValueError("a cut-off icon")
            group += struct.pack("<BBBBHHIH", w, h, colors, 0, planes, bits, size, i + 1)
            icons += entry(3, i + 1, image)
        res += icons + entry(14, 1, group)
    except (OSError, ValueError, TypeError, struct.error) as e:
        print("no icon: %s" % e)
    with open(out, "wb") as f:
        f.write(res)


# ---- a game's program
def build(game_id, game, out):
    base = os.path.join(KIT, "games", game_id)
    b = game_variant.resolve(manifest(game_id), game)
    if not b:
        raise Failed("The game's files are not a version this app can build.")
    shutil.rmtree(os.path.join(WORK, "game"), ignore_errors=True)
    gen, obj = os.path.join(WORK, "game", "gen"), os.path.join(WORK, "game", "obj")
    os.makedirs(gen)
    os.makedirs(obj)
    say(31, "Translating the game's program to C")
    hooks = os.path.join(base, b.get("hooks", "hooks.txt"))
    lifts = [[game_variant.find_file(game, b["exe"]), os.path.join(gen, "rec.c")] + (["--hooks", hooks] if os.path.isfile(hooks) else [])]
    for m in b.get("modules", []):
        src = game_variant.find_file(game, m["file"])
        if not src or sha1(src) != m["sha1"]:
            raise Failed("The game's file %s is missing, or not the version this app can use." % m["file"])
        d = os.path.join(gen, "mod_" + m["table"])
        os.makedirs(d)
        lifts.append([src, os.path.join(d, m["table"] + ".c"), "--base", m["base"], "--table", m["table"]])
    with concurrent.futures.ThreadPoolExecutor(jobs()) as pool:
        for code, text in pool.map(lambda a: script("recomp/x86lift.py", *a), lifts):
            print(text)
            if code:
                raise RuntimeError("translating failed")

    say(40, "Compiling the game (this takes a few minutes)")
    inc = ["-I" + os.path.join(KIT, "runtime", "x86"), "-I" + os.path.join(KIT, "overlay"), "-I" + os.path.join(KIT, "runtime", "compat", "include"),
           "-I" + gen, "-include", os.path.join(KIT, "runtime", "compat", "win_compat.h"), "-D__USE_MINGW_ANSI_STDIO=1", "-D_FILE_OFFSET_BITS=64",
           "-D_CRT_RAND_S"] + ["-I" + d for d in glob.glob(os.path.join(gen, "mod_*"))]
    made = glob.glob(os.path.join(gen, "rec_*.c")) + glob.glob(os.path.join(gen, "hook_*.c")) + glob.glob(os.path.join(gen, "mod_*", "*.c"))
    own = [os.path.join(KIT, "runtime", "win32", "main.c")] + sorted(glob.glob(os.path.join(base, "*.c")))
    defs = ["-D" + b["define"]] if b.get("define") else []
    todo = [(s, "-O1", inc) for s in made] + [(s, "-O2", inc + defs) for s in own]
    todo.sort(key=lambda t: -os.path.getsize(t[0]))                 # the largest first: no core waits long at the end
    objects = [os.path.join(obj, "%s_%s.obj" % (os.path.basename(os.path.dirname(s)), os.path.basename(s)[:-2])) for s, _, _ in todo]
    lock, done = threading.Lock(), [0]

    def one(k):
        s, opt, extra = todo[k]
        compile_c(s, objects[k], opt, extra)
        with lock:
            done[0] += 1
            say(40 + 50 * done[0] // len(todo), "Compiling the game (%d of %d files)" % (done[0], len(todo)))
    pool = concurrent.futures.ThreadPoolExecutor(jobs())
    try:
        for f in concurrent.futures.as_completed([pool.submit(one, k) for k in range(len(todo))]):
            f.result()
    finally:
        pool.shutdown(cancel_futures=True)

    say(92, "Linking")
    res = os.path.join(obj, "app.res")
    resources(res, game_variant.find_file(game, b.get("icon", "")) or "")
    spare = [o for o in objects if os.path.basename(o).startswith("gen_hook_")]
    link(out, [o for o in objects if o not in spare] + [res], [os.path.join(KIT, "lib", "libpc_runtime.a"), os.path.join(KIT, "lib", "libSDL3.dll.a")], True, obj, spare)
    say(94, "Built")


# ---- installing
def import_copy(src, cd):
    say(2, "Copying the game's files")
    code, out = script("mac/import_disc.py", src, ROOT, "--progress", PROGRESS, "--stage", *(["--cd", cd] if cd else []))
    supported = [manifest(g)["title"] for g in sorted(os.listdir(os.path.join(KIT, "games")))]
    if code:
        raise Failed({3: "That is not a disc image this app reads, and not a game folder.",
                      4: "That is not one of the games this app builds: %s." % "; ".join(supported),
                      5: "This copy of the game is a version this app can't build. The log says what was found.",
                      6: "That disc image is not a disc of this game.",
                      7: "This copy's game program has copy protection, so it can't be built from the disc alone."}
                     .get(code, "Copying the game's files failed. Is there enough space on the drive?"))
    v = dict(ln.split("=", 1) for ln in out.splitlines() if "=" in ln)
    return v["game"], v["staged"], v.get("missing", "")


def replace(new, old):
    """new becomes old, whatever was there; Windows refuses while a program of it runs"""
    aside = old + ".old"
    shutil.rmtree(aside, ignore_errors=True)
    if os.path.isfile(aside):
        os.remove(aside)
    if os.path.exists(old):
        os.rename(old, aside)
    try:
        os.rename(new, old)
    except OSError:
        if os.path.exists(aside):
            os.rename(aside, old)
        raise
    shutil.rmtree(aside, ignore_errors=True) if os.path.isdir(aside) else os.path.exists(aside) and os.remove(aside)


def install(src, cd, rebuild):
    staged, missing = None, ""
    if rebuild:
        if not os.path.isfile(os.path.join(KIT, "games", rebuild, "game.json")):
            raise Failed("There is no game %s in this app." % rebuild)
        game_id = rebuild
    else:
        game_id, staged, missing = import_copy(src, cd)
    title = manifest(game_id)["title"]
    home = os.path.join(ROOT, game_variant.folder_name(title))
    game = os.path.join(home, "game")
    if rebuild and not (os.path.isdir(game) and game_variant.resolve(manifest(game_id), game)):
        raise Failed("The game's files are not in its folder any more. Add your copy of the game again.")
    program = os.path.join(home, game_variant.folder_name(title) + ".exe")
    print("game: %s (%s)" % (game_id, title))
    try:
        build(game_id, staged or game, program + ".new")
        say(96, "Putting %s in place" % title)
        try:
            shutil.copy2(os.path.join(KIT, "bin", "SDL3.dll"), os.path.join(home, "SDL3.dll.new"))
            replace(os.path.join(home, "SDL3.dll.new"), os.path.join(home, "SDL3.dll"))
            if staged:
                replace(staged, game)
            replace(program + ".new", program)
            stamp = os.path.join(KIT, "games", game_id, "build.txt")
            if os.path.exists(stamp):                                       # the launcher offers an update when it differs
                shutil.copy2(stamp, os.path.join(home, "build.txt"))
        except PermissionError as e:
            print(e)
            raise Failed("The game is open. Close it, then try again.")
    finally:
        shutil.rmtree(os.path.join(WORK, "game"), ignore_errors=True)       # the build's copy of the game's code
        for p in (program + ".new", os.path.join(home, "SDL3.dll.new")):
            if os.path.exists(p):
                os.remove(p)
        if staged:
            shutil.rmtree(staged, ignore_errors=True)
    say(100, "Done: %s%s" % (title, " (without %s)" % missing if missing else ""))
    print("installed: %s" % program)


def check():
    """The compiler, its libraries and the headers on this PC: a program is made and run"""
    d = os.path.join(WORK, "check")
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    src, exe = os.path.join(d, "check.cpp"), os.path.join(d, "check.exe")
    with open(src, "w") as f:
        f.write('#include <windows.h>\n#include <math.h>\n#include <stdio.h>\n'
                'int main() { volatile double x = 2; printf("made here %.6f\\n", sqrt(x)); return GetTickCount64() ? 0 : 1; }\n')
    compile_c(src, src + ".obj", "-O1", cxx=True)
    resources(os.path.join(d, "check.res"), "")
    link(exe, [src + ".obj", os.path.join(d, "check.res")], [], False, d)
    if os.name == "nt":
        out = subprocess.run([exe], stdout=subprocess.PIPE, **QUIET)
        if out.returncode or out.stdout.split() != [b"made", b"here", b"1.414214"]:
            raise RuntimeError("the program does not run: %r" % out)
    # the lifter's decoder
    sys.path.insert(0, os.path.join(KIT, "recomp"))
    import capstone
    if [i.mnemonic for i in capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm(b"\x55\xc3", 0)] != ["push", "ret"]:
        raise RuntimeError("the decoder does not work")
    # every game's own files and the loader (the translated code needs a player's disc)
    n = 0
    for c in sorted(glob.glob(os.path.join(KIT, "games", "*", "*.c"))) + [os.path.join(KIT, "runtime", "win32", "main.c")]:
        n += 1
        compile_c(c, os.path.join(d, "own.obj"), "-O1", ["-I" + os.path.join(KIT, *p.split("/")) for p in
                  ("runtime/x86", "overlay", "runtime/compat/include")] + ["-include", os.path.join(KIT, "runtime", "compat", "win_compat.h"),
                  "-D__USE_MINGW_ANSI_STDIO=1", "-D_FILE_OFFSET_BITS=64", "-D_CRT_RAND_S"])
    shutil.rmtree(d, ignore_errors=True)
    print("check: ok (a program, and %d files of this project)" % n)


def main(argv):
    opts = dict(zip(argv[1::2], argv[2::2])) if argv[1:] != ["--check"] else {"--check": "1"}
    if not opts or set(opts) - {"--src", "--cd", "--rebuild", "--check"}:
        print(__doc__)
        return 2
    for d in (WORK, os.path.dirname(LOG)):
        os.makedirs(d, exist_ok=True)
    if "--check" in opts:
        check()
        return 0
    log = open(LOG, "w", encoding="utf-8", errors="replace", buffering=1)
    sys.stdout = sys.stderr = log
    open(PROGRESS, "w").close()
    with open(os.path.join(KIT, "VERSION")) as f:
        print("installer %s, %s, %d jobs, %s" % (f.read().strip(), platform.platform(), jobs(), time.strftime("%Y-%m-%d %H:%M")))
    start = time.time()
    try:
        install(opts.get("--src"), opts.get("--cd"), opts.get("--rebuild"))
    except Exception as e:
        import traceback
        traceback.print_exc()
        text = str(e) if isinstance(e, Failed) else "Building the game failed. The log says what happened."
        say(100, "ERROR: " + text)
        return 1
    print("it took %d s" % (time.time() - start))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
