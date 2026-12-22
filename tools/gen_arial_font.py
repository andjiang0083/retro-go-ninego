#!/usr/bin/env python3
"""Generate CJK bitmap font from Arial Unicode (proven working font)."""
import re
from PIL import Image, ImageDraw, ImageFont

FONT_PATH = '/System/Library/Fonts/Supplemental/Arial Unicode.ttf'
FONT_SIZE = 12
OUTPUT = 'components/retro-go/fonts/ArialCJK12.c'

# Load existing translations to get all ZH strings
with open('components/retro-go/translations.h') as f:
    content = f.read()

zh_pairs = re.findall(r'\[RG_LANG_ZH\]\s*=\s*"([^"]*)"', content)
en_pairs = re.findall(r'\[RG_LANG_EN\]\s*=\s*"([^"]*)"', content)

# Collect all unique NON-ASCII characters from ZH translations:
# CJK ideographs AND CJK/fullwidth punctuation (。，！？：…).
# The old 一-鿿-only filter silently dropped sentence punctuation —
# affected strings rendered with blank marks on device (found 2026-12-22).
cjk_chars = set()
for s in zh_pairs:
    for ch in s:
        if ord(ch) > 127:
            cjk_chars.add(ch)

# Latin chars: all printable ASCII (32-126) plus extended (160-255)
latin_chars = set()
for s in en_pairs:
    for ch in s:
        code = ord(ch)
        if 32 <= code <= 126 or 160 <= code <= 255:
            latin_chars.add(ch)
for code in range(32, 127):
    latin_chars.add(chr(code))

all_chars = sorted(set(cjk_chars) | latin_chars, key=ord)
print(f'CJK chars: {len(cjk_chars)}, Latin chars: {len(latin_chars)}, Total: {len(all_chars)}')

# Load font
font = ImageFont.truetype(FONT_PATH, FONT_SIZE)

def find_bounding_box(image):
    pixels = image.load()
    width, height = image.size
    x_min, y_min = width, height
    x_max, y_max = 0, 0
    for y in range(height):
        for x in range(width):
            if pixels[x, y] >= 1:
                x_min = min(x_min, x)
                y_min = min(y_min, y)
                x_max = max(x_max, x)
                y_max = max(y_max, y)
    if x_min > x_max or y_min > y_max:
        return None
    return (x_min, y_min, x_max + 1, y_max + 1)

# Generate font data - exactly matching font_converter.py algorithm
font_data = []
for char in all_chars:
    char_code = ord(char)
    char_str = char if 32 <= char_code < 127 else chr(char_code)
    image = Image.new("1", (FONT_SIZE * 2, FONT_SIZE * 2), 0)
    draw = ImageDraw.Draw(image)
    draw.text((1, 0), char_str, font=font, fill=255)

    bbox = find_bounding_box(image)
    if bbox is None:
        width, height = 0, 0
        offset_x, offset_y = 0, 0
        adv_w = 0
    else:
        x0, y0, x1, y1 = bbox
        width, height = x1 - x0, y1 - y0
        offset_x, offset_y = x0, y0
        if offset_x:
            offset_x -= 1
        try:
            adv_w = int(draw.textlength(char_str, font=font))
            adv_w = max(adv_w, width + offset_x)
        except Exception:
            adv_w = width + offset_x

    # Extract bitmap data - exact algorithm from font_converter.py
    if bbox is not None:
        cropped_image = image.crop(bbox)
    bitmap = []
    if bbox is not None:
        row = 0
        i = 0
        for y in range(height):
            for x in range(width):
                if i == 8:
                    bitmap.append(row)
                    row = 0
                    i = 0
                pixel = 1 if cropped_image.getpixel((x, y)) else 0
                row = (row << 1) | pixel
                i += 1
        bitmap.append(row << (8 - i))
        bitmap = bitmap[0:int((width * height + 7) / 8)]

    glyph = {"char_code": char_code, "ofs_y": int(offset_y), "box_w": int(width),
              "box_h": int(height), "ofs_x": int(offset_x), "adv_w": int(adv_w), "bitmap": bitmap}
    font_data.append(glyph)

# Adjust offsets for max height
max_height = max(FONT_SIZE, max(g["ofs_y"] + g["box_h"] for g in font_data))
if max_height > FONT_SIZE:
    min_ofs_y = min((g["ofs_y"] if g["box_h"] > 0 else 1000) for g in font_data)
    for g in font_data:
        if min_ofs_y > 0 and g["ofs_y"] >= min_ofs_y:
            g["ofs_y"] -= min_ofs_y
    max_height = max(FONT_SIZE, max(g["ofs_y"] + g["box_h"] for g in font_data))

memory_usage = sum(len(g["bitmap"]) + 8 for g in font_data)

# Write C file
with open(OUTPUT, 'w') as f:
    f.write('#include "../rg_gui.h"\n\n')
    f.write('// File generated from Arial Unicode (macOS system font)\n\n')
    f.write(f'// Font           : Arial Unicode\n')
    f.write(f'// Point Size     : {FONT_SIZE}\n')
    f.write(f'// Memory usage   : {memory_usage} bytes\n')
    f.write(f'// Characters     : {len(font_data)} ({len(cjk_chars)} CJK)\n\n')
    f.write(f'const rg_font_t font_ArialCJK12 = {{\n')
    f.write(f'    .name = "Arial CJK",\n')
    f.write(f'    .type = 1,\n')
    f.write(f'    .width = 0,\n')
    f.write(f'    .height = {max_height},\n')
    f.write(f'    .chars = {len(font_data)},\n')
    f.write(f'    .data = {{\n')
    for g in font_data:
        cc = g['char_code']
        ch = chr(cc) if 32 <= cc < 127 else '?'
        header = [cc & 0xFF, cc >> 8, g['ofs_y'], g['box_w'], g['box_h'], g['ofs_x'], g['adv_w']]
        f.write(f'        /* U+{cc:04X} {ch} */\n        ')
        f.write(', '.join(f'0x{b:02X}' for b in header))
        f.write(',\n        ')
        if len(g['bitmap']) > 0:
            f.write(', '.join(f'0x{b:02X}' for b in g['bitmap']))
            f.write(',')
        f.write('\n')
    f.write('\n        // Terminator\n')
    f.write('        0x00, 0x00,\n')
    f.write('    },\n')
    f.write('};\n')

print(f'Done! Wrote {OUTPUT}')
print(f'Memory: {memory_usage} bytes ({memory_usage/1024:.1f} KB)')
print(f'Glyphs: {len(font_data)}')
