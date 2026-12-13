"""Write headless PNGs for review. Set SIMANT_ASSETS or pass --assets DIR."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "build/check/app" / ("simant.exe" if os.name == "nt" else "simant")


def png(ppm):
    kind, dimensions, depth, pixels = ppm.split(b"\n", 3)
    w, h = map(int, dimensions.split())
    stride = 3 * w
    if kind != b"P6" or depth != b"255" or len(pixels) != stride*h or not pixels:
        raise ValueError("invalid application frame")

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    rows = b"".join(b"\0" + pixels[i:i+stride] for i in range(0, len(pixels), stride))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--app", type=Path, default=APP)
    parser.add_argument("--assets", default=os.environ.get("SIMANT_ASSETS"))
    args = parser.parse_args()
    if not args.assets:
        parser.error("set SIMANT_ASSETS or supply --assets DIR")
    args.directory.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_VIDEODRIVER="dummy",
               SDL_AUDIO_DRIVER="dummy", SDL_AUDIODRIVER="dummy")
    with tempfile.TemporaryDirectory(dir=args.directory) as tmp:
        script, frame = Path(tmp) / "script.json", Path(tmp) / "frame.ppm"

        def capture(name, game="quick", commands=(), *, panel=False, steps=200):
            cmd = [args.app.resolve(), "--assets", args.assets, "--no-audio", "--frames", "1",
                   "--cadence", str(steps), "--dump-frame", frame]
            if game:
                rows = [dict(command="new_game", game=game, after_pass=0), *commands]
                script.write_text(json.dumps(rows), encoding="utf-8")
                cmd.extend(["--script", script])
            if panel:
                cmd.extend(["--dump-panel", name])
            subprocess.run(cmd, check=True, env=env, stdout=subprocess.DEVNULL)
            target = args.directory / (name + ".png")
            target.write_bytes(png(frame.read_bytes()))
            frame.unlink()
            print(target, flush=True)

        capture("chooser", None)
        surface = dict(command="plane", plane="surface", after_pass=199)
        for game in ("tutorial", "quick", "full", "experimental"):
            for plane in ("surface", "black_nest", "red_nest"):
                capture(f"{game}-{plane}", game, [dict(surface, plane=plane)])
        for mode in ("yard", "house", "strategic", "graphic"):
            capture(mode, "full", [dict(command="open", window="yard", mode=mode, after_pass=199)])
        for view in ("map", "behavior", "caste"):
            capture(view, "quick", [surface, dict(command="open", window=view, after_pass=199)])
        for page in ("menu", "windows", "speed", "more", "options", "views", "scents", "cheats", "context", "about", "credits",
                     "decision", "overwrite", "save", "load", "message", "score", "population",
                     "minimap", "history", "info", "popup", "help-player", "help-edit", "help-map",
                     "help-behavior", "help-caste", "help-yard", "help-history", "help-info"):
            capture(page, "quick", [surface], panel=True)
        for page in ("tools", "inspect"):
            capture(page, "experimental", [surface], panel=True)
        capture("history-late", "quick", panel=True, steps=600)
        capture("picture", "tutorial", panel=True, steps=24)
        capture("end", "quick", [dict(command="kill_black_colony", after_pass=0)], panel=True)


if __name__ == "__main__":
    main()
