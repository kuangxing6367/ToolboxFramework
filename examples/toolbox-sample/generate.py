#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate the example toolbox bundle from catalog.json.

The bundle demonstrates directory-driven categories, searchable tool cards and
per-tool icons. It contains NO third-party binaries and NO third-party icons:
each entry is a placeholder launcher plus a freshly generated, self-made icon.
Tool names, publishers and descriptions come from the public catalog of the
图吧工具箱 WinUI3 project (see SOURCES.md).
"""
import json
import os
import re

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.join(HERE, "tools")
CATALOG = os.path.join(HERE, "catalog.json")

# One accent per category, used by the generated icons.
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

FONT_FILE = "C:/Windows/Fonts/arialbd.ttf"
SIZE = 32


def initials(name):
    """Short ASCII label for an icon: word initials or first letters."""
    parts = [p for p in re.split(r"[^A-Za-z0-9]+", name) if p]
    if len(parts) >= 2:
        label = "".join(p[0] for p in parts)[:3]
    elif parts:
        word = parts[0]
        label = word[:2] if len(word) > 2 else word
    else:
        label = "?"
    return label.upper()


def make_icon(path, label, color):
    img = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    r = 6
    draw.rounded_rectangle((1, 1, SIZE - 2, SIZE - 2), radius=r, fill=color)
    draw.rounded_rectangle(
        (1, 1, SIZE - 2, SIZE - 2), radius=r,
        outline=(255, 255, 255, 55), width=1,
    )
    font = ImageFont.truetype(FONT_FILE, 15 if len(label) <= 2 else 12)
    box = draw.textbbox((0, 0), label, font=font)
    tw, th = box[2] - box[0], box[3] - box[1]
    draw.text(
        ((SIZE - tw) / 2 - box[0], (SIZE - th) / 2 - box[1] - 1),
        label, font=font, fill=(255, 255, 255, 255),
    )
    img.save(path, format="ICO", sizes=[(SIZE, SIZE)])


def write_launcher(path, entry, cat_name):
    # Pure ASCII so XP cmd.exe never mangles the text.
    name = entry["name"].encode("ascii", "replace").decode("ascii")
    pub = entry["pub"].encode("ascii", "replace").decode("ascii") or "(unspecified)"
    cat_ascii = cat_name.encode("ascii", "replace").decode("ascii")
    lines = [
        "@echo off",
        "echo.",
        "echo   Example entry : " + name,
        "echo   Category      : " + cat_ascii,
        "echo   Publisher     : " + pub,
        "echo.",
        "echo   This is a placeholder shipped with the framework example.",
        "echo   No third-party binary is bundled. Get the tool from its",
        "echo   official channel and obey its own license before use.",
        "echo.",
        "pause",
    ]
    with open(path, "w", encoding="ascii", newline="\r\n") as fh:
        fh.write("\n".join(lines) + "\n")


def ini_escape(text):
    return text.replace("|", "/").replace("\r", " ").replace("\n", " ")


def main():
    with open(CATALOG, encoding="utf-8") as fh:
        catalog = json.load(fh)

    if os.path.isdir(TOOLS):
        import shutil

        shutil.rmtree(TOOLS)
    os.makedirs(TOOLS)

    total = 0
    for cat_name, entries in catalog.items():
        folder = os.path.join(TOOLS, cat_name)
        os.makedirs(folder)
        color = COLORS.get(cat_name, (96, 104, 120))
        lines = [
            "[category]",
            "name=" + cat_name,
            "desc=",
            "onlylisted=true",
            "",
            "[files]",
        ]
        for entry in entries:
            key = entry["key"]
            name = entry["name"]
            desc = entry["desc"] or ("由 " + entry["pub"] + " 发布" if entry["pub"] else "第三方工具示例条目")
            launcher = key + ".cmd"
            icon = key + ".ico"
            write_launcher(os.path.join(folder, launcher), entry, cat_name)
            make_icon(os.path.join(folder, icon), initials(name), color)
            desc = ini_escape(desc)
            lines.append(
                launcher + "=" + ini_escape(name) + "|" + desc + "||" + icon + "|0"
            )
            total += 1
        with open(os.path.join(folder, "list.ini"), "w", encoding="utf-8", newline="\r\n") as fh:
            fh.write("\n".join(lines) + "\n")

    print("generated", total, "entries in", len(catalog), "categories")


if __name__ == "__main__":
    main()
