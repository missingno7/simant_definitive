"""Headless application against replay and the independently captured DOS observations."""
import filecmp
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "oracle"))
from compare import compare


def main(app, replay):
    os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                      SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    app, replay = Path(app).resolve(), Path(replay).resolve()
    default = ROOT.parent / "simant_recon/build/current/handoff/scenarios-v2"
    captures = Path(os.environ.get("SIMANT_SCENARIOS", default))
    if not os.environ.get("SIMANT_ASSETS"):
        return 77
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as temp:
        path = Path(temp)
        script = path / "passes.json"
        script.write_text(json.dumps([{"command": "pause", "after_pass": 0},
                                      {"command": "pause", "after_pass": 2}]))
        frame, stream_path = path / "screen.ppm", path / "passes.jsonl"
        subprocess.run([app, "--assets", os.environ["SIMANT_ASSETS"], "--seeds", "12345,305419896",
                        "--script", script, "--frames", "4", "--dump-frame", frame,
                        "--snapshot", stream_path], check=True)
        if len(stream_path.read_bytes().splitlines()) != 2:
            raise ValueError("two idle passes and two steps expected")
        kind, dimensions, depth, pixels = frame.read_bytes().split(b"\n", 3)
        w, h = map(int, dimensions.split())
        if kind != b"P6" or depth != b"255" or len(pixels) != w*h*3 or len(set(pixels)) < 4:
            raise ValueError("invalid or empty frame")
        muted = path / "muted.jsonl"
        subprocess.run([app, "--no-audio", "--script", script, "--frames", "4",
                        "--snapshot", muted], check=True)
        if not filecmp.cmp(stream_path, muted, shallow=False):
            raise ValueError("--no-audio changed the scripted game")
        if not captures.is_dir():
            return 77
        for name in ("quick-normal", "quick-changes"):
            scenario = captures / name / "scenario.json"
            steps = json.loads(scenario.read_bytes())["steps"]
            baseline = path / "baseline.jsonl"
            with baseline.open("wb") as stream:
                subprocess.run([replay, scenario], stdout=stream, check=True)
            for cadence in ("1", "0,0,5,0,2"):
                actual = path / f"app-{cadence}.jsonl"
                subprocess.run([app, "--script", scenario, "--cadence", cadence,
                                "--snapshot", actual], check=True)
                with (scenario.parent / "snapshots.jsonl").open("rb") as ref, actual.open("rb") as out:
                    count = compare(ref, out, steps)
                if not filecmp.cmp(baseline, actual, shallow=False):
                    raise ValueError(f"{name} cadence {cadence}: bytes differ from replay")
                print(f"{name} cadence {cadence}: {count} identical steps vs replay and DOS", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
