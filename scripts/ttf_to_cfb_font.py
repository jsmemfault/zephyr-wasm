#!/usr/bin/env python3
"""
Convert a TTF font to a Zephyr CFB VPACKED bitmap font.

Usage: python3 ttf_to_cfb_font.py <ttf_file> <width> <height> <output.c>
"""
import sys
from PIL import Image, ImageDraw, ImageFont


def render_font(ttf_path, char_w, char_h, first_char=32, last_char=126):
    """Render each ASCII character to a bitmap and pack as VPACKED."""

    # Find the right point size: width must fit, allow slight vertical overflow
    # (descenders can clip — most text is uppercase/lowercase body)
    best_size = char_h
    for sz in range(char_h + 6, max(char_h - 8, 4), -1):
        font = ImageFont.truetype(ttf_path, sz)
        bbox = font.getbbox('M')
        gw = bbox[2] - bbox[0]
        a, d = font.getmetrics()
        # Width must fit; height can exceed by up to 25% of descent
        if gw <= char_w and a <= char_h:
            best_size = sz
            break

    font = ImageFont.truetype(ttf_path, best_size)

    # Get consistent font metrics for baseline alignment
    ascent, descent = font.getmetrics()
    total_font_height = ascent + descent

    # Vertical offset: center the font's total height in the cell
    y_offset = max(0, (char_h - total_font_height) // 2)

    # For monospace: use a single horizontal offset based on the font's
    # average character width, not per-character centering
    test_bbox = font.getbbox('M')
    avg_width = test_bbox[2] - test_bbox[0]
    x_base_offset = max(0, (char_w - avg_width) // 2)

    tile_rows = char_h // 8
    if char_h % 8 != 0:
        tile_rows += 1

    bitmap_data = []

    # Compute ONE fixed origin for ALL characters.
    # Render a reference char to find the font's natural origin offset.
    ref_bbox = font.getbbox('H')
    # x: center the font's advance width in the cell
    # For monospace, all chars have the same advance width
    ref_w = ref_bbox[2] - ref_bbox[0]
    fixed_x = (char_w - ref_w) // 2 - ref_bbox[0]
    # y: align baseline so ascenders/descenders fit in the cell
    fixed_y = y_offset - ref_bbox[1]

    print(f"  Font size: {best_size}pt, metrics: ascent={ascent} descent={descent}")
    print(f"  Cell: {char_w}x{char_h}, origin: ({fixed_x}, {fixed_y})")

    for ch in range(first_char, last_char + 1):
        c = chr(ch)
        img = Image.new('1', (char_w, char_h), 0)
        draw = ImageDraw.Draw(img)

        # Same position for EVERY character — monospace font handles spacing
        draw.text((fixed_x, fixed_y), c, fill=1, font=font)

        # Convert to VPACKED: glyph_ptr[col * (height/8) + tile_row]
        # Each byte = 8 vertical pixels, LSB = top
        pixels = img.load()
        char_bytes = []

        for col in range(char_w):
            for tile_row in range(tile_rows):
                byte_val = 0
                for bit in range(8):
                    row = tile_row * 8 + bit
                    if row < char_h and pixels[col, row]:
                        byte_val |= (1 << bit)
                char_bytes.append(byte_val)

        bitmap_data.extend(char_bytes)

    return bitmap_data


def generate_c_file(bitmap_data, char_w, char_h, first_char, last_char,
                     font_name, output_path):
    with open(output_path, 'w') as f:
        f.write(f"""/*
 * {font_name} {char_w}x{char_h} CFB bitmap font
 * Auto-generated from TTF by ttf_to_cfb_font.py
 * SPDX-License-Identifier: OFL-1.1
 */
#include <zephyr/display/cfb.h>

static const uint8_t cfb_font_{font_name}_{char_w}{char_h:02d}[] = {{
""")

        for i, b in enumerate(bitmap_data):
            if i % 16 == 0:
                f.write("\t")
            f.write(f"0x{b:02X},")
            if i % 16 == 15 or i == len(bitmap_data) - 1:
                f.write("\n")
            else:
                f.write(" ")

        f.write(f"""}};

FONT_ENTRY_DEFINE({font_name}_{char_w}{char_h:02d},
\t\t  {char_w},
\t\t  {char_h},
\t\t  CFB_FONT_MONO_VPACKED,
\t\t  cfb_font_{font_name}_{char_w}{char_h:02d},
\t\t  {first_char},
\t\t  {last_char}
);
""")

    print(f"Generated {output_path}: {font_name} {char_w}x{char_h}, "
          f"{last_char - first_char + 1} chars, {len(bitmap_data)} bytes")


if __name__ == '__main__':
    if len(sys.argv) < 5:
        print(f"Usage: {sys.argv[0]} <ttf_file> <width> <height> <output.c>")
        sys.exit(1)

    ttf_path = sys.argv[1]
    char_w = int(sys.argv[2])
    char_h = int(sys.argv[3])
    output_path = sys.argv[4]

    first_char = 32
    last_char = 126

    bitmap_data = render_font(ttf_path, char_w, char_h, first_char, last_char)

    generate_c_file(bitmap_data, char_w, char_h, first_char, last_char,
                     "jetbrains", output_path)
