"""Real mouse-click verification for the toolbox UI.

Uses Win32 SendInput for clicks and Pillow ImageGrab for screenshots.
The window is brought to the foreground before every capture.
"""
import ctypes
import os
import sys
import time
from ctypes import wintypes

from PIL import ImageGrab

user32 = ctypes.WinDLL("user32", use_last_error=True)

SW_RESTORE = 9
WM_SETTEXT = 0x000C
WM_GETTEXT = 0x000D
WM_GETTEXTLENGTH = 0x000E

user32.FindWindowW.restype = wintypes.HWND
user32.SetForegroundWindow.argtypes = [wintypes.HWND]
user32.SetForegroundWindow.restype = wintypes.BOOL
user32.ShowWindow.argtypes = [wintypes.HWND, ctypes.c_int]
user32.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.GetWindowRect.restype = wintypes.BOOL
user32.SetCursorPos.argtypes = [ctypes.c_int, ctypes.c_int]
user32.mouse_event.argtypes = [wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                               wintypes.DWORD, ctypes.c_void_p]
user32.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM,
                                ctypes.c_void_p]
user32.SendMessageW.restype = ctypes.c_ssize_t
user32.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
user32.GetDlgItem.restype = wintypes.HWND


def find_window(title_substr):
    found = []

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def cb(hwnd, _):
        length = user32.GetWindowTextLengthW(hwnd)
        if length == 0:
            return True
        buf = ctypes.create_unicode_buffer(length + 1)
        user32.GetWindowTextW(hwnd, buf, length + 1)
        if title_substr in buf.value and user32.IsWindowVisible(hwnd):
            found.append(hwnd)
            return False
        return True

    user32.EnumWindows(cb, 0)
    return found[0] if found else None


def rect(hwnd):
    r = wintypes.RECT()
    user32.GetWindowRect(hwnd, ctypes.byref(r))
    return r.left, r.top, r.right, r.bottom


def foreground(hwnd):
    user32.ShowWindow(hwnd, SW_RESTORE)
    user32.SetForegroundWindow(hwnd)
    time.sleep(0.4)


def click(x, y):
    user32.SetCursorPos(x, y)
    time.sleep(0.15)
    user32.mouse_event(0x0002, 0, 0, 0, None)  # LEFTDOWN
    time.sleep(0.08)
    user32.mouse_event(0x0004, 0, 0, 0, None)  # LEFTUP
    time.sleep(0.35)


def shot(path):
    ImageGrab.grab().save(path)
    print("saved", path)


def set_edit_text(hwnd, ctrl_id, text):
    edit = user32.GetDlgItem(hwnd, ctrl_id)
    if not edit:
        print("edit control not found", ctrl_id)
        return
    user32.SendMessageW(edit, WM_SETTEXT, 0,
                        ctypes.cast(ctypes.c_wchar_p(text), ctypes.c_void_p))
    time.sleep(0.4)


def main():
    hwnd = None
    for attempt in range(15):
        hwnd = find_window("工具箱")
        if hwnd:
            break
        time.sleep(0.5)
    if not hwnd:
        print("WINDOW NOT FOUND")
        return 1
    foreground(hwnd)
    l, t, r, b = rect(hwnd)
    print("window rect", l, t, r, b, "size", r - l, b - t)
    outdir = os.path.join(os.path.dirname(__file__), "screenshots")
    os.makedirs(outdir, exist_ok=True)

    # 1. Main (dark, default)
    shot(os.path.join(outdir, "01-main.png"))

    # 2. Theme toggle: title bar theme button is at window right-184..right-138.
    click(r - 160, t + 24)
    shot(os.path.join(outdir, "02-light.png"))
    # toggle back to dark
    click(r - 160, t + 24)
    shot(os.path.join(outdir, "03-dark-again.png"))

    # 3. Global search: send WM_SETTEXT (verified to carry Unicode correctly).
    set_edit_text(hwnd, 3, "计算")
    shot(os.path.join(outdir, "04-global-search.png"))
    set_edit_text(hwnd, 3, "")

    # 4. Favourite star. Grid starts at client (320,184); card 0 at
    # (320+36, 184+36) = (356,220); star centre at (card.right-21, card.top+19)
    # = (356+300-21, 220+19) = (635,239) client.
    click(l + 635, t + 239)
    shot(os.path.join(outdir, "05-favorited.png"))

    # 5. Switch category: click second nav item (~ y = TITLE_H+48 + 40*1 + 20 = 48+48+40+20=156 client)
    click(l + 160, t + 156)
    shot(os.path.join(outdir, "06-category.png"))

    # 6. Right-click a card for context menu
    user32.SetCursorPos(l + 500, t + 260)
    user32.mouse_event(0x0008, 0, 0, 0, None)  # RIGHTDOWN
    time.sleep(0.1)
    user32.mouse_event(0x0010, 0, 0, 0, None)  # RIGHTUP
    time.sleep(0.4)
    shot(os.path.join(outdir, "07-context-menu.png"))
    # dismiss
    click(l + 700, t + 400)

    print("DONE")
    return 0


if __name__ == "__main__":
    sys.exit(main())
