#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""What the launcher asks about a file or folder the player gives it.

    launcher_copy.py identify <file|folder>                       -> one line of JSON (below)
    launcher_copy.py prepare <game id> <disc> <patch> <out> <progress file>

identify prints {"kind": ..., "game": <id or null>, "title": ..., "name": <the file's name>, ...}:
  "game"      a disc image or game folder the installer builds from; "missing": what an installed game left on its CD
  "protected" the right game, but its only program is copy-protected (High Stakes, Porsche Unleashed)
  "patch"     a fan patch that brings a program this port can use (PATCHES)
  "unknown"   anything else; "message" says what was found, for the player
prepare makes the game folder such a disc and its patch add up to: the disc's data with the patch's files over it. The
disc's copy-protected program is left out, not changed.
Progress lines "N text" (N 0..100) go to the progress file. Standard library only (Apple's /usr/bin/python3); a .7z is read
with the system's bsdtar, or on Windows with the kit's 7-Zip.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game_variant  # noqa: E402
import import_disc as disc  # noqa: E402

# per game: the program that tells the patch, the disc's parts that go in the folder (folders end with "/"), the disc files
# that go somewhere else, the patch's files that are not used, and the password its author publishes with it
PATCHES = {
    "nfs4": {"exe": "nfs4.exe", "name": "VEG's Modern Patch",
             "take": ("data/", "savedata/", "nfshs.ico"), "move": {}, "skip": ()},
    "nfs5": {"exe": "nfs5.exe", "name": "Verok's patch 1.06",
             "take": ("fedata/", "gamedata/", "nfs5.ico", "gimme.dll", "mrbupd.dll", "version.txt", "install.txt", "fe.txt"),
             "move": {"setup/thrash/voodoo2z.dll": "Drivers/voodoo2z.dll"},
             "skip": ("drivers/", "nfs5.dll", "config.exe", "config.xml", "properties.txt"), "password": b"NFS"},
}


# what reads a .7z: the system's bsdtar on a Mac; on Windows, whose tar often can't, the 7-Zip beside the kit's scripts
SEVEN = os.environ.get("NFSPC_7ZR") or (os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "win", "7zr.exe")
                                        if os.name == "nt" else None)
QUIET = {"creationflags": 0x08000000} if os.name == "nt" else {}       # no console window


def names_in(path):
    """the files of a .7z, with slashes; None when it can't be read"""
    if SEVEN:
        r = subprocess.run([SEVEN, "l", "-slt", "-ba", "-sccUTF-8", path], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, **QUIET)
        items = [dict(ln.split(" = ", 1) for ln in b.splitlines() if " = " in ln)
                 for b in r.stdout.decode("utf-8", "replace").replace("\r", "").split("\n\n")]
        names = [i["Path"].replace("\\", "/") for i in items if "Path" in i and not i.get("Attributes", "").startswith("D")]
    else:
        r = subprocess.run([bsdtar(), "-tf", path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        names = [n for n in r.stdout.decode("utf-8", "replace").splitlines() if n and not n.endswith("/")]
    return None if r.returncode else names


def file_in(path, name):
    if SEVEN:
        args = [SEVEN, "e", "-so", "-spd", path, name.replace("/", os.sep)]
    else:
        args = [bsdtar(), "-xOf", path, name]
    r = subprocess.run(args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **QUIET)
    if r.returncode:
        raise OSError("cannot read %s from the archive" % name)
    return r.stdout


def bsdtar():
    return shutil.which("bsdtar") or "/usr/bin/tar"


class Archive:
    """A .zip or .7z: names (files only) and their bytes."""
    def __init__(self, path):
        self.path, self.zip = path, None
        if zipfile.is_zipfile(path):
            self.zip = zipfile.ZipFile(path)
            self.names = [i.filename for i in self.zip.infolist() if not i.is_dir()]
        else:
            with open(path, "rb") as f:
                if f.read(6) != b"7z\xbc\xaf\x27\x1c":
                    raise ValueError("not an archive")
            self.names = names_in(path)
            if self.names is None:
                raise ValueError("unreadable archive")

    def read(self, name, password=None):
        if self.zip:
            return self.zip.read(name, pwd=password)
        return file_in(self.path, name)


def patch_root(archive, exe):
    """The folder of the archive (with a final "/", or "") that holds exe; None when none does."""
    for n in archive.names:
        head, _, tail = n.rpartition("/")
        if tail.lower() == exe and n.count("/") <= 2:
            return head + "/" if head else ""
    return None


def which_patch(archive, known):
    for m in known:
        p = PATCHES.get(m["id"])
        root = patch_root(archive, p["exe"]) if p else None
        if root is None:
            continue
        exe = next(n for n in archive.names if n.lower() == (root + p["exe"]).lower())
        shas = [s for b in game_variant.builds(m) if b["exe"].lower() == p["exe"] for s in b["exe_sha1"]]
        try:
            good = hashlib.sha1(archive.read(exe, p.get("password"))).hexdigest() in shas
        except (OSError, RuntimeError, NotImplementedError, zipfile.BadZipFile):
            good = False
        return m, p, good
    return None, None, False


def identify(path):
    known = disc.manifests()
    out = {"kind": "unknown", "game": None, "title": None, "name": os.path.basename(path.rstrip("/\\")) or path, "missing": []}
    folder = None
    if os.path.isdir(path):
        folder = disc.game_folder(path, known)
        files = {n.upper(): (lambda p=os.path.join(folder, n): lambda: disc.sha1_of(p))()
                 for n in os.listdir(folder) if os.path.isfile(os.path.join(folder, n))}
    else:
        try:
            _, files, _ = disc.disc_files(path)
        except Exception as e:                      # not a disc image: a patch, or something else
            try:
                a = Archive(path)
            except (ValueError, OSError):
                out["message"] = str(e) if "track file" in str(e) else "This isn't a disc image or a game folder."
                return out
            m, p, good = which_patch(a, known)
            if m and good:
                out.update(kind="patch", game=m["id"], title=m["title"], patch=p["name"])
            elif m:
                out["message"] = "This looks like %s, but not the version this app works with." % p["name"]
            else:
                out["message"] = "This is an archive. Unzip it first, then add the disc image that's inside."
            return out
    game, err = disc.identify(files, known)
    if err and err[0] == 7:
        out.update(kind="protected" if game["id"] in PATCHES else "unknown", game=game["id"], title=game["title"], message=err[1])
    elif err:
        out["message"] = ("There's no Need for Speed game from this set in it." if err[0] == 4 else err[1][0].upper() + err[1][1:] + ".")
    else:
        out.update(kind="game", game=game["id"], title=game["title"])
        if folder:
            out["missing"] = disc.missing_cd_data(game, folder)
    return out


def under(rel, parts):
    rel = rel.lower()
    return any(rel.startswith(p) if p.endswith("/") else rel == p for p in parts)


def prepare(game_id, src, patch, out, progress):
    p = PATCHES[game_id]
    known = disc.manifests()
    entries, files, iso = disc.disc_files(src)
    game, err = disc.identify(files, known)
    if (game or {}).get("id") != game_id or (err and err[0] != 7):
        raise ValueError("that disc is not a disc of this game")
    a = Archive(patch)
    m, _, good = which_patch(a, known)
    if not good or m["id"] != game_id:
        raise ValueError("that file is not the patch for this game")
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    todo = []
    for rel, lba, size in entries:
        if os.path.basename(rel).lower() in disc.LEFTOVERS:
            continue
        to = p["move"].get(rel.lower()) or (rel if under(rel, p["take"]) else None)
        if to:
            todo.append((to, lba, size))
    total, done, last = max(1, sum(s for _, _, s in todo)), 0, -1
    for rel, lba, size in todo:
        dst = os.path.join(out, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        iso.extract(lba, size, dst)
        done += size
        if done * 95 // total != last:
            last = done * 95 // total
            disc.say(progress, last, "Reading your disc (%d MB of %d MB)" % (done >> 20, total >> 20))
    disc.say(progress, 96, "Adding the patch")
    root = patch_root(a, p["exe"])
    for n in a.names:
        rel = n[len(root):]
        if not n.startswith(root) or under(rel, p["skip"]):
            continue
        if os.path.isabs(rel) or ".." in rel.replace("\\", "/").split("/"):
            raise ValueError("the archive names a file outside its folder")
        dst = disc.own_spelling(out, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        data = a.read(n, p.get("password"))
        with open(dst, "wb") as f:
            f.write(data)
    disc.say(progress, 100, "Ready to build")


def main(argv):
    if len(argv) == 3 and argv[1] == "identify":
        try:
            r = identify(argv[2])
        except Exception as e:
            r = {"kind": "unknown", "game": None, "title": None, "name": os.path.basename(argv[2]), "missing": [],
                 "message": "It could not be read (%s)." % e}
        print(json.dumps(r))
        return 0
    if len(argv) == 7 and argv[1] == "prepare" and argv[2] in PATCHES:
        try:
            prepare(*argv[2:])
        except Exception as e:
            shutil.rmtree(argv[5], ignore_errors=True)
            print("prepare: %s" % e, file=sys.stderr)
            disc.say(argv[6], 100, "ERROR: %s" % (str(e)[:1].upper() + str(e)[1:]))
            return 1
        return 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
