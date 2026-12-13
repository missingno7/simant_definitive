"""Headless application against replay and the independently captured DOS observations."""
import filecmp
from concurrent.futures import ThreadPoolExecutor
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
        help_text = subprocess.check_output([app, "--help"], text=True)
        for option in ("assets", "saves", "script", "seeds", "frames", "cadence", "snapshot",
                       "dump-frame", "dump-audio", "no-audio"):
            if f"--{option}" not in help_text:
                raise ValueError(f"--help missing {option}")

        def play(rows, passes):
            script.write_text(json.dumps(rows))
            output = subprocess.check_output(
                [app, "--script", script, "--saves", path, "--frames", "1",
                 "--cadence", str(passes), "--snapshot", stream_path], text=True)
            steps = [json.loads(row) for row in stream_path.read_bytes().splitlines()]
            return output, steps

        for index, name in enumerate(("tutorial", "quick", "full", "experimental")):
            output, steps = play([{"command": "new_game", "game": name, "after_pass": 0}], 50)
            if (len(steps) != 50 or steps[-1]["game"]["type"] != index or
                    f"chooser {index}" not in output):
                raise ValueError(f"{name} did not reach step 50 from the chooser")
            if name == "tutorial" and not all(f"strings {text} ticks 270" in output
                                              for text in (11000, 11002, 11004)):
                raise ValueError("missing first tutorial lessons")

        quick = {"command": "new_game", "game": "quick", "after_pass": 0}
        for won, commands in enumerate((
            [{"command": "kill_black_colony", "after_pass": 0}],
            [{"command": "speed", "speed": "ultra", "after_pass": 0},
             {"command": "request_food", "x": 36, "y": 9, "after_pass": 1},
             {"command": "plane", "plane": "red_nest", "after_pass": 10},
             {"command": "attack", "x": 41, "y": 11, "after_pass": 11}])):
            output, steps = play([quick, *commands], 210)
            if (f"end {won} score " not in output or output.count("chooser 1") != 2 or
                    len(steps) != 210 or not 0 < steps[-1]["clocks"]["game_time"] < 210):
                raise ValueError(f"Quick Game did not restart after end result {won}: {output}")

        load = {"command": "load", "path": "B.ANT", "after_pass": 0}
        _, played = play([quick, {"command": "save", "path": "B.ANT", "after_pass": 30},
                          dict(load, after_pass=50), {"command": "pause", "after_pass": 51}], 55)
        _, resumed = play([load, {"command": "pause", "after_pass": 1}], 5)
        for steps in (played, resumed):
            if [s["clocks"]["game_time"] for s in steps[-4:]] != [31, 32, 33, 34]:
                raise ValueError("disk load did not resume from the saved game")
        if not captures.is_dir():
            return 77
        cases = json.loads((captures / "results.json").read_bytes())["cases"]
        if len(cases) != 83:
            raise ValueError(f"expected 83 pinned cases, got {len(cases)}")

        def check_case(name):
            scenario = captures / name / "scenario.json"
            recipe = json.loads(scenario.read_bytes())
            steps = recipe["steps"]
            result = None
            if recipe["commands"][-1].get("on_game_over"):
                choice = json.loads((scenario.parent / "schedule.json").read_bytes())["commands"][-1]
                result = f'end {int(choice["outcome"]["black_won"])} score '
                if "victory" in choice:
                    result += str(choice["victory"]["score"]) + "\n"
            if steps != cases[name]["steps"]:
                raise ValueError(f"{name} step count differs from package")
            baseline = path / f"{name}-baseline.jsonl"
            with baseline.open("wb") as stream:
                subprocess.run([replay, scenario], stdout=stream, check=True)
            for cadence in ("1", "0,0,5,0,2"):
                actual = path / f"{name}-{cadence}.jsonl"
                output = subprocess.check_output([app, "--script", scenario, "--cadence", cadence,
                                                  "--snapshot", actual], text=True)
                if result and (result not in output or not output.rstrip().endswith("chooser 1")):
                    raise ValueError(f"{name} missed expected result {result.strip()} or next choice")
                with (scenario.parent / "snapshots.jsonl").open("rb") as ref, actual.open("rb") as out:
                    count = compare(ref, out, steps)
                if not filecmp.cmp(baseline, actual, shallow=False):
                    raise ValueError(f"{name} cadence {cadence}: bytes differ from replay")
                subprocess.run([app, "--no-audio", "--script", scenario, "--cadence", cadence,
                                "--snapshot", actual], check=True, stdout=subprocess.PIPE)
                if not filecmp.cmp(baseline, actual, shallow=False):
                    raise ValueError(f"{name} cadence {cadence}: --no-audio differs from replay")
                print(f"{name} cadence {cadence}: {count} identical steps vs replay and DOS, audio on/off",
                      flush=True)
                actual.unlink()
            baseline.unlink()

        with ThreadPoolExecutor(max_workers=4) as pool:
            list(pool.map(check_case, cases))
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
