import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import effects
import stops


class Effects(unittest.TestCase):
    def test_inventory(self):
        rows = effects.records({
            "cross_version_registry": {"effects": [
                dict(id="walk", execution_model="walk", intent=None,
                     kind=["rule", "stream"], dependencies="mode")]},
            "execution_model": {"effects": [
                dict(id="walk"), dict(id="rain", dependencies="weather")]}})
        source = """
void walk() {
    // effect: artifact walk
    if (roll()) {
        // effect: rule walk
        return;
    }
    say("// effect: artifact unknown");
    // effect: artifact rain
    draw();
}
"""
        entries = []
        list(stops.scan("test.cpp", source, None, entries))
        page = effects.render(entries, rows, "pin")
        self.assertIn("**rule** [`walk`]", page)
        self.assertIn("weather", page)
        with self.assertRaisesRegex(ValueError, "missing effect"):
            effects.render(entries[:-1], rows, "pin")
        with self.assertRaisesRegex(ValueError, "unknown"):
            effects.render(entries + [("x", 1, "f", "// effect: rule other")], rows, "pin")
        with self.assertRaisesRegex(ValueError, "stale"):
            effects.check(Path(__file__), effects.render(entries[1:], rows, "pin"))
        self.assertNotEqual(page, effects.render(entries[1:], rows, "pin"))


if __name__ == "__main__":
    unittest.main()
