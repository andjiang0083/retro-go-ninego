#!/usr/bin/env python3
"""CJK font coverage gate — gameboymini (Waveshare ESP32-S3-Touch-LCD-1.54, 240×240, 九宫格触摸).

Every non-ASCII character in the ZH translation strings must have a glyph in
components/retro-go/fonts/ArialCJK12.c — otherwise it renders BLANK on device
(silent failure, no error at build time). Found 2026-12-22: 。，！？： were
missing from the shipped font while used by ~15 ZH strings.

Machine-checkable gate: exit 0 = covered, exit 1 = missing glyphs listed.
Run after ANY change to translations.h or the font.

If this fails: regenerate the font with tools/gen_arial_font.py
(needs PIL + /System/Library/Fonts/Supplemental/Arial Unicode.ttf), then re-run.
"""
import re
import sys
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
FONT = ROOT / "components/retro-go/fonts/ArialCJK12.c"
TRANS = ROOT / "components/retro-go/translations.h"


def font_codepoints():
    src = FONT.read_text(encoding="utf-8", errors="replace")
    return {int(m, 16) for m in re.findall(r"/\* U\+([0-9A-Fa-f]{4,6})", src)}


def zh_strings():
    src = TRANS.read_text(encoding="utf-8", errors="replace")
    # matches [RG_LANG_ZH] = "..." everywhere (translation table + language_names)
    return re.findall(r"\[RG_LANG_ZH\]\s*=\s*\"([^\"]*)\"", src)


def main():
    have = font_codepoints()
    used = set()
    for s in zh_strings():
        for ch in s:
            if ord(ch) > 127:
                used.add(ord(ch))
    missing = sorted(used - have)
    print(f"font glyphs: {len(have)} | non-ASCII chars in ZH strings: {len(used)}")
    if missing:
        print("MISSING GLYPHS (will render blank on device):")
        for cp in missing:
            print(f"  U+{cp:04X} {chr(cp)}")
        sys.exit(1)
    print("OK: full coverage")


if __name__ == "__main__":
    main()
