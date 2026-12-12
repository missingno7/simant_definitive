"""Regression cases for tools/stops.py. No private handoff required."""
import json
from hashlib import sha256
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import stops


class Stops(unittest.TestCase):
    def sites(self, source):
        return list(stops.scan("sample.cpp", source, {"example.id"}))

    def test_scopes_and_messages(self):
        sites = self.sites('''// throw Fault("comment");
void Example::run(
    int x) const {
    auto ignored = R"(throw Fault("string"); })";
    auto work = [&] {
        // stop: excluded example.id
        if (x) throw Fault("bad " +
                           std::to_string(x));
    };
    /* throw Fault("also ignored"); */
    // stop: invalid
    detail::fault("index");
}''')
        self.assertEqual(sites, [
            ("excluded", "sample.cpp", 7, "Example::run::work", '"bad " + std::to_string(x)', "example.id"),
            ("invalid", "sample.cpp", 12, "Example::run", '"index"', ""),
        ])

    def test_factories_and_constructions(self):
        for body in ('return Fault{"bad"};', 'return Fault("bad");', 'return {"bad"};',
                     'return make_error();', 'Fault error("bad");', 'Fault error{"bad"};'):
            with self.subTest(body=body):
                self.assertEqual(len(self.sites('Fault f() {\n// stop: invalid\n' + body + '\n}')), 1)
                with self.assertRaisesRegex(ValueError, "missing // stop"):
                    self.sites('Fault f() {\n' + body + '\n}')

    def test_tags_are_local_and_consumed_once(self):
        for body in ('throw Fault("bad");', '// stop: excluded other\nthrow Fault("bad");',
                     '// stop: invalid\nthrow Fault("x"); throw Fault("y");',
                     '// stop: missing\nthrow Fault("bad");', '// stop: invalid\nreturn;',
                     'if (g.effects) return effect(g, "Test");'):
            with self.subTest(body=body), self.assertRaisesRegex(ValueError, "sample.cpp:"):
                self.sites('void f() {\n' + body + '\n}')

    def test_empty_native_branch(self):
        sites = self.sites('''void draw() {
    // sink: only Window redraw
    if (g.effects) return effect(g, "Draw");
    // No native action.
}''')
        self.assertEqual(sites, [("only", "sample.cpp", 3, "draw", "Window redraw", "")])

    def test_exclusion_requires_pinned_bytes_and_verdict(self):
        with tempfile.TemporaryDirectory() as tmp:
            package = Path(tmp)
            (package / "export").mkdir()
            path = package / "export/contracts.json"
            path.write_text(json.dumps({"edge_cases": [
                {"id": "yes", "verdict": "excluded"}, {"id": "no", "verdict": "reachable"}]}))
            lock = {"git_revision": "example", "format_version": 1}
            files = {path.name: sha256(path.read_bytes()).hexdigest()}
            manifest = package / "manifest.json"
            manifest.write_text(json.dumps(dict(lock, components={"export": {"files": files}})))
            lock["manifest_sha256"] = sha256(manifest.read_bytes()).hexdigest()
            self.assertEqual(stops.exclusions(package, lock), {"yes"})
            path.write_text("{}")
            with self.assertRaisesRegex(ValueError, "pinned manifest"):
                stops.exclusions(package, lock)
            manifest.write_text("{}")
            with self.assertRaisesRegex(ValueError, "recon.lock.json"):
                stops.exclusions(package, lock)


if __name__ == "__main__":
    unittest.main()
