"""Run after tools/check.py and tools/art_catalogue.py, with SIMANT_ASSETS set."""
from pathlib import Path
import os
import subprocess
import sys
import uuid

from PIL import Image

root = Path(__file__).resolve().parents[2]
os.chdir(root)
exe = Path(sys.argv[1] if len(sys.argv) > 1 else "build/check/app/simant.exe").resolve()
out = Path("build/frontend/property")
out.mkdir(parents=True, exist_ok=True)
env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy",
           SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software")


def replay(width, height, scale):
    name = f"{width}x{height}"
    script = out / f"{name}.txt"
    commands = [f"display {width} {height} {scale} en", "click quick", "key Ctrl+Y", "click max1"]
    save = "PROPERTY" + uuid.uuid4().hex[:8].upper()
    path = exe.parent / "Saves" / (save + ".ant")
    if path.exists():
        raise FileExistsError(path)
    typed = ["key " + c for c in save]

    def shot(label):
        commands.append(f"shot {out.as_posix()}/{name}-{label}.png")

    def views(prefix):
        for key, label in zip("Y567", ("yard", "house", "strategic", "graphic")):
            commands.append("key Ctrl+" + key)
            shot(prefix + label)

    commands += ["step 61", "key Ctrl+5"]
    shot("indoor")
    commands += ["key Ctrl+Y", "step 134"]
    for step in range(196, 207):
        commands.append("step 1")
        if width == 1280 or step in (196, 202):
            shot(str(step))
    views("")
    commands += ["key Ctrl+S", *typed, "click accept", "click ok", "key Ctrl+Y"]
    for step in range(207, 210):
        commands.append("step 1")
        if width == 1280:
            shot(str(step))
    commands.append("step 27")
    shot("run")
    commands += ["key Ctrl+L", "click no", *typed, "click accept"]
    views("restored-")
    commands += ["key Shift+0", "key Ctrl+Y", "step 168"]
    shot("mowing")
    commands += ["step 27"]
    shot("return")
    script.write_text("\n".join(commands) + "\n", encoding="ascii")
    try:
        subprocess.run([exe, "--script", script], env=env, check=True)
    finally:
        path.unlink(missing_ok=True)

    for label in ("yard", "house", "strategic", "graphic"):
        with Image.open(out / f"{name}-{label}.png") as before, \
             Image.open(out / f"{name}-restored-{label}.png") as after:
            assert before.size == after.size == (width, height)
            # Ignore the surrounding desktop and transient prompt text.
            left, top, k = origins[width]
            area = left, top, left + 512*k, top + 226*k
            assert before.crop(area).tobytes() == after.crop(area).tobytes(), (name, label)


def sprite(label, picture, x, y, *, above=False):
    """Match every opaque catalogue pixel at the original motion offset."""
    file = f"HCEGANT-2-{picture}" if isinstance(picture, int) else picture
    with Image.open(out / f"1280x720-{label}.png") as frame, \
         Image.open(f"build/catalogue/items/{file}.png") as art:
        left, top, k = origins[1280]
        if above:
            y -= art.height
        for j in range(art.height):
            for i in range(art.width):
                pixel = art.getpixel((i, j))
                if pixel[3]:
                    p = left + k*(x+i), top + k*(y+j)
                    # Catalogue expands the six-bit DAC with v*255//63.
                    # Renderer uses the raw HCEGANT 15/0 bytes directly.
                    raw = tuple(c | 3 if c else 0 for c in pixel[:3])
                    assert frame.getpixel(p)[:3] == raw, (label, picture, p)


# Offscreen layout from Game::resize / child, centred 512 x (226 + 29).
origins = {1280: (128, 204, 2), 1920: (192, 257, 3), 3840: (384, 512, 6)}
for display in [(1280, 720, 100), (1920, 1080, 100), (3840, 2160, 200)]:
    replay(*display)

# Deterministic Quick route. Indoor pose, node 20 door and outdoor gait.
# DrawSimKid, DrawSimCat, DrawDog, DrawMower in ANTEDIT_MODULE A4BC.
sprite("indoor", 8200, 45, 166)
sprite("indoor", "SHARED-4-1200-21", 49, 166, above=True)
sprite("indoor", 8600, 151, 160)
for step in range(196, 199):
    sprite(step, 8900 + step - 196, 172, 73)
for n, dy in enumerate((0, -16, -23, -24, -22, -18, -10, -10, -4, -2)):
    sprite(196+n, 1320+n, 344+2*n, 25+dy)
for n, (phase, dx, dy) in enumerate(((4, 3, 2), (5, 0, 3), (4, 3, 2), (3, 0, 3))):
    sprite(202+n, 8000+phase, 182+6*n+dx, 104+dy)
for n, (phase, dx, dy) in enumerate(((7, 2, 0), (8, 2, 0), (7, 2, 0), (6, 2, 2))):
    sprite(206+n, 8500+phase, 304-3*n+dx, 48+3*n+dy)
sprite("run", 8601, 231, 130)
sprite("yard", 8800, 98, 181)
sprite("mowing", 8104, 188, 190)
sprite("mowing", 8801, 202, 205)
sprite("return", 8109, 307, 187)
sprite("return", 8802, 292, 201)
sprite("return", "SHARED-4-1200-4", 311, 186, above=True)
print("Property captures and original-art comparisons passed")
