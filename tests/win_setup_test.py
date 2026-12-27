#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""win_setup_test.py <setup.exe> [pictures dir]: clicks through the Windows setup program as a player would, on Windows.
The last page offers the desktop icon, ticked; the icon opens the launcher; uninstalling takes it away again."""
import ctypes, os, subprocess, sys, time
from ctypes import wintypes

NAME = "Need for Speed Classics"
APP = os.path.join(os.environ["LOCALAPPDATA"], "Programs", NAME)
u = ctypes.WinDLL("user32", use_last_error=True)
u.FindWindowW.restype = u.GetDlgItem.restype = wintypes.HWND
u.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
u.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
u.IsWindowEnabled.argtypes = u.IsWindowVisible.argtypes = [wintypes.HWND]
u.SendMessageW.argtypes = u.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
u.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
EACH = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
u.EnumChildWindows.argtypes = [wintypes.HWND, EACH, wintypes.LPARAM]
BM_CLICK, BM_GETCHECK, WM_CLOSE = 0xF5, 0xF0, 0x10


def powershell(line):
    return subprocess.run(["powershell", "-NoProfile", "-Command", line], stdout=subprocess.PIPE, text=True, check=True).stdout.strip()


def wait(what, f, seconds):
    end = time.time() + seconds
    while time.time() < end:
        r = f()
        if r:
            return r
        time.sleep(0.5)
    sys.exit("FAIL: waited %d s for %s" % (seconds, what))


def children(w):
    out = {}

    def one(h, _):
        b = ctypes.create_unicode_buffer(300)
        u.GetWindowTextW(h, b, 300)
        if b.value and u.IsWindowVisible(h):
            out[b.value.replace("&", "")] = h
        return True
    u.EnumChildWindows(w, EACH(one), 0)
    return out


def picture(name):
    if len(sys.argv) > 2:
        try:
            from PIL import ImageGrab
            os.makedirs(sys.argv[2], exist_ok=True)
            ImageGrab.grab().save(os.path.join(sys.argv[2], name + ".png"))
        except Exception as e:
            print("no picture:", e)


desktop = powershell("[Environment]::GetFolderPath('Desktop')")
icon = os.path.join(desktop, NAME + ".lnk")
if os.path.exists(icon):
    os.remove(icon)
subprocess.Popen([sys.argv[1]])
w = wait("the setup window", lambda: u.FindWindowW("#32770", NAME + " Setup"), 60)
wait("its first page", lambda: "Install" in children(w), 20)
picture("setup-1")
u.PostMessageW(u.GetDlgItem(w, 1), BM_CLICK, 0, 0)
BOXES = ("Open " + NAME, "Put an icon on the desktop")
# the button says Finish a moment before the last page and its boxes are there
page = wait("the last page and its boxes", lambda: (lambda c: c if "Finish" in c and all(t in c for t in BOXES) else None)(children(w)), 300)
picture("setup-2")
print("last page:", sorted(page))
for text in BOXES:
    if u.SendMessageW(page[text], BM_GETCHECK, 0, 0) != 1:
        sys.exit("FAIL: not ticked: " + text)
u.PostMessageW(u.GetDlgItem(w, 1), BM_CLICK, 0, 0)
wait("the desktop icon", lambda: os.path.exists(icon), 20)
target = powershell("(New-Object -ComObject WScript.Shell).CreateShortcut('%s').TargetPath" % icon)
if os.path.normcase(target) != os.path.normcase(os.path.join(APP, NAME + ".exe")):
    sys.exit("FAIL: the icon opens " + target)
launcher = lambda: u.FindWindowW("NfsClassicsLauncher", None)
u.PostMessageW(wait("the launcher, opened by the last page", launcher, 60), WM_CLOSE, 0, 0)
wait("the launcher to close", lambda: not launcher(), 30)
time.sleep(2)
os.startfile(icon)
wait("the launcher, opened by the icon", launcher, 60)
time.sleep(3)
picture("desktop-icon")
subprocess.run([os.path.join(APP, "Uninstall.exe"), "/S"], check=True)
wait("uninstalling", lambda: not os.path.exists(icon) and not os.path.exists(os.path.join(APP, NAME + ".exe")), 120)
print("windows setup: ok")
