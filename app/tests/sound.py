"""Capture the Silly control and compare the spider balloon to the DOS art sheet.

Run python tools/art_catalogue.py and build the app in build/check first.
"""
from pathlib import Path
import os
import sys
import subprocess
from PIL import Image, ImageChops

root = Path(__file__).resolve().parents[2]
out = root / "build/frontend/sound"
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
exe = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / "build/check/app/simant.exe"
art = Image.open(root / "build/catalogue/items/SHARED-4-1210-0.png")
for width, height, dpi in [(1280, 720, 100), (1920, 1080, 100), (3840, 2160, 200)]:
    script = out / f"{width}.txt"
    script.write_text(f"""display {width} {height} {dpi} en
click quick
click user7
click spider
wait 55
shot build/frontend/sound/{width}.png
click user7
shot build/frontend/sound/{width}-off.png
""", encoding="ascii")
    subprocess.run([exe, "--script", script], cwd=root, env=env, check=True)
    on = Image.open(out / f"{width}.png").convert("RGB")
    off = Image.open(out / f"{width}-off.png").convert("RGB")
    # Ignore ribbon selection and focus. Locate the shape by its visible
    # differences and compare every pixel, including the transparent margin.
    top = height // 3
    area = ImageChops.difference(on, off).crop((0, top, width, height)).getbbox()
    if not area:
        raise AssertionError(f"{width}: missing balloon")
    x, y, right, bottom = area
    scale, remainder = divmod(right - x, art.width - 2)
    if remainder or not scale:
        raise AssertionError(f"{width}: non-integral balloon scale")
    x -= scale
    y += top - 4 * scale
    for j in range(art.height * scale):
        for i in range(art.width * scale):
            pos = x + i, y + j
            pixel = art.getpixel((i // scale, j // scale))
            expected = pixel[:3] if pixel[3] else off.getpixel(pos)
            if on.getpixel(pos) != expected:
                raise AssertionError(f"{width}: unexpected pixel at {pos}")
    print(f"{width}x{height}: SHARED 4/1210.0 at {x},{y}, {scale}x, exact")
