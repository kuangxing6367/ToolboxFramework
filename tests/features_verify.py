"""Verify real file icons, hover info tip and collapsible navigation."""
import ctypes
import os
import time

from ctypes import wintypes
from PIL import ImageGrab

u = ctypes.WinDLL("user32", use_last_error=True)
u.FindWindowW.restype = wintypes.HWND
u.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
u.SetForegroundWindow.argtypes = [wintypes.HWND]
u.SetCursorPos.argtypes = [ctypes.c_int, ctypes.c_int]
u.mouse_event.argtypes = [wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                          wintypes.DWORD, ctypes.c_void_p]

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "screenshots_features")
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


def move(x, y):
    u.SetCursorPos(int(x), int(y))
    time.sleep(0.2)


def click(x, y):
    move(x, y)
    u.mouse_event(0x0002, 0, 0, 0, None)  # LEFTDOWN
    u.mouse_event(0x0004, 0, 0, 0, None)  # LEFTUP
    time.sleep(0.5)


def main():
    hwnd = find_window()
    if not hwnd:
        print("WINDOW NOT FOUND")
        return 1
    u.SetForegroundWindow(hwnd)
    time.sleep(0.5)
    r = wintypes.RECT()
    u.GetWindowRect(hwnd, ctypes.byref(r))
    left, top = r.left, r.top
    print("window", left, top, r.right, r.bottom)

    # Move mouse away from UI first.
    move(left + 700, top + 700)
    shot("01-main-icons.png")

    # Hover the first card (~ x=400, y=230 client) to trigger the info tip.
    move(left + 420, top + 230)
    time.sleep(0.8)
    shot("02-hover-tip.png")

    # Click the hamburger to collapse the nav pane.
    click(left + 28, top + 48 + 24)
    shot("03-collapsed.png")

    # Click again to expand.
    click(left + 28, top + 48 + 24)
    shot("04-expanded.png")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
