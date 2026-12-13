"""Render local prototype views in an isolated headless Chrome or Edge process.

manifest.json contains a list (or {"views": [...]}) of objects with name, page
and state. Optional query is an object or URL query string. Pages receive
?state=... and the extra query parameters.
"""
import argparse
import json
import math
import os
from pathlib import Path
import re
import subprocess
import tempfile
from urllib.parse import parse_qsl, urlencode

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
BROWSERS = (Path("C:/Program Files/Google/Chrome/Application/chrome.exe"),
            Path("C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"))
# PNG pixel dimensions, then device pixel ratio. Window size is in CSS pixels.
MATRIX = ((1280, 720, 1), (1366, 768, 1), (1920, 1080, 1), (2560, 1440, 1),
          (3440, 1440, 1), (1280, 1024, 1), (3840, 2160, 2))


def views(prototype):
    root = prototype.resolve()
    data = json.loads((root / "manifest.json").read_bytes())
    entries = data["views"] if isinstance(data, dict) else data
    if not isinstance(entries, list) or not entries:
        raise ValueError("manifest must list at least one view")
    seen = set()
    for view in entries:
        name = view["name"]
        if not re.fullmatch(r"[\w][\w .-]*", name) or name.casefold() in seen:
            raise ValueError(f"invalid or duplicate view name {name!r}")
        seen.add(name.casefold())
        page = (root / view["page"]).resolve()
        if not page.is_relative_to(root) or not page.is_file():
            raise ValueError(f"missing local prototype page {page}")
        query = view.get("query", {})
        if isinstance(query, str):
            query = parse_qsl(query.lstrip("?"), keep_blank_values=True)
        else:
            query = list(query.items())
        if any(key == "state" for key, _ in query):
            raise ValueError(f"{name}: specify state only in the state field")
        params = urlencode([("state", view["state"]), *query], doseq=True)
        yield view, page.as_uri() + "?" + params


def command(browser, profile, url, target, size):
    width, height, scale = size
    return [str(browser), "--headless=new", f"--screenshot={target}",
            f"--window-size={width // scale},{height // scale}",
            f"--force-device-scale-factor={scale}", "--hide-scrollbars",
            "--allow-file-access-from-files", "--disable-gpu",
            f"--user-data-dir={profile}", "--no-first-run", "--no-default-browser-check",
            "--disable-background-networking", "--virtual-time-budget=1500", url]


def capture(browser, url, target, size):
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="shot-", dir=build) as temp:
        frame = Path(temp) / "shot.png"
        args = command(browser, Path(temp) / "profile", url, frame, size)
        flags = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0
        with subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              creationflags=flags) as process:
            try:
                output = process.communicate(timeout=45)[0]
            except subprocess.TimeoutExpired:
                if process.poll() is None:
                    if os.name == "nt":
                        subprocess.run(["taskkill", "/PID", str(process.pid), "/T", "/F"],
                                       creationflags=flags, capture_output=True)
                    process.kill()
                raise
            if process.returncode or not frame.is_file():
                raise RuntimeError(f"{browser} exited {process.returncode} rendering {url}\n"
                                   + output.decode("mbcs" if os.name == "nt" else "utf-8", errors="replace"))
        with Image.open(frame) as im:
            if im.size != size[:2]:
                raise ValueError(f"{target.name}: expected {size[:2]}, got {im.size}")
            im.verify()
        target.write_bytes(frame.read_bytes())


def sheet(out, frames, name):
    columns = min(3, math.ceil(math.sqrt(len(frames))))
    width, height = 600, 390
    canvas = Image.new("RGB", (columns * width, math.ceil(len(frames) / columns) * height), "#222")
    draw = ImageDraw.Draw(canvas)
    font = ImageFont.load_default(size=17)
    for i, frame in enumerate(frames):
        x, y = (i % columns) * width, (i // columns) * height
        label = f"{frame['name']}  /  {frame['state']}  /  {name}"
        draw.text((x+10, y+8), label, fill="white", font=font)
        with Image.open(out / frame["file"]) as im:
            im.thumbnail((width-20, height-44), Image.Resampling.LANCZOS)
            canvas.paste(im, (x+(width-im.width)//2, y+34+(height-44-im.height)//2))
    filename = f"contact-{name}.png"
    canvas.save(out / filename)
    return filename


def render(prototype, out):
    browser = next((path for path in BROWSERS if path.is_file()), None)
    if not browser:
        raise FileNotFoundError(f"neither installed browser found: {BROWSERS}")
    entries = list(views(prototype))
    out.mkdir(parents=True, exist_ok=True)
    index = {"browser": browser.name, "shots": [], "sheets": []}
    for size in MATRIX:
        w, h, scale = size
        label = f"{w}x{h}@{scale}x"
        frames = []
        for view, url in entries:
            filename = f"{view['name']}-{label}.png"
            capture(browser, url, out / filename, size)
            frames.append({**view, "width": w, "height": h, "scale": scale,
                           "cssWidth": w//scale, "cssHeight": h//scale, "file": filename})
            print(filename, flush=True)
        index["shots"].extend(frames)
        index["sheets"].append(sheet(out, frames, label))
    (out / "index.json").write_text(json.dumps(index, indent=2), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prototype_dir", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    render(args.prototype_dir, args.out)
