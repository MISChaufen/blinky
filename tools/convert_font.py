#!/usr/bin/env python3
"""Converts a pixel font (TTF whose outlines lie on a grid) into a BlinkyLeds font header.

  tools/convert_font.py jersey-10-latin-400-normal.ttf 75 FONT_40C3 > glyphs.txt

Arguments: font file, size of one pixel in font units, name of the font. Needs fontTools.
Prints the table for src/Font40C3.h; fails if the font does not fit the grid exactly.
"""
import sys

from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.ttLib import TTFont

CHARS = [chr(c) for c in range(32, 127)] + list("ÄÖÜäöüß")   # order of nextGlyph()


def edges(glyph_set, name):
    """All vertical outline edges as (x, y from, y to)."""
    pen = DecomposingRecordingPen(glyph_set)
    glyph_set[name].draw(pen)
    result, start, last = [], None, None
    for op, args in pen.value:
        if op == "moveTo":
            start = last = args[0]
            continue
        if op not in ("lineTo", "closePath"):
            raise SystemExit(f"{name}: has curves, not a pixel font")
        point = args[0] if op == "lineTo" else start
        if point[0] != last[0] and point[1] != last[1]:
            raise SystemExit(f"{name}: has diagonal lines, not a pixel font")
        if point[0] == last[0] and point[1] != last[1]:
            result.append((point[0], last[1], point[1]))
        last = point
    return result


def on_grid(value, unit):
    if value % unit:
        raise SystemExit(f"{value} is not on the {unit} unit grid")
    return value // unit


def main():
    path, unit, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    font = TTFont(path)
    glyph_set, cmap = font.getGlyphSet(), font.getBestCmap()
    pixels, widths = {}, {}
    for char in CHARS:
        glyph = cmap[ord(char)]
        lines = [tuple(on_grid(v, unit) for v in edge) for edge in edges(glyph_set, glyph)]
        widths[char] = on_grid(glyph_set[glyph].width, unit)
        lit = set()
        for y in range(-32, 32):
            for x in range(widths[char]):
                # Nonzero winding number of the pixel center
                winding = sum((1 if b > a else -1) for ex, a, b in lines if ex <= x and min(a, b) <= y < max(a, b))
                if winding:
                    lit.add((x, y))
        if any(ex < 0 or ex > widths[char] for ex, _, _ in lines):
            raise SystemExit(f"{char}: reaches outside its width")
        pixels[char] = lit

    everything = [y for lit in pixels.values() for _, y in lit]
    top, bottom = max(everything), min(everything)
    cap_top = max(y for _, y in pixels["H"])
    if top - bottom >= 16:
        raise SystemExit("more than 16 rows")
    print(f"// capTop {top - cap_top}, capHeight {cap_top + 1}, rows {top - bottom + 1}", file=sys.stderr)
    print(f"constexpr Glyph {name}_GLYPHS[] = {{")
    for char in CHARS:
        columns = [sum(1 << (top - y) for px, y in pixels[char] if px == x) for x in range(widths[char])]
        shown = {" ": "space", "\\": "backslash"}.get(char, char)
        print(f"  {{{len(columns)}, {{{','.join(f'0x{c:04X}' for c in columns)}}}}}, // {shown}")
    print("};")


main()
