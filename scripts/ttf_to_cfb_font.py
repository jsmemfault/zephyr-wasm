#!/usr/bin/env python3
"""
Convert a TTF font to a Zephyr CFB VPACKED bitmap font.

Usage: python3 ttf_to_cfb_font.py <ttf_file> <width> <height> <output.c>

Generates a C file with a FONT_ENTRY_DEFINE compatible with Zephyr's CFB.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

def render_font(ttf_path, char_w, char_h, first_char=32, last_char=126):
    """Render each ASCII character to a bitmap and pack as VPACKED."""
    font_size = char_h  # Start with height as point size

    # Try to find the best font size that fits in char_w x char_h
    for sz in range(char_h + 4, char_h - 6, -1):
        try:
            font = ImageFont.truetype(ttf_path, sz)
        except:
            continue
        # Check if 'M' fits
        img = Image.new('1', (char_w * 2, char_h * 2), 0)
        draw = ImageDraw.Draw(img)
        bbox = draw.textbbox((0, 0), 'M', font=font)
        w = bbox[2] - bbox[0]
        h = bbox[3] - bbox[1]
        if w <= char_w and h <= char_h:
            font_size = sz
            break

    font = ImageFont.truetype(ttf_path, font_size)

    num_chars = last_char - first_char + 1
    tile_rows = char_h // 8
    if char_h % 8 != 0:
        tile_rows += 1

    # Each char: char_w bytes per tile row, tile_rows tile rows
    bytes_per_char = char_w * tile_rows
    bitmap_data = []

    for ch in range(first_char, last_char + 1):
        c = chr(ch)
        # Render character
        img = Image.new('1', (char_w, char_h), 0)
        draw = ImageDraw.Draw(img)

        # Center the character
        bbox = draw.textbbox((0, 0), c, font=font)
        tw = bbox[2] - bbox[0]
        th = bbox[3] - bbox[1]
        x_off = max(0, (char_w - tw) // 2)
        y_off = max(0, (char_h - th) // 2) - bbox[1]

        draw.text((x_off, y_off), c, fill=1, font=font)

        # Convert to VPACKED format
        # CFB VPACKED layout: glyph_ptr[col * (height/8) + tile_row]
        # So data is: all tile rows for col 0, all tile rows for col 1, etc.
        # Each byte = 8 vertical pixels, LSB = top pixel
        pixels = img.load()
        char_bytes = []

        for col in range(char_w):
            for tile_row in range(tile_rows):
                byte_val = 0
                for bit in range(8):
                    row = tile_row * 8 + bit
                    if row < char_h and pixels[col, row]:
                        byte_val |= (1 << bit)  # LSB = top pixel
                char_bytes.append(byte_val)

        bitmap_data.extend(char_bytes)

    return bitmap_data, bytes_per_char, num_chars


def generate_c_file(bitmap_data, char_w, char_h, first_char, last_char,
                     font_name, output_path):
    """Generate a C source file with the font data."""
    with open(output_path, 'w') as f:
        f.write(f"""/*
 * {font_name} {char_w}x{char_h} CFB bitmap font
 * Auto-generated from TTF by ttf_to_cfb_font.py
 *
 * SPDX-License-Identifier: OFL-1.1
 */

#include <zephyr/display/cfb.h>

static const uint8_t cfb_font_{font_name.lower()}_{char_w}{char_h:02d}[] = {{
""")

        # Write data in rows of 16 bytes
        for i, b in enumerate(bitmap_data):
            if i % 16 == 0:
                f.write("\t")
            f.write(f"0x{b:02X},")
            if i % 16 == 15 or i == len(bitmap_data) - 1:
                f.write("\n")
            else:
                f.write(" ")

        f.write(f"""}};

FONT_ENTRY_DEFINE({font_name.lower()}_{char_w}{char_h:02d},
\t\t  {char_w},
\t\t  {char_h},
\t\t  CFB_FONT_MONO_VPACKED,
\t\t  cfb_font_{font_name.lower()}_{char_w}{char_h:02d},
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

    bitmap_data, bytes_per_char, num_chars = render_font(
        ttf_path, char_w, char_h, first_char, last_char)

    font_name = "jetbrains"
    generate_c_file(bitmap_data, char_w, char_h, first_char, last_char,
                     font_name, output_path)
