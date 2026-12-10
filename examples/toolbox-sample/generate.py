#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate the example toolbox bundle from catalog.json.

Every entry becomes a tiny Win32 PE32 placeholder executable with a real,
resource-embedded icon. The framework reads that icon from the file with
ExtractIconExW, so the cards exercise the real icon pipeline instead of
drawing fake glyphs. No third-party binary and no third-party icon is used:
the placeholder is compiled from placeholder.c and every icon is drawn here.

Requires: Python 3, Pillow, and the 32-bit MinGW-w64 toolchain (gcc + windres).
"""
import json
import os
import shutil
import subprocess
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.join(HERE, "tools")
CATALOG = os.path.join(HERE, "catalog.json")
BUILD = os.path.join(HERE, ".build")
SRC = os.path.join(HERE, "placeholder.c")

TOOLCHAIN = os.environ.get("MINGW32_BIN", "C:/zc-dev/msys64/mingw32/bin")
CC = os.path.join(TOOLCHAIN, "i686-w64-mingw32-gcc.exe")
WINDRES = os.path.join(TOOLCHAIN, "windres.exe")

# Category -> accent colour for the generated glyph icons (RGB).
COLORS = {
    "处理器工具": (197, 94, 43),
    "显卡工具": (56, 142, 92),
    "硬盘工具": (43, 110, 176),
    "内存工具": (138, 84, 168),
    "综合检测": (150, 90, 40),
    "外设工具": (176, 74, 96),
    "显示器工具": (48, 120, 140),
    "烤鸡工具": (188, 64, 52),
    "其他工具": (96, 104, 120),
}
DEFAULT_COLOR = (96, 104, 120)

# Semantic glyph selected by keyword. Each is a simple line-art drawing.
GLYPHS = (
    ("chip", ("cpu", "core", "prime", "linx", "superpi", "wprime", "xiangqi", "throttle", "c2c", "zen", "memtest", "tm5", "thaiphoon")),
    ("display", ("gpu", "display", "monitor", "hdr", "ufo", "inspector", "ddu", "fpt", "gputest", "furmark", "dxvachecker")),
    ("disk", ("disk", "ssd", "hdd", "ntune", "bootice", "h2testw", "llftool", "ssdz", "urwtest", "txbench", "wiztree", "sniffer", "windirstat", "finaldata", "mydisktest", "freemove", "at")),
    ("memory", ("ram", "memory", "mem", "魔方内存", "magnet")),
    ("network", ("net", "ping", "latency", "usb", "presentmon", "everything")),
    ("shield", ("aida", "hwinfo", "hwmonitor", "rweverything", "autoruns", "procmon", "rammap", "procexp", "blue", "debug", "process")),
    ("tool", ()),
)
SIZE = 64  # drawn large, downsampled for crisp 32x32 icon


def glyph_for(name):
    low = name.lower()
    for glyph, keys in GLYPHS:
        for key in keys:
            if key in low:
                return glyph
    return "tool"


def draw_glyph(draw, kind, color):
    """Draw a simple, recognisable line-art glyph. Coordinates in 64px space."""
    fg = color
    lw = 4
    if kind == "chip":
        draw.rounded_rectangle((20, 20, 44, 44), radius=4, outline=fg, width=lw)
        draw.rounded_rectangle((26, 26, 38, 38), radius=2, fill=fg)
        for p in (26, 32, 38):
            draw.line((p, 12, p, 20), fill=fg, width=lw - 1)
            draw.line((p, 44, p, 52), fill=fg, width=lw - 1)
            draw.line((12, p, 20, p), fill=fg, width=lw - 1)
            draw.line((44, p, 52, p), fill=fg, width=lw - 1)
    elif kind == "display":
        draw.rounded_rectangle((8, 12, 56, 44), radius=4, outline=fg, width=lw)
        draw.rectangle((20, 48, 44, 52), fill=fg)
        draw.rectangle((26, 44, 38, 48), fill=fg)
        draw.line((20, 30, 44, 30), fill=fg, width=2)
    elif kind == "disk":
        draw.ellipse((12, 12, 52, 52), outline=fg, width=lw)
        draw.ellipse((27, 27, 37, 37), fill=fg)
        draw.ellipse((30, 15, 34, 19), fill=fg)
        draw.arc((16, 16, 48, 48), 200, 320, fill=fg, width=lw - 1)
    elif kind == "memory":
        draw.rounded_rectangle((8, 22, 56, 42), radius=3, outline=fg, width=lw)
        for p in (14, 22, 30, 38, 46):
            draw.rectangle((p, 26, p + 4, 38), fill=fg)
        for p in (16, 26, 36, 46):
            draw.line((p, 42, p, 50), fill=fg, width=lw - 1)
    elif kind == "network":
        draw.ellipse((18, 18, 46, 46), outline=fg, width=lw)
        draw.arc((10, 10, 54, 54), 90, 270, fill=fg, width=lw - 1)
        draw.arc((10, 10, 54, 54), 270, 90, fill=fg, width=lw - 1)
        draw.ellipse((29, 29, 35, 35), fill=fg)
    elif kind == "shield":
        draw.polygon([(32, 10), (52, 18), (52, 36), (32, 54), (12, 36), (12, 18)], outline=fg)
        draw.line([(32, 10), (52, 18), (52, 36), (32, 54), (12, 36), (12, 18), (32, 10)], fill=fg, width=lw)
        draw.line((32, 22, 32, 38), fill=fg, width=lw - 1)
        draw.ellipse((30, 40, 34, 44), fill=fg)
    else:  # tool: crossed wrench/screwdriver silhouette
        draw.rounded_rectangle((16, 16, 48, 48), radius=8, outline=fg, width=lw)
        draw.line((22, 42, 42, 22), fill=fg, width=lw)
        draw.ellipse((40, 18, 48, 26), outline=fg, width=lw - 1)


def make_ico(path, name, color):
    img = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((2, 2, SIZE - 2, SIZE - 2), radius=10, fill=(30, 32, 36, 255))
    draw_glyph(d, glyph_for(name), color)
    img.save(path, format="ICO", sizes=[(32, 32), (48, 48), (64, 64)])


def write_rc(path, ico_ascii_name):
    # Only an ICON resource: keeps windres preprocessing simple and ASCII-only.
    with open(path, "w", encoding="ascii") as fh:
        fh.write('1 ICON "%s"\n' % ico_ascii_name)


def c_string_macro(value):
    # UTF-8 bytes as a C string literal; placeholder.c converts with MultiByteToWideChar.
    raw = value.encode("utf-8")
    return '"' + ''.join('\\x%02x' % b for b in raw) + '"'


_COUNTER = [0]


def build_tool(folder, entry, cat_name):
    key = entry["key"]
    name = entry["name"]
    pub = entry.get("pub") or "(unspecified)"
    color = COLORS.get(cat_name, DEFAULT_COLOR)

    stem = "%02d_%s" % (_COUNTER[0], "".join(
        c if (c.isalnum() and ord(c) < 128) else "_" for c in key))
    _COUNTER[0] += 1
    ico = os.path.join(BUILD, stem + ".ico")
    rc = os.path.join(BUILD, stem + ".rc")
    res = os.path.join(BUILD, stem + ".res")
    exe_tmp = os.path.join(BUILD, stem + ".exe")
    exe = os.path.join(folder, stem + ".exe")

    make_ico(ico, name, color)
    write_rc(rc, stem + ".ico")
    env = os.environ.copy()
    env["PATH"] = os.path.dirname(WINDRES) + os.pathsep + env.get("PATH", "")
    subprocess.check_call([WINDRES, "-i", stem + ".rc", "-o", stem + ".res", "-O", "coff"],
                          cwd=BUILD, env=env)
    defines = [
        '-DTOOL_NAME=%s' % c_string_macro(name),
        '-DTOOL_PUBLISHER=%s' % c_string_macro(pub),
        '-DTOOL_CATEGORY=%s' % c_string_macro(cat_name),
    ]
    subprocess.check_call([CC, "-Os", "-m32", "-D_WIN32_WINNT=0x0501"]
                          + defines + [SRC, os.path.join(BUILD, stem + ".res"),
                                       "-o", exe_tmp], env=env)
    # ld.exe cannot write to non-ASCII paths; move with Python after linking.
    shutil.move(exe_tmp, exe)
    return os.path.basename(exe)


def write_launcher_readme(path, cat_name):
    with open(path, "w", encoding="utf-8", newline="\r\n") as fh:
        fh.write("Example entries only.\n")
        fh.write("Each .exe here is a self-made placeholder built from placeholder.c.\n")
        fh.write("No third-party program or icon is included.\n")


def main():
    if not (os.path.isfile(CC) and os.path.isfile(WINDRES)):
        print("MinGW32 toolchain not found at", TOOLCHAIN, file=sys.stderr)
        return 2

    with open(CATALOG, encoding="utf-8") as fh:
        catalog = json.load(fh)

    if os.path.isdir(TOOLS):
        shutil.rmtree(TOOLS)
    os.makedirs(TOOLS)
    if os.path.isdir(BUILD):
        shutil.rmtree(BUILD)
    os.makedirs(BUILD)

    total = 0
    for cat_name, entries in catalog.items():
        folder = os.path.join(TOOLS, cat_name)
        os.makedirs(folder)
        lines = [
            "[category]",
            "name=" + cat_name,
            "desc=",
            "onlylisted=true",
            "",
            "[files]",
        ]
        for entry in entries:
            exe = build_tool(folder, entry, cat_name)
            name = entry["name"].replace("|", "/")
            desc = (entry["desc"] or "第三方工具示例条目").replace("|", "/")
            pub = (entry.get("pub") or "未标注").replace("|", "/")
            # name|desc|args|icon|iconIndex|publisher
            lines.append(exe + "=" + name + "|" + desc + "|||0|" + pub)
            total += 1
        with open(os.path.join(folder, "list.ini"), "w", encoding="utf-8", newline="\r\n") as fh:
            fh.write("\n".join(lines) + "\n")
        write_launcher_readme(os.path.join(folder, "_README.txt"), cat_name)

    shutil.rmtree(BUILD)
    print("built", total, "placeholder executables in", len(catalog), "categories")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
