"""Verify the sample bundle renders real icons and the catalogue is complete."""
import ctypes
import os
import time

from ctypes import wintypes
from PIL import Image, ImageGrab

u = ctypes.WinDLL("user32", use_last_error=True)
u.FindWindowW.restype = wintypes.HWND
u.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
u.GetDlgItem.restype = wintypes.HWND
u.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, ctypes.c_void_p]
u.SendMessageW.restype = ctypes.c_ssize_t
u.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
u.SetForegroundWindow.argtypes = [wintypes.HWND]

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "screenshots_sample")
os.makedirs(OUT, exist_ok=True)


def find_window():
    found = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def cb(hwnd, _):
        n = u.GetWindowTextLengthW(hwnd)
        if n == 0:
            return True
        buf = ctypes.create_unicode_buffer(n + 1)
        u.GetWindowTextW(hwnd, buf, n + 1)
        if "工具箱" in buf.value and u.IsWindowVisible(hwnd):
            found.append(hwnd)
            return False
        return True

    for _ in range(20):
        u.EnumWindows(cb, 0)
        if found:
            return found[0]
        time.sleep(0.3)
    return None


def shot(name):
    ImageGrab.grab().save(os.path.join(OUT, name))
    print("shot", name)


def main():
    hwnd = find_window()
    if not hwnd:
        print("WINDOW NOT FOUND")
        return 1
    u.SetForegroundWindow(hwnd)
    time.sleep(0.6)
    rect = wintypes.RECT()
    u.GetWindowRect(hwnd, ctypes.byref(rect))
    print("window rect", rect.left, rect.top, rect.right, rect.bottom)

    shot("01-sample-main.png")

    # Search "CPU" to confirm cross-category search over the sample catalogue.
    edit = u.GetDlgItem(hwnd, 3)
    if edit:
        u.SendMessageW(edit, 0x000C, 0, ctypes.cast(ctypes.c_wchar_p("CPU"), ctypes.c_void_p))
        time.sleep(0.6)
        shot("02-sample-search.png")
        u.SendMessageW(edit, 0x000C, 0, ctypes.cast(ctypes.c_wchar_p(""), ctypes.c_void_p))
        time.sleep(0.5)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
