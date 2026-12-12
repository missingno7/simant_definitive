"""Small real export plus a browser-free screenshot matrix and contact sheet check."""
import itertools
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import design_kit as kit
import shots

BUILD = ROOT / "build/check"


def read(path):
    return json.loads(path.read_bytes())


class DesignKit(unittest.TestCase):
    def test_matrix(self):
        sizes = [(1280, 720), (1366, 768), (1920, 1080), (2560, 1440),
                 (3440, 1440), (1280, 1024), (3840, 2160)]
        self.assertEqual([s[:2] for s in shots.MATRIX], sizes)
        with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
            root = Path(tmp).resolve()
            page = root / "a page.html"
            page.touch()
            view = dict(name="test", page=page.name, state="test-state", query={"v": "a&b"})
            (root / "manifest.json").write_text(json.dumps({"views": [view]}), encoding="utf-8")

            def fake(browser, url, target, size):
                args = shots.command(browser, root, url, target, size)
                self.assertEqual(url, page.as_uri() + "?state=test-state&v=a%26b")
                self.assertEqual(args[-1], url)
                w, h, scale = size
                self.assertEqual(scale, 2 if w == 3840 else 1)
                for flag in ("--headless=new", "--hide-scrollbars", "--allow-file-access-from-files",
                             "--disable-gpu", f"--screenshot={target}", f"--user-data-dir={root}",
                             f"--force-device-scale-factor={scale}", f"--window-size={w//scale},{h//scale}"):
                    self.assertIn(flag, args)
                Image.new("RGB", (w, h), "green").save(target)

            out = root / "shots"
            with patch.object(shots, "BROWSERS", (page,)), patch.object(shots, "capture", fake):
                shots.render(root, out)
            index = read(out / "index.json")
            self.assertEqual(len(index["sheets"]), 7)
            self.assertEqual(len(index["shots"]), 7)
            for name in index["sheets"]:
                with Image.open(out / name) as im:
                    self.assertGreater(len(im.getcolors(1000)), 2)  # includes the label

    def test_real_states(self):
        if not (kit.stops.handoff() / "manifest.json").is_file() or not (
                os.environ.get("SIMANT_ASSETS") or (kit.stops.reconstruction() / "assets").is_dir()):
            self.skipTest("requires original resources and pinned package")
        states = {name: kit.STATES[name] for name in (
            "quick-early", "fight", "flood", "starvation", "house-fight", "alarm", "red-victory")}
        kit.DEFAULT.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=kit.DEFAULT) as tmp:
            root = Path(tmp)
            kit.build_kit(root, kit.executable(BUILD), states)
            self.assertIn("SimAntKit", (root / "kit.js").read_text(encoding="utf-8"))
            for path in root.rglob("*.json"):
                script = path.with_suffix(".js").read_text(encoding="utf-8")
                self.assertEqual(json.loads(script.split(" = ", 1)[1].rstrip(";\n")), read(path))
            art = read(root / "art/index.json")
            self.assertTrue(any(a.get("roles") for a in art))
            self.assertTrue(all((root / a["path"]).is_file() for a in art))
            texts = read(root / "content.json")
            for key in ("tutorial", "cards", "glossary", "help", "messages", "warnings",
                        "ratings", "endGame", "credits", "names"):
                self.assertTrue(texts[key])
            self.assertTrue(all((root / p).is_file() for p in texts["help"]["pictures"].values()))
            if texts["bitmapText"]:
                self.assertTrue(texts["help"]["text"])
            commands = read(root / "commands.json")
            ids = {cmd["id"] for group in commands.values() for cmd in group}
            self.assertEqual(ids, {c["id"] for c in kit.Package().export("commands")["commands"]})
            for name, (scenario, step) in states.items():
                directory = root / "states" / name
                state = read(directory / "state.json")
                self.assertEqual(set(state["available"]), ids)
                self.assertTrue(all(type(v) is bool for v in state["available"].values()))
                if name in ("quick-early", "fight"):
                    self.assertEqual(state["available"]["experiment.add_ant"], name == "fight")
                self.assertEqual(len(state["history"]["series"]), 10)
                self.assertTrue(all(s["label"] and len(s["values"]) == 64
                                    for s in state["history"]["series"]))
                self.assertEqual(len(state["yard"]["patches"]), 192)
                self.assertGreater(len(state["inspection"]), 2)
                # Compare independent captured simulation data only. The kit
                # also includes the ensuing presentation pass.
                capture = kit.stops.handoff() / "scenarios-v2" / scenario / "snapshots.jsonl"
                with capture.open("rb") as stream:
                    original = json.loads(next(itertools.islice(stream, step-1, step)))
                self.assertEqual(state["ants"], original["ants"])
                self.assertEqual(state["player"]["health"], original["player"]["health"])
                scents = read(directory / "scents.json")
                for key, grid in original["world"]["pheromones"]["surface"].items():
                    self.assertEqual(scents[key], grid)
                if name == "flood":
                    self.assertTrue(any(a and a["y"] >= state["world"]["water_table"]
                                        for a in state["ants"]["black_nest"]))
                elif name == "starvation":
                    self.assertEqual(state["colonies"]["black"]["health"], 0)
                elif name == "house-fight":
                    ants = [a for a in state["ants"]["surface"] if a]
                    self.assertGreater(len(ants), 100)
                    self.assertTrue(any(a["mode"] == 10 for a in ants))
                elif name == "alarm":
                    self.assertTrue(any(max(col) for col in scents["alarm"]))
                elif name == "red-victory":
                    schedule = read(capture.with_name("schedule.json"))
                    self.assertEqual(schedule["commands"][-1]["pass"], step + 1)
                    self.assertFalse(schedule["commands"][-1]["outcome"]["black_won"])
                for plane in kit.PLANES:
                    path = directory / ("world-" + plane)
                    with (Image.open(str(path)+".png") as world,
                          Image.open(str(path)+"-ground.png") as ground,
                          Image.open(str(path)+"-actors.png") as actors):
                        self.assertEqual(world.size, (2048 if plane == "surface" else 1024, 1024))
                        self.assertEqual(actors.getextrema()[3][0], 0)
                        diff = ImageChops.difference(Image.alpha_composite(ground, actors), world)
                        self.assertIsNone(diff.getbbox(alpha_only=False))
                for kind in ("yard", "house"):
                    with Image.open(directory / (kind+".png")) as im:
                        self.assertIsNotNone(im.getbbox())


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        BUILD = Path(sys.argv.pop(1)).resolve()
    unittest.main()
