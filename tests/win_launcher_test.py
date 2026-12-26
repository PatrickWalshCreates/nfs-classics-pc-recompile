#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The installed Windows launcher, on Windows: opens it, drives its real page (WebView2's debugging port, Playwright),
and checks that its window answers: the state, a refused folder through the kit's Python, the build log.
    python tests/win_launcher_test.py <folder of the installed launcher> <folder for pictures>
"""
import os
import subprocess
import sys
import tempfile
import time

from PIL import ImageGrab

here, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
root = tempfile.mkdtemp()
empty = os.path.join(root, "a folder, not a game")
os.makedirs(empty)
plain = "--plain" in sys.argv                   # as a player opens it: nothing attached, the picture alone is looked at
env = dict(os.environ, NFSPC_ROOT=os.path.join(root, "data"))
if not plain:
    env.update(WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--remote-debugging-port=9333")
app = subprocess.Popen([os.path.join(here, "Need for Speed Classics.exe")], env=env)


def report():
    """what is there, in words: the launcher's log, its windows, the web view's programs"""
    import ctypes
    u, seen = ctypes.windll.user32, []

    def text(w, f):
        b = ctypes.create_unicode_buffer(300)
        f(w, b, 300)
        return b.value

    @ctypes.WINFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)
    def each(w, _):
        pid = ctypes.c_ulong()
        u.GetWindowThreadProcessId(ctypes.c_void_p(w), ctypes.byref(pid))
        if pid.value == app.pid:
            seen.append(w)
        return 1

    @ctypes.WINFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)
    def child(w, _):
        w = ctypes.c_void_p(w)
        print("   ", text(w, u.GetClassNameW), "|", text(w, u.GetWindowTextW))
        return 1
    u.EnumWindows(each, None)
    for w in seen:
        print("window", text(ctypes.c_void_p(w), u.GetClassNameW), "|", text(ctypes.c_void_p(w), u.GetWindowTextW))
        u.EnumChildWindows(ctypes.c_void_p(w), child, None)
    log = os.path.join(root, "data", "Installer", "logs", "launcher.log")
    print(open(log).read() if os.path.exists(log) else "no launcher.log")
    subprocess.run(["powershell", "-c", "Get-CimInstance Win32_Process -Filter \"Name='msedgewebview2.exe'\" | ForEach-Object { $_.CommandLine.Substring(0, "
                    "[Math]::Min(700, $_.CommandLine.Length)) }"])


if plain:
    try:
        for n in range(60):
            time.sleep(1)
            assert app.poll() is None, "the launcher closed"
            shot = ImageGrab.grab().convert("RGB")
            yellow = sum(c for c, (red, g, b) in shot.getcolors(1 << 24) if red > 240 and 195 < g < 225 and b < 60)
            if yellow > 3000:                   # its yellow button: the page is drawn and its script has run
                break
        shot.save(os.path.join(out, "plain.png"))
        if yellow <= 3000:
            report()
            sys.exit("FAIL: the window has no page after 60 s (%d yellow pixels)" % yellow)
        print("opened as a player does: the page is there after %d s (%d yellow pixels)" % (n + 1, yellow))
    finally:
        app.kill()
    sys.exit(0)

from playwright.sync_api import sync_playwright
try:
    with sync_playwright() as p:
        for _ in range(60):
            time.sleep(1)
            assert app.poll() is None, "the launcher closed"
            try:
                browser = p.chromium.connect_over_cdp("http://127.0.0.1:9333")
                if browser.contexts and browser.contexts[0].pages:
                    break
                last = "the web view has no page yet"
                browser.close()
            except Exception as e:
                last = e
        else:
            ImageGrab.grab().save(os.path.join(out, "failed.png"))
            report()
            raise SystemExit("no page: %s" % last)
        page = browser.contexts[0].pages[0]
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        try:
            page.wait_for_function("(document.getElementById('title') || {}).textContent")
        except Exception:
            print("pages:", [(q.url, q.evaluate("document.readyState")) for c in browser.contexts for q in c.pages])
            ImageGrab.grab().save(os.path.join(out, "failed.png"))
            report()
            raise
        assert page.evaluate("WIN && PC === 'PC'")
        assert page.evaluate("st.version") == open(os.path.join(here, "kit", "VERSION")).read().strip()
        assert page.evaluate("Object.keys(st.games).length") == 5
        time.sleep(2)
        ImageGrab.grab().save(os.path.join(out, "library.png"))
        page.click("#addbtn")
        time.sleep(1)
        ImageGrab.grab().save(os.path.join(out, "add.png"))
        page.evaluate("f => start({ game: 'nfs3', src: f })", empty)
        page.wait_for_selector("text=It didn't build", timeout=60000)
        assert "not one of the games" in page.inner_text("#work .lead"), page.inner_text("#work")
        ImageGrab.grab().save(os.path.join(out, "refused.png"))
        assert not errors, errors
    log = open(os.path.join(root, "data", "Installer", "logs", "install.log"), encoding="utf-8").read()
    print(log)
    print("the installed launcher: ok")
finally:
    app.kill()
