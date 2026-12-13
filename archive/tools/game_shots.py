"""Capture the native play screen without loading SDL or opening a window."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
MODES = ("quick", "full", "tutorial", "experimental")
MOVE = ("queen", "death", "decision", "relocation")
PROPERTY = ("yard", "house", "strategic", "colonies")
PAGES = ("victory", "defeat", "menu", "colony", "history", "log", "guide", "help", "saves")
TRIP = ("forage", "folded", "scent", "danger", "raid", "busy", "home")
SIZES = ((1280, 720), (1920, 1080), (2560, 1440), (3440, 1440), (3840, 2160))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/check")
    parser.add_argument("--assets", type=Path, default=os.environ.get("SIMANT_ASSETS", "D:/Prog/simant_recon/assets"))
    parser.add_argument("--seed", type=int, default=12345)
    parser.add_argument("--passes", type=int, help="override Quick's 1580 passes and other modes' 48")
    parser.add_argument("--mode", choices=MODES)
    parser.add_argument("--view", choices=MOVE + ("lessons", "focus", "hover") + PROPERTY + PAGES + TRIP + ("experiment",), help="one review view")
    parser.add_argument("--layout", action="store_true", help="check all shot layouts without rendering")
    args = parser.parse_args()
    if args.view:
        if args.view in MOVE and args.seed != 12345:
            parser.error("The relocation script uses the default seed")
        if args.view in PROPERTY + MOVE:
            args.mode = "full"
        elif args.view == "lessons":
            args.mode = "tutorial"
        else:
            args.mode = "experimental" if args.view == "experiment" else "quick"
        if args.view in TRIP and (args.seed != 12345 or args.passes not in (None, 1580)):
            parser.error("The expedition uses the default seed and passes")
    if args.passes is not None and args.passes < 1:
        parser.error("--passes must be positive")
    if not 1 <= args.seed <= 65535:
        parser.error("--seed must be 1..65535")
    if args.layout and not args.assets.is_dir() and "SIMANT_ASSETS" not in os.environ:
        raise SystemExit(77)
    exe = args.build_dir / "game" / ("game_shots.exe" if os.name == "nt" else "game_shots")
    if not exe.is_file():
        parser.error(f"Missing {exe}, build the game_shots target first")
    out = ROOT / "build/game-shots"
    out.mkdir(exist_ok=True, parents=True)
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        for mode in ([args.mode] if args.mode else MODES):
            passes = args.passes or (1580 if mode == "quick" else 48)
            command = [exe, args.assets, tmp, mode, str(args.seed), str(passes)]
            if args.layout:
                subprocess.run(command + ["--layout"], env=env, check=True)
                continue
            subprocess.run(command + ([args.view] if args.view else []), env=env, check=True)
            views = [mode]
            if mode == "full":
                views.extend(PROPERTY)
                if args.seed == 12345:
                    views.extend(MOVE)
            if mode == "tutorial":
                views.append("lessons")
            if mode == "experimental":
                views.append("experiment")
            if mode == "quick":
                views.extend(PAGES)
                if args.seed == 12345 and passes == 1580:
                    views.extend(TRIP)
            if args.view:
                views = [args.view]
            for name, w, h in ((v, w, h) for v in views for w, h in SIZES):
                path = Path(tmp) / f"{name}-{w}x{h}.rgba"
                image = Image.frombytes("RGBA", (w, h), path.read_bytes())
                image.save(out / (path.stem + ".png"))
                path.unlink()
    print(out)


if __name__ == "__main__":
    main()
