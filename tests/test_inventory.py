"""Feature inventory validator tests. No original files or DOS dependencies required."""
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import inventory as inv


class Inventory(unittest.TestCase):
    def setUp(self):
        self.row = dict(id="walk", area=inv.AREAS[0], title="Walk", state="implemented",
                        original=["fn:Walk"], here=["core/src/ant.cpp#walk"],
                        verified=["vector:Walk"], note="Walk to a destination.")
        self.row["class"] = 1
        self.data = {"items": [self.row], "unassigned": {}}
        self.definitions = {self.row["here"][0]: ["Walk"]}
        self.guards = {}
        self.required = {"fn:Walk"}
        self.known = {"fn:Walk", "fn:Stop", "command:walk"}
        self.checks = {"vector": {"Walk"}, "scenario:quick": {"Walk"}, "scenario:full": {"Stop"},
                       "live": {"Stop"}, "application": {"walk"}}

    def validate(self):
        inv.validate(self.data, self.definitions, self.guards, (self.required, self.known, self.checks))

    def test_tag_on_definition(self):
        text = '''
            // recon: Walk (src/ants.c)
            // recon: Step, Jump (src/ants.c)
            // additional notes
            bool Agent::walk(
                int step) const { return true; }
            // recon: Skip (src/ants.c)
            void skip();
            void other() {}
            /* // recon: False
            void fake() {} */
            auto label = "// recon: NotATag";
            void unlabeled() {}
        '''
        self.assertEqual(list(inv.tagged(text)), [("Agent::walk", name) for name in ("Walk", "Step", "Jump")])
        self.definitions[self.row["here"][0]] = ["Stop"]
        with self.assertRaisesRegex(ValueError, "matching"):
            self.validate()
        self.definitions.clear()
        with self.assertRaisesRegex(ValueError, "definition"):
            self.validate()

    def test_missing_and_unassigned(self):
        for reference in ("machine:prey", "content:info.ants", "effect:rain", "command:walk", "save:42", "fn:Stop"):
            with self.subTest(reference=reference):
                self.required.add(reference)
                self.known.add(reference)
                with self.assertRaisesRegex(ValueError, "unaccounted"):
                    self.validate()
                self.data["unassigned"][reference] = " "
                with self.assertRaisesRegex(ValueError, "unassigned"):
                    self.validate()
                self.data["unassigned"][reference] = "Source under review"
                self.validate()
        self.assertIn("save:42", inv.render(self.data, {"git_revision": "a"}))
        self.data["unassigned"]["fn:Walk"] = "Already assigned"
        with self.assertRaisesRegex(ValueError, "unassigned"):
            self.validate()

    def test_guard_cannot_be_waived(self):
        ref = "stop:core/src/ant.cpp:50"
        self.guards[ref] = ("missing", "walk", "bad state", "Which state?")
        with self.assertRaisesRegex(ValueError, "unaccounted"):
            self.validate()
        self.data["unassigned"][ref] = "review"
        with self.assertRaisesRegex(ValueError, "unassigned"):
            self.validate()

    def test_unknown_reference(self):
        self.row["original"].append("fn:Fake")
        with self.assertRaisesRegex(ValueError, "unknown reference"):
            self.validate()

    def test_separate_items_for_commands_and_stops(self):
        for prefix in ("command:", "stop:"):
            with patch.dict(self.row, original=[prefix + "one", prefix + "two"]):
                with self.assertRaisesRegex(ValueError, "separate items"):
                    self.validate()

    def test_limits_of_direct_hits(self):
        self.assertFalse(inv.gaps(self.row))
        self.row["original"].append("effect:walking")
        self.assertIn("no scenario", inv.gaps(self.row))
        self.row["verified"].append("scenario:quick:Walk")
        self.assertFalse(inv.gaps(self.row))
        self.row["original"].extend(["content:strings.one", "content:strings.two"])
        self.row["verified"].append("app-content:strings.one")
        self.assertIn("text", inv.gaps(self.row))
        self.row["verified"].append("app-content:strings.two")
        self.assertFalse(inv.gaps(self.row))
        self.row["state"] = "partial"
        self.assertEqual(inv.gaps(self.row), "partial")

    def test_verification_requires_specific_hit(self):
        self.row["verified"] = ["scenario:quick:Walk"]
        self.validate()
        self.assertIn("first hit", inv.gaps(self.row))
        for claim in ("scenario:quick:Stop", "scenario:full:Walk", "scenario:absent:Walk",
                      "live:Walk", "vector:Stop", "application:walk", "scene:Walk", "persistence:Walk"):
            with self.subTest(claim=claim):
                self.row["verified"] = [claim]
                with self.assertRaises(ValueError):
                    self.validate()
        self.row["original"].append("command:walk")
        self.row["verified"] = ["application:walk"]
        self.validate()
        self.row["verified"].append("none")
        with self.assertRaisesRegex(ValueError, "verification"):
            self.validate()

    def test_live_dispatch_includes_session_and_excludes_signature_only(self):
        live = inv.live_functions()
        self.assertIn("LessonDone", live)
        self.assertIn("SetDefaultWindows", live)
        self.assertNotIn("SGIRand", live)
        self.assertIn("DoCalcTile", inv.scene_functions())
        self.assertEqual(inv.application_commands({"player.walk", "debug.version"}), {"player.walk"})

    def test_handler_hit_is_not_a_command(self):
        self.row["original"].append("command:walk")
        self.row["verified"] = ["scenario:quick:Walk"]
        self.checks["inputs:quick"] = {"stop"}
        with self.assertRaisesRegex(ValueError, "no matching command"):
            self.validate()
        self.checks["inputs:quick"] = {"walk"}
        self.validate()
        events = [{"command": "tool", "tool": "food"}, {"command": "experiment"},
                  {"command": "cheat", "name": "add_ants"}, {"command": "behavior", "preset": 1},
                  {"command": "caste", "preset": "automatic"}, {"command": "new_game", "on_game_over": True}]
        self.assertEqual(inv.scenario_operations({"commands": events}), {
            "experiment.select_tool", "experiment.add_food", "cheat.add_ants", "behavior.preset",
            "caste.automatic", "dialog.end_game_continue", "session.new_game"})

    def test_application_script_does_not_cover_both_lesson_55_outcomes(self):
        topics = {"info.start": {"records": [{"kind": 17, "id": 128}]},
                  "info.navigation": {"records": [{"kind": 17, "id": 127}]},
                  "strings.tutorial_entered_red_nest": {"records": [{"id": 11108}]},
                  "strings.tutorial_attack_failed": {"records": [{"id": 11110}]},
                  "strings.tutorial_end": {"records": [{"id": 11112}]}}
        checked = inv.application_content(topics)
        self.assertIn("info.start", checked)
        self.assertNotIn("info.navigation", checked)
        self.assertIn("strings.tutorial_entered_red_nest", checked)
        self.assertNotIn("strings.tutorial_attack_failed", checked)
        self.assertIn("strings.tutorial_end", checked)

    def test_audio_claim_is_specific_to_feature(self):
        self.checks["audio-test"] = inv.audio_tests()
        self.assertIn("player.recruit", self.checks["audio-test"])
        self.row["verified"] = ["audio-test:player.recruit"]
        with self.assertRaisesRegex(ValueError, "unrelated"):
            self.validate()
        self.row["id"] = "player.recruit"
        self.validate()
        self.checks["audio-test"].clear()
        with self.assertRaisesRegex(ValueError, "no evidence"):
            self.validate()

    def test_save_ranges(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(inv, "ROOT", Path(folder)):
            path = Path(folder) / "core/src/persistence.cpp"
            path.parent.mkdir(parents=True)
            path.write_text('constexpr Record records[] = {{"A", 4}, {"B", 8, 2}};')
            rows = [dict(index=0, symbol="A", byte_length=4, interior_offset=0),
                    dict(index=1, symbol="B", byte_length=8, interior_offset=2)]
            inv.check_records(rows)
            rows[1]["interior_offset"] = 1
            with self.assertRaisesRegex(ValueError, "record 1"):
                inv.check_records(rows)
            with self.assertRaisesRegex(ValueError, "record count"):
                inv.check_records(rows[:1])

    def test_priority_must_still_be_open(self):
        self.data["priorities"] = ["walk"]
        with self.assertRaisesRegex(ValueError, "priorities"):
            self.validate()
        self.row["state"] = "partial"
        self.validate()

    def test_item_schema(self):
        for key, value in [("class", 4), ("class", True), ("area", "elsewhere"), ("original", []),
                           ("here", []), ("here", ["app/missing.cpp"]), ("state", "maybe"), ("note", "")]:
            with self.subTest(field=key), patch.dict(self.row, {key: value}):
                with self.assertRaises(ValueError):
                    self.validate()
        self.data["items"].append(self.row.copy())
        with self.assertRaisesRegex(ValueError, "duplicate id"):
            self.validate()

    def test_manifest_digest(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            (path / "export").mkdir()
            (path / "export/file").write_bytes(b"edited")
            manifest = {"components": {"export": {"files": {"file": sha256(b"original").hexdigest()}}}}
            with self.assertRaisesRegex(ValueError, "pinned manifest"):
                inv.read_pinned(path, manifest, "export", "file")

    def test_render_and_stale_check(self):
        self.row.update(state="partial", note="No release | yet.")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "docs").mkdir()
            path = root / "docs/inventory.md"
            (root / "docs/inventory.json").write_text(json.dumps(self.data))
            (root / "recon.lock.json").write_text('{"git_revision":"abcd"}')
            with (patch.object(inv, "ROOT", root), patch.object(inv, "DOC", path),
                  patch.object(inv.stops, "handoff", return_value=root),
                  patch.object(inv, "source_index", return_value=(self.definitions, self.guards)),
                  patch.object(inv, "evidence", return_value=(self.required, self.known, self.checks)),
                  patch.object(sys, "argv", ["inventory.py"])):
                inv.main()
                page = path.read_text(encoding="utf-8")
                self.assertIn("| All | 0 | 1 | 0 | 0 | 1 |", page)
                self.assertIn(r"No release \| yet.", page.split("## Gaps and verification limits")[-1])
                sys.argv.append("--check")
                inv.main()
                path.write_text("stale")
                with self.assertRaisesRegex(ValueError, "stale"):
                    inv.main()
                self.assertEqual(path.read_text(), "stale")


if __name__ == "__main__":
    unittest.main()
