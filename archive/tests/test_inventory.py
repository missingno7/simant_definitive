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
                        presence=dict(dos="yes", windows="yes", mac="unknown"), difference="",
                        disposition="preserved", reason="Keep movement.", pending=[],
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

    def test_edition_schema(self):
        for field, value in (("presence", {"dos": "yes"}), ("presence", dict.fromkeys(inv.EDITIONS, True)),
                             ("presence", dict(dos="yes", windows="no", mac="unknown")),
                             ("difference", "a\nb"), ("reason", " "), ("disposition", "later"),
                             ("pending", ["xv-rules §999"])):
            with self.subTest(field=field), patch.dict(self.row, {field: value}), self.assertRaises(ValueError):
                self.validate()
        del self.row["disposition"]
        with self.assertRaisesRegex(ValueError, "missing"):
            self.validate()

    def test_pending_publication_and_decision(self):
        self.row.update(original=[], here=[], verified=["none"], state="missing", pending=["xv-content §B"],
                        disposition="decision-needed", reason="Keep or omit?", difference="Windows adds a shortcut.")
        with self.assertRaisesRegex(ValueError, "unaccounted"):
            self.validate()
        self.required.clear()
        self.validate()
        page = inv.render(self.data, {"git_revision": "a"})
        self.assertIn("Keep or omit?", page.split("## Decisions needed")[1].split("## Windows Help")[0])
        self.assertIn("Windows adds a shortcut.", page.split("## Edition differences")[1])
        self.assertIn("Pending publication — xv-content §B", page)
        self.assertIn("| 0 | 0 | 0 | 0 | 1 | 1 |", page)
        self.row.update(verified=["vector:Walk"])
        with self.assertRaisesRegex(ValueError, "publication"):
            self.validate()

    def test_windows_help_groups(self):
        self.data["items"] = [dict(self.row, id=f"help.win.{i}", help=dict(contexts=str(i), count=26))
                              for i in range(13)]
        with self.assertRaisesRegex(ValueError, "339 topics"):
            self.validate()
        self.data["items"][0]["help"]["count"] += 1
        self.validate()
        self.data["items"][1]["help"]["contexts"] = "0"
        with self.assertRaisesRegex(ValueError, "distinct"):
            self.validate()

    def test_inventory_contains_cross_edition_evidence(self):
        rows = json.loads((inv.ROOT / "docs/inventory.json").read_bytes())["items"]
        groups = [row for row in rows if row["id"].startswith("help.win.")]
        self.assertEqual(len(groups), 13)
        self.assertEqual(sum(row["help"]["count"] for row in groups), 339)
        for group in groups:
            self.assertEqual(group["presence"], dict(dos="no", windows="yes", mac="unknown"))
        rules = [row for row in rows if row["id"].startswith("rule.")]
        self.assertEqual(len(rules), 12)
        for rule in rules:
            with self.subTest(rule=rule["id"]):
                self.assertIn("DOS", rule["difference"])
                self.assertIn("Windows", rule["difference"])
                self.assertIn("D13", rule["reason"])
                self.assertTrue(any(ref.startswith("fn:") for ref in rule["original"]))
                self.assertIn("xv-rules §9", rule["pending"])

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
                  "info.outside": {"records": [{"kind": 17, "id": 126}]},
                  "strings.tutorial_entered_red_nest": {"records": [{"id": 11108}]},
                  "strings.tutorial_attack_failed": {"records": [{"id": 11110}]},
                  "strings.tutorial_end": {"records": [{"id": 11112}]}}
        checked = inv.application_content(topics)
        self.assertIn("info.start", checked)
        self.assertIn("info.navigation", checked)
        self.assertNotIn("info.outside", checked)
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

    def test_panel_assertions_ignore_spacing_but_require_the_check(self):
        self.assertTrue({"estimates", "triangle", "guide", "glossary-links",
                         "lesson-material", "prepare-view"} <= inv.panel_tests())
        loop = "for (auto window : {Window::behavior, Window::caste})"
        check = """CHECK (control_labels (
            g, /* group */ window == Window::caste ?
            AllocationKind::caste : AllocationKind::behavior ) [0] == 100);"""
        with patch.object(inv, "test_source", return_value=inv.cpp(loop + check)):
            self.assertIn("estimates", inv.panel_tests())
        commented = "/* " + check.replace("/* group */", "") + " */"
        fake = f'{commented} R"({check})" ' + check.replace("100", "99")
        with patch.object(inv, "test_source", return_value=inv.cpp(loop + fake)):
            self.assertNotIn("estimates", inv.panel_tests())

    def test_panel_text_requires_the_assertion_independent_of_geometry(self):
        source = "draw(Page::score); CHECK(occurrences(p.pixels,999,r,ui_string(r,1010,14),1,2,3) == 1);"
        with patch.object(inv, "test_source", return_value=inv.cpp(source)):
            self.assertIn("view.score", inv.panel_tests())
        for changed in (source.replace("== 1", "== 0"), source.replace("1010,14", "1010,15")):
            with patch.object(inv, "test_source", return_value=inv.cpp(changed)):
                self.assertNotIn("view.score", inv.panel_tests())

    def test_assertions_require_registered_suites(self):
        cmake = inv.test_cmake()
        for target, read in (("test_app_input", inv.panel_tests), ("test_observe", inv.observation_tests)):
            with self.subTest(target=target), patch.object(inv, "test_cmake", return_value=cmake.replace(target, "")):
                with self.assertRaisesRegex(ValueError, "registration"):
                    read()

    def test_observations_require_the_specific_assertion_and_feature(self):
        checks = inv.observation_tests()
        self.assertTrue({"player.recruit", "view.score", "notices", "relocation", "map", "tile-intent"} <= checks)
        self.checks["observe"] = checks
        self.row["verified"] = ["observe:player.recruit"]
        with self.assertRaisesRegex(ValueError, "unrelated"):
            self.validate()
        self.row["id"] = "player.recruit"
        self.validate()
        read = inv.test_source
        with patch.object(inv, "test_source", side_effect=lambda path: read(path).replace("followers", "counted_followers")):
            self.checks["observe"] = inv.observation_tests()
        with self.assertRaisesRegex(ValueError, "no evidence"):
            self.validate()

    def test_public_replay_requires_case_hit_and_input(self):
        self.row["verified"] = ["headless:quick:Walk"]
        self.checks["headless:quick"] = {"Walk"}
        self.validate()
        self.assertIn("first hit", inv.gaps(self.row))
        self.row["original"].append("command:walk")
        self.checks["inputs:quick"] = {"stop"}
        with self.assertRaisesRegex(ValueError, "no matching command"):
            self.validate()
        self.checks["inputs:quick"] = {"walk"}
        self.validate()
        for claim in ("headless:absent:Walk", "headless:quick:Stop", "inputs:quick:Walk"):
            self.row["verified"] = [claim]
            with self.assertRaises(ValueError):
                self.validate()

    def test_independence_checks_query_and_comparison(self):
        cases = set(inv.OBSERVED_CASES)
        self.checks["independence"] = inv.headless_tests(cases)
        self.assertEqual(self.checks["independence"], inv.QUERIES.keys())
        self.row.update(id="landscape", verified=["independence:scene::world"])
        self.validate()
        self.row["verified"] = ["independence:standing"]
        with self.assertRaisesRegex(ValueError, "unrelated"):
            self.validate()
        self.row["id"] = "view.score"
        self.validate()
        with self.assertRaisesRegex(ValueError, "independence"):
            inv.headless_tests(cases - {"full-loss"})
        original = Path.read_text
        with patch.object(Path, "read_text", lambda path, **kw: original(path, **kw).replace("standing", "unrelated")):
            self.checks["independence"] = inv.headless_tests(cases)
        with self.assertRaisesRegex(ValueError, "no evidence"):
            self.validate()
        for old, message in (("g.runtime", "headless comparison"), ("plain.str()", "independence"),
                             ("camera(mode)", "independence"),
                             ("test_headless", "registration"), ("std::shuffle", "independence")):
            def changed(path, **kw):
                return original(path, **kw).replace(old, "missing")

            with self.subTest(old=old), patch.object(Path, "read_text", changed):
                with self.assertRaisesRegex(ValueError, message):
                    inv.headless_tests(cases)

    def test_save_ranges(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(inv, "ROOT", Path(folder)):
            path = Path(folder) / "reference/src/persistence.cpp"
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
