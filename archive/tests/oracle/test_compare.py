"""Mutation controls for the scenario comparator, with no capture dependency."""
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "oracle"))
from compare import compare, main


def stream(*values, pretty=False):
    data = io.BytesIO()
    for step, value in enumerate(values, 1):
        row = dict(phase="after_step", tick=step, clocks=dict(software_tick=10 + step),
                   ants=dict(surface=[None, dict(mode=value)]))
        data.write(json.dumps(row, sort_keys=pretty).encode() + b"\n")
    data.seek(0)
    return data


class TestComparison(unittest.TestCase):
    def test_missing_listed_case(self):
        with tempfile.TemporaryDirectory(dir=Path.cwd()) as tmp:
            root = Path(tmp)
            cases = {"available": {"steps": 1}, "absent": {"steps": 1}}
            (root / "results.json").write_text(json.dumps({"cases": cases}))
            (root / "available").mkdir()

            def replay(_, directory):
                if not directory.is_dir():
                    raise FileNotFoundError(directory)
                return 1

            with patch.object(sys, "argv", ["compare.py", "replay", "--captures", tmp]), \
                    patch("compare.run", replay), patch("sys.stdout", io.StringIO()), \
                    patch("sys.stderr", io.StringIO()) as errors:
                self.assertEqual(main(), 1)
                self.assertIn("absent", errors.getvalue())

    def test_formatting(self):
        self.assertEqual(compare(stream(1), stream(1, pretty=True), 1), 1)

    def test_first_difference(self):
        with self.assertRaisesRegex(ValueError, r"step 2 phase after_step T=12 "
                                    r"\$\.ants\.surface\[1\]\.mode expected 1, actual true"):
            compare(stream(0, 1, 2), stream(0, True, 3), 3)

    def test_lengths(self):
        with self.assertRaisesRegex(ValueError, "step 2.*actual <missing>"):
            compare(stream(1, 2), stream(1), 2)
        with self.assertRaisesRegex(ValueError, "step 2.*expected <missing>"):
            compare(stream(1), stream(1, 2), 1)
        with self.assertRaisesRegex(ValueError, "expected 2 steps, compared 1"):
            compare(stream(1), stream(1), 2)

    def test_missing_clock(self):
        broken = json.loads(stream(1).read())
        del broken["clocks"]["software_tick"]
        with self.assertRaisesRegex(ValueError, r"T=11 \$\.clocks\.software_tick expected 11, actual <missing>"):
            compare(stream(1), [json.dumps(broken).encode()], 1)


if __name__ == "__main__":
    unittest.main()
