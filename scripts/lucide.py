"""Draws Lucide SVGs (ISC license) as 1-bit bitmaps, for scripts/weather-icons.py and
scripts/app-icon.py.

The SVGs are drawn with macOS Quick Look (qlmanage), so this runs on a Mac, and it needs Pillow:
pip install pillow
"""

import subprocess
import tempfile
from pathlib import Path

from PIL import Image


def bitmap(svg, size, stroke=2):
    """Returns `svg` at `size` pixels as rows of (size + 7) / 8 bytes, first pixel in the highest
    bit, a set bit for black. `stroke` is the stroke width in Lucide's 24 unit grid."""
    with tempfile.TemporaryDirectory() as folder:
        copy = Path(folder) / Path(svg).name
        # Quick Look draws an SVG at its own size, so we raise Lucide's 24 to the size we render at.
        text = Path(svg).read_text().replace('stroke-width="2"', f'stroke-width="{stroke}"')
        copy.write_text(text.replace('width="24"', 'width="480"').replace('height="24"', 'height="480"'))
        subprocess.run(['qlmanage', '-t', '-s', '480', '-o', folder, str(copy)], check=True,
                       capture_output=True)
        image = Image.open(str(copy) + '.png').convert('L')
    image = image.resize((size, size), Image.Resampling.LANCZOS)
    out = []
    for y in range(size):
        for x in range(0, size, 8):
            value = 0
            for bit in range(8):
                if x + bit < size and image.getpixel((x + bit, y)) < 128:
                    value |= 0x80 >> bit
            out.append(value)
    return out
