#!/usr/bin/env python3
"""Renders the playlist of sketch 08 to docs/preview.gif and the fonts to docs/fonts.png.

Needs g++, ffmpeg and Pillow."""
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
SKETCH = ROOT / "08_D1Mini_1GPIO"
LIB = ROOT / "libraries/BlinkyLeds/src"
TARGET = ROOT / "docs/preview.gif"
DOT = 6       # size of an LED in the image
BORDER = 8
OFF = 26      # gray level of LEDs that are off

with tempfile.TemporaryDirectory() as tmp:
    exe = f"{tmp}/preview"
    subprocess.run(["g++", "-std=c++20", "-O2", f"-I{LIB}", f"-I{SKETCH}", ROOT / "tools/preview.cpp",
                    SKETCH / "show.cpp", LIB / "LedMatrix.cpp", LIB / "Drawing.cpp", "-o", exe], check=True)
    run = subprocess.run([exe], capture_output=True, check=True)
    fonts = subprocess.run([exe, "fonts"], capture_output=True, check=True).stdout
width, height, frame_ms = map(int, run.stderr.split())
size = (width * DOT, height * DOT)

circle = Image.new("L", (DOT * 4, DOT * 4))
ImageDraw.Draw(circle).ellipse((2, 2, DOT * 4 - 3, DOT * 4 - 3), fill=255)
circle = circle.resize((DOT, DOT), Image.LANCZOS)
mask = Image.new("L", size)
for y in range(height):
    for x in range(width):
        mask.paste(circle, (x * DOT, y * DOT))
mask = mask.convert("RGB")

full = (size[0] + 2 * BORDER, size[1] + 2 * BORDER)
frame_bytes = width * height * 3


def render(data):
    """One picture of the wall per frame in data."""
    for start in range(0, len(data), frame_bytes):
        leds = Image.frombytes("RGB", (width, height), data[start:start + frame_bytes])
        leds = leds.point(lambda v: max(v, OFF)).resize(size, Image.NEAREST)
        frame = Image.new("RGB", full)
        frame.paste(ImageChops.multiply(leds, mask), (BORDER, BORDER))
        yield frame


pictures = list(render(fonts))
sheet = Image.new("RGB", (full[0], full[1] * len(pictures)))
for i, picture in enumerate(pictures):
    sheet.paste(picture, (0, i * full[1]))
sheet.quantize(64).save(ROOT / "docs/fonts.png", optimize=True)

ffmpeg = subprocess.Popen(
    ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{full[0]}x{full[1]}",
     "-framerate", f"1000/{frame_ms}", "-i", "-", "-vf",
     "split[a][b];[a]palettegen=max_colors=128[p];[b][p]paletteuse=dither=none:diff_mode=rectangle", TARGET],
    stdin=subprocess.PIPE)
for frame in render(run.stdout):
    ffmpeg.stdin.write(frame.tobytes())
ffmpeg.stdin.close()
if ffmpeg.wait():
    raise SystemExit("ffmpeg failed")
print(f"{TARGET}: {len(run.stdout) // frame_bytes} frames, {TARGET.stat().st_size / 1e6:.1f} MB")
