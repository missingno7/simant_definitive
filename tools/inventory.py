"""Validate docs/inventory.json and regenerate docs/inventory.md (or compare with --check)."""
import argparse
import ast
from collections import Counter, defaultdict
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sys

import stops

ROOT = stops.ROOT
DOC = ROOT / "docs/inventory.md"
AREAS = (
    "Gameplay mechanics and simulation subsystems",
    "Player actions and their availability conditions",
    "Game modes and their progression",
    "Colony management",
    "World, creature, colony and player inspection",
    "Statistics, historical data, scoring and graphs",
    "Tutorial progression and educational content",
    "Notifications, warnings, decisions and modal interactions",
    "Save and load",
    "Experimental tools",
    "Presentation-dependent simulation behaviour",
)
CLASSES = ("Essential simulation", "Semantic player functionality", "Presentation", "Platform or artifact")
STATES = ("implemented", "partial", "missing", "not-applicable")
CATEGORIES = set("""
    core_simulation ant_ai strategic_yard colony_management world_generation player_control
    presentation_with_sim_effects game_orchestration tutorial_help persistence statistics_scoring
    audio_logic
""".split())


def required_function(f):
    path = f["signature"].get("declaration", {}).get("path", "")
    return f["category"] in CATEGORIES or (
        path.startswith("src/ui/") and f["category"] in {"pure_presentation", "historical_ui_window"})


def tagged(source):
    """Yield (native name, original name) at definitions only, allowing stacked tags."""
    tags, declaration = [], ""

    # Keep line breaks and hide strings and block comments.
    def clean(m):
        word = m[0]
        if word.startswith("//"):
            return word
        if word.startswith(("/*", '"', 'R"', "'")):
            return " " + "\n" * word.count("\n")
        return word

    source = stops.TOKEN.sub(clean, source)
    signature = re.compile(r"(?:[\w:<>,*&\[\] \t]+\s+)?((?:\w+::)*\w+)\s*\([^;{}]*\)"
                           r"\s*(?:const\s*)?(?:noexcept\s*)?\{")
    for line in source.splitlines():
        stripped = line.strip()
        if stripped.startswith("//"):
            if stripped.startswith("// recon:"):
                tags.extend(re.findall(r"\b\w+\b", stripped.split(":", 1)[1].partition("(")[0]))
            continue
        if not stripped or not tags:
            continue
        declaration += " " + stripped.partition("//")[0]
        if any(c in declaration for c in ";{}"):
            match = signature.match(declaration.strip())
            if match and match[1] not in stops.CONTROL:
                for name in tags:
                    yield match[1], name
            tags, declaration = [], ""


def source_index():
    definitions, guards = defaultdict(list), {}
    for folder in ("core", "app", "oracle", "resources", "render", "audio"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix not in {".hpp", ".cpp"}:
                continue
            key = path.relative_to(ROOT).as_posix()
            source = path.read_text(encoding="utf-8")
            for name, tag in tagged(source):
                definitions[key + "#" + name].append(tag)
            if folder == "core":
                for kind, _, line, fn, msg, detail in stops.scan(key, source, None):
                    if kind in {"excluded", "missing"}:
                        guards[f"stop:{key}:{line}"] = (kind, fn, msg, detail)
    return definitions, guards


def suite(name):
    return ast.parse((ROOT / "tests" / name).read_text(encoding="utf-8"))


def live_functions():
    # Mirror Compare.report's required dispatch set. inventory() also contains
    # signatures for helpers that are never direct comparison targets.
    oracle = ROOT / "tests/oracle"
    report = (oracle / "sim_compare.py").read_text(encoding="utf-8")
    if "dispatch.update(session_handlers)" not in report or "dispatch != self.counts.keys()" not in report:
        raise ValueError("review sim_compare.py dispatch coverage")
    direct = set(re.findall(r'fn == "(\w+)"', (oracle / "sim_compare.cpp").read_text(encoding="utf-8")))
    startup = (oracle / "startup_compare.py").read_text(encoding="utf-8")
    handlers = re.search(r'session_handlers = set\("""(.*?)"""\.split\(\)\)', startup, re.S)
    if not handlers or not direct:
        raise ValueError("cannot read live comparison targets")
    return direct | set(handlers[1].split())


def scene_functions():
    names = set()
    for node in ast.walk(suite("oracle/scene_compare.py")):
        if (isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute)
                and node.func.attr == "__init__" and node.args and isinstance(node.args[0], ast.Constant)):
            names.update(node.args[0].value.split())
    return names


def application_commands(commands):
    for node in suite("app_catalogue.py").body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", None) == "EXCLUDED":
            return set(commands) - ast.literal_eval(node.value).keys()
    raise ValueError("cannot read application catalogue exclusions")


def application_content(content):
    """Direct assertions and card rendering in the app tests, separate from bindings."""
    source = (ROOT / "tests/app_input.cpp").read_text(encoding="utf-8")
    scripts = (ROOT / "tests/app_scripts.py").read_text(encoding="utf-8")
    cards = re.search(r"for \(i16 card = (\d+); card <= (\d+); \+\+card\) \{\s*"
                      r"apply_command\(g,\{Kind::info_follow_link,card\}\);\s*show\(Page::info\);", source)
    if not cards:
        raise ValueError("review app_input.cpp information card coverage")
    checked = {key for key, entry in content.items() if key.startswith("info.")
               and any(r["kind"] == 17 and int(cards[1]) <= r["id"] <= int(cards[2])
                       for r in entry["records"])}
    if "command.value == 910) glossary = true;" in source and "CHECK(glossary);" in source:
        checked.add("info.popup.910")
    sequence = re.search(r"if cards != \[\*range\((\d+), (\d+), (\d+)\), (\d+)\]", scripts)
    if not sequence or "if sequence != expected:" not in scripts or not (ROOT / "tests/tutorial.json").is_file():
        raise ValueError("review app_scripts.py lesson coverage")
    first, end, step, last = map(int, sequence.groups())
    lessons = {*range(first, end, step), last}
    checked.update(key for key, entry in content.items() if key.startswith("strings.tutorial_")
                   and entry["records"][0]["id"] in lessons)
    return checked


def audio_tests():
    """Names here identify native tests, not live calls into DOS."""
    audio = (ROOT / "tests/audio.cpp").read_text(encoding="utf-8")
    sound = (ROOT / "tests/app_sound.cpp").read_text(encoding="utf-8")
    scripts = (ROOT / "tests/app_scripts.py").read_text(encoding="utf-8")
    tests = set()
    if "effects(bank," in audio and "CHECK(bytes == 153816)" in audio:
        tests.add("samples")
    if "songs(bank, db, model)" in audio and "CHECK(expected == actual)" in audio:
        tests.add("music")
    if "channels(bank," in audio and "buffers(bank)" in audio and "CHECK(reference == render(137))" in audio:
        tests.add("mix")
    if "CHECK(paced == single)" in sound and "CHECK(waits.animations ==" in sound:
        for name, calls in (("predator", ("yellow_death(", "for (int cause : {1, 2})")),
                            ("eating", ("eating_dialog(",)),
                            ("dialog.end_game_continue", ("continue_end_dialog(",)),
                            ("cheat.payoff_animation", ("Cheat::payoff_animation",))):
            if all(call in sound for call in calls):
                tests.add(name)
    if "recruit(5, 10) != ten" in scripts and "recruit(10, 5) != five" in scripts:
        tests.update(("logical-audio", "player.recruit"))
    return tests


def panel_tests():
    """Specific assertions beyond enumerating the command bindings."""
    source = (ROOT / "tests/app_input.cpp").read_text(encoding="utf-8")
    checks = {
        "triangle": ("screen.triangle", "CHECK(!a.automatic && a.levels[0] == u16{65535})"),
        "estimates": ("CHECK(control_labels(g,window)[0] == 100)",),
        "plot": ("CHECK(black.label == 0", "CHECK(red.label == 5", "CHECK(history_plot("),
        "history.toggle_series": ("Kind::history_toggle_series", "CHECK(g.history.shown[1])"),
        "info.follow_link": ("CHECK(link &&", "CHECK(g.view.info_card == 130)"),
        "info.back": ("Kind::info_back", "CHECK(g.view.info_card == 128)"),
        "info.popup": ("draw(Page::popup)", "definition.substr(", "r.ui(10,910)"),
        "identity": ("draw(Page::inspect)", "ui_string(r,1102,3)"),
        "view.score": ("draw(Page::score)", "ui_string(r,1010,14)"),
        "view.about": ("draw(Page::about,90)", "ui_string(r,1700,0)"),
        "view.population": ("draw(Page::population)", "image(14002,"),
        "file.select": ("CHECK(p.select_slot(3))", "CHECK(p.buttons.at(16).choice.command.value == 3)"),
        "replace-file": ("draw(Page::overwrite)", "CHECK(p.selected().command.value == 1)"),
        "panels": ("draw(Page::info)", "image(150,6,48,102,116)", "draw(Page::score)"),
    }
    return {name for name, assertions in checks.items() if all(a in source for a in assertions)}


def read_pinned(package, manifest, component, name):
    raw = (package / component / name).read_bytes()
    if sha256(raw).hexdigest() != manifest["components"][component]["files"][name]:
        raise ValueError(f"{component}/{name} does not match the pinned manifest")
    return raw


def scenario_operations(script):
    """Translate logical-v2 inputs (oracle/scenario.cpp), including shared handlers."""
    operations = set()
    tool = None
    for event in script["commands"]:
        op = event["command"]
        if event.get("on_game_over"):
            operations.add("dialog.end_game_continue")
        if op == "cheat":
            operations.add("cheat." + event["name"])
        elif op == "tool":
            operations.add("experiment.select_tool")
            tool = event["tool"]
        elif op == "experiment":
            action = {"ant": "add_ant", "food": "add_food", "magnify": "inspect"}.get(tool, tool)
            operations.add("experiment." + action)
        elif op in ("behavior", "caste"):
            operations.add(op + (".automatic" if event["preset"] == "automatic" else ".preset"))
        elif op == "open":
            window = event["window"]
            operations.add("view.yard_mode" if window == "yard" else "view.open_" + window)
        elif op in ("new_game", "load", "save"):
            operations.add("session." + op)
        elif op in ("mating_flight", "place_queen", "select_patch", "transfer_patch",
                    "relocate_after_death", "queen_placement_mode"):
            operations.add("yard." + op)
        elif op.startswith(("spider_", "behavior_", "caste_", "player_", "colony_")):
            operations.add(op.replace("_", ".", 1))
        else:
            operations.add({"speed": "simulation.speed", "pause": "simulation.pause_toggle",
                            "plane": "view.plane", "map_mode": "view.map_scent",
                            "focus_player": "view.focus_player", "close": "window.close",
                            "silly": "options.toggle"}.get(op, "player." + op))
    return operations


def check_records(records):
    """Compare the byte ranges, including the offset inside HistGraphColors."""
    source = (ROOT / "core/src/persistence.cpp").read_text(encoding="utf-8")
    table = source.partition("constexpr Record records[] = {")[2].partition("};")[0]
    entries = re.findall(r'\{\s*"(\w+)"\s*,\s*(\d+)(?:\s*,\s*(\d+))?\s*\}', table)
    if len(entries) != len(records):
        raise ValueError(f"save record count: expected {len(records)}, found {len(entries)}")
    for i, ((name, size, offset), row) in enumerate(zip(entries, records)):
        if (i, name, int(size), int(offset or 0)) != (
                row["index"], row["symbol"], row["byte_length"], row["interior_offset"]):
            raise ValueError(f"save record {i} ({name}) differs from export")


def evidence(package, lock):
    stops.exclusions(package, lock)  # checks the lock and contract digest
    manifest = json.loads((package / "manifest.json").read_bytes())

    def topic(name):
        return json.loads(read_pinned(package, manifest, "export", name + ".json"))

    functions = topic("functions")
    commands = {c["id"] for c in topic("commands")["commands"]}
    effects = topic("presentation-effects")
    machines = [m["machine"] for m in topic("state-machines")["machines"]]
    records = topic("save-records")["records"]
    content = topic("content")["items"]
    check_records(records)
    groups = {
        "command": commands,
        "machine": {m.get("id") or m["name"] for m in machines},
        "effect": {x["id"] for model in ("execution_model", "cross_version_registry")
                   for x in effects[model]["effects"]},
        "content": set(content),
        "save": {str(x["index"]) for x in records},
        "fn": {f["name"] for f in functions["functions"] if required_function(f)},
    }
    required = {f"{kind}:{name}" for kind, names in groups.items() for name in names}
    known = required | {"fn:" + f["name"] for f in functions["functions"]}
    coverage = json.loads(read_pinned(package, manifest, "vectors", "coverage.json"))
    vectors = set()
    for name, info in coverage["functions"].items():
        if info["portable"]:
            read_pinned(package, manifest, "vectors", name + ".json")
            vectors.add(name)
    persistence = (ROOT / "tests/oracle/persistence_compare.py").read_text(encoding="utf-8")
    if not re.search(r"for game in range\(4\):\s+before, _ = compare\(exe, game\)\s+"
                     r"compare\(exe, game, 37\)", persistence):
        raise ValueError("review persistence coverage of the four game types")
    checks = {
        "vector": vectors, "live": live_functions(), "scene": scene_functions(),
        "persistence": {f for f in ("SaveGame", "LoadGame") if f'Machine("{f}"' in persistence},
        "application": application_commands(commands),
        "app-content": application_content(content),
        "audio-test": audio_tests(),
        "panel-test": panel_tests(),
    }
    cases = json.loads(read_pinned(package, manifest, "scenarios-v2", "results.json"))["cases"]
    for case in cases:
        hits = read_pinned(package, manifest, "scenarios-v2", case + "/logical-hits.log")
        checks["scenario:" + case] = set(re.findall(r"^\d+ fn:(\S+)", hits.decode(), re.M))
        script = read_pinned(package, manifest, "scenarios-v2", case + "/scenario.json")
        checks["inputs:" + case] = scenario_operations(json.loads(script))
    return required, known, checks


def validate(data, definitions, guards, package):
    required, known, checks = package or (set(), set(), {})
    remaining = required | guards.keys()
    seen, references, open_items = set(), set(), set()
    fields = {"id", "area", "title", "class", "original", "here", "state", "verified", "note"}
    for row in data["items"]:
        key = row["id"]

        def require(condition, reason):
            if not condition:
                raise ValueError(f"{key}: {reason}")

        require(row.keys() == fields, "unexpected fields")
        require(re.fullmatch(r"[a-z0-9][a-z0-9._-]*", key) and key not in seen, "invalid or duplicate id")
        seen.add(key)
        require(row["area"] in AREAS and row["state"] in STATES, "unknown area or state")
        if row["state"] in ("missing", "partial"):
            open_items.add(key)
        require(type(row["class"]) is int and 1 <= row["class"] <= 4, "unknown class")
        require(row["title"].strip() and row["note"].strip(), "empty title or note")
        if row["class"] == 4:
            require(re.search(r"\bRemoval (changes|preserves) gameplay\b", row["note"]), "specify removal impact")
        for field in ("original", "here", "verified"):
            values = row[field]
            require(isinstance(values, list) and all(isinstance(v, str) for v in values)
                    and len(values) == len(set(values)), f"invalid {field} list")
        original = set(row["original"])
        require(original, "no original evidence")
        for kind in ("command:", "stop:"):
            require(sum(r.startswith(kind) for r in original) <= 1, f"separate items required for {kind}")
        require(row["state"] != "implemented" or row["here"], "no implementation")
        for ref in original:
            if ref.startswith("stop:"):
                require(ref in guards, f"unknown {ref}")
                require(ref not in references, f"duplicate {ref}")
                kind, _, _, detail = guards[ref]
                require(detail in row["note"], f"{ref} needs the current exclusion or question")
                require(row["state"] == ("missing" if kind == "missing" else "not-applicable"),
                        f"wrong state for {ref}")
            elif package:
                require(ref in known, f"unknown reference {ref}")
        references.update(original)
        for ref in row["here"]:
            if "#" in ref:
                require(any("fn:" + tag in original for tag in definitions.get(ref, [])),
                        f"{ref} needs a definition with a matching // recon: tag")
            else:
                require(re.fullmatch(r"(core|app|oracle|resources|render|audio)/[\w/]+\.(cpp|hpp)", ref)
                        and (ROOT / ref).is_file(), f"unknown source {ref}")
        claims = row["verified"]
        require(claims and ("none" not in claims or len(claims) == 1), "invalid verification")
        for claim in claims:
            if claim == "none":
                continue
            method, _, name = claim.rpartition(":")
            ref = {"application": "command:", "app-content": "content:"}.get(method, "fn:") + name
            if method in {"audio-test", "panel-test"}:
                require(name == key, f"unrelated claim {claim}")
            else:
                require(ref in original, f"unrelated claim {claim}")
            if package:
                require(not method.startswith("inputs:"), f"unknown comparison {method}")
                require(name in checks.get(method, ()), f"no evidence for {claim}")
                if method.startswith("scenario:"):
                    commands = {v[8:] for v in original if v.startswith("command:")}
                    inputs = checks.get("inputs:" + method.split(":", 1)[1], set())
                    require(not commands or commands & inputs, f"no matching command for {claim}")
    priorities = data.get("priorities", [])
    if len(set(priorities)) != len(priorities) or not set(priorities) <= open_items:
        raise ValueError("priorities must be distinct missing or partial items")
    for ref, reason in data["unassigned"].items():
        if not reason.strip() or ref in references or ref.startswith("stop:") or (package and ref not in required):
            raise ValueError(f"invalid unassigned entry {ref}")
    missing = remaining - references - data["unassigned"].keys()
    if missing:
        raise ValueError("unaccounted references: " + ", ".join(sorted(missing)))


def gaps(row):
    if row["state"] in ("missing", "partial"):
        return row["state"]
    if row["state"] == "not-applicable":
        return ""
    claims = row["verified"]
    if claims == ["none"]:
        return "no comparison"
    direct = {v.split(":")[1] for v in claims if v.split(":")[0] in
              ("live", "vector", "scene", "persistence")}
    if not direct:
        return "native test or first hit only"
    uncovered = [ref[3:] for ref in row["original"] if ref.startswith("fn:") and ref[3:] not in direct]
    if uncovered:
        return "no direct comparison for " + ", ".join(uncovered)
    if any("app-content:" + ref[8:] not in claims for ref in row["original"]
           if ref.startswith("content:strings.")):
        return "no specific application check cited for at least one text"
    if any(ref.startswith(("command:", "effect:")) for ref in row["original"]):
        if not any(c.startswith(("scenario:", "persistence:", "panel-test:")) for c in claims):
            return "no scenario, persistence or panel check cited"
    return ""


def group(values):
    parts = defaultdict(list)
    for value in values:
        prefix, _, name = value.rpartition(":")
        parts[prefix].append(name)
    return "<br>".join((k + " " if k else "") + ", ".join(v) for k, v in parts.items())


def render(data, lock):
    rows = data["items"]
    findings = [(row, reason) for row in rows if (reason := gaps(row))]
    assigned = Counter(ref.partition(":")[0] for ref in {r for item in rows for r in item["original"]})
    stamp = sha256(json.dumps([data, lock], sort_keys=True).encode()).hexdigest()
    lines = ["<!-- Generated by python tools/inventory.py from docs/inventory.json -->",
             f"<!-- Pinned inventory {stamp} -->", "# Feature inventory", "",
             f"{len(rows)} items at reconstruction `{lock['git_revision'][:12]}`. "
             "See [D6](decisions.md#d6-the-presentation-is-designed-anew-the-original-interface-is-reference-owner-2026-12-12) "
             "and [core stops](stops.md).", "",
             f"Assigned references cover {assigned['command']} commands, {assigned['machine']} state machines, "
             f"{assigned['effect']} effect families, {assigned['content']} content entries, "
             f"{assigned['save']} save records, {assigned['fn']} original functions and "
             f"{assigned['stop']} excluded or unimplemented stops.", "",
             "Implemented refers to the stated behavior in the supported logical profile. "
             "Partial includes semantics confined to the reference application. "
             "Not-applicable marks deliberate exclusions. Class 4 notes assess removing the original constraint.",
             "", "Evidence names refer to the pinned export. Save numbers are zero-based stream indices. "
             "A source name after # is checked against its reconstruction tag. "
             "File references identify surrounding code or the boundary where support ends.", "",
             "Vector and live name function comparisons. Scene compares ordered draws. Persistence compares bytes and load state. "
             "Application checks input bindings only. App-content checks the tutorial sequence in tests/app_scripts.py, "
             "card rendering or the glossary link to 910 in tests/app_input.cpp. "
             "Panel-test identifies specific input, label or drawing assertions in that file. "
             "Audio-test covers samples, songs and mixing in tests/audio.cpp, dialog timing and audio "
             "in tests/app_sound.cpp or recruitment song order in tests/app_scripts.py. "
             "Scenario names identify original first hits during snapshot comparisons "
             "in replay and the headless app at two cadences with audio on and off. "
             "Command rows also require a matching scenario input. "
             "A hit does not establish a branch, a lesson, displayed content or user-visible parity. "
             "The evidence column identifies test scope, not results from a new live run.", ""]

    def table(headers):
        lines.extend(["| " + " | ".join(headers) + " |", "|" + "---|" * len(headers)])

    def line(*cells):
        lines.append("| " + " | ".join(str(c).replace("|", r"\|").replace("\n", " ") for c in cells) + " |")

    def counts(title, items):
        counts = Counter(x["state"] for x in items)
        line(title, *(counts[k] for k in STATES), len(items))

    table(["Area", *STATES, "Total"])
    for area in AREAS:
        counts(f"[{area}](#{slug(area)})", [x for x in rows if x["area"] == area])
    counts("All", rows)
    lines.append("")
    table(["Class", *STATES, "Total"])
    for n, label in enumerate(CLASSES, 1):
        counts(f"{n}. {label}", [x for x in rows if x["class"] == n])
    lines.extend(["", "[Priority findings](#priority-findings) · "
                  "[Gaps and verification limits](#gaps-and-verification-limits) · [Unassigned](#unassigned)"])
    for area in AREAS:
        lines.extend(["", "## " + area, ""])
        table(["Feature", "Class", "State", "Original", "Here", "Evidence", "Scope or gap"])
        for row in rows:
            if row["area"] == area:
                line(f'<a id="item-{row["id"]}"></a>{row["title"]} <br><code>{row["id"]}</code>',
                     row["class"], row["state"], group(row["original"]),
                     "<br>".join(f'[{ref}](../{ref.partition("#")[0]})' for ref in row["here"]) or "—",
                     group(row["verified"]), row["note"])
    lines.extend(["", "## Unassigned", ""])
    lines.extend([f"- {ref} — {reason}" for ref, reason in data["unassigned"].items()] or ["None."])
    limits = sum(row["state"] == "implemented" for row, _ in findings)
    lines.extend(["", "## Gaps and verification limits", "",
                  f"This list includes every missing or partial feature and {limits} implemented items with "
                  "limited evidence. It flags functions without direct comparisons, string entries without a "
                  "specific application check, and commands or effects without a cited scenario, persistence "
                  "or panel check. The first applicable reason is shown. Shared handlers still need individual "
                  "branch review.", ""])
    if data.get("priorities"):
        lines.extend(["### Priority findings", ""])
        by_id = {row["id"]: row for row in rows}
        for i, key in enumerate(data["priorities"], 1):
            row = by_id[key]
            locations = ", ".join(f'`{ref}`' for ref in row["here"])
            lines.append(f'{i}. [{row["title"]}](#item-{key}) — {row["note"]} {locations}')
        lines.extend(["", "### All gaps", ""])
    table(["Feature", "Finding", "Scope or gap"])
    for row, reason in findings:
        line(f'[{row["title"]}](#item-{row["id"]})', reason, row["note"])
    return "\n".join(lines) + "\n"


def slug(title):
    return title.lower().replace(",", "").replace(" ", "-")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    package = stops.handoff()
    lock = json.loads((ROOT / "recon.lock.json").read_bytes())
    data = json.loads((ROOT / "docs/inventory.json").read_bytes())
    if args.check and "SIMANT_HANDOFF" not in os.environ and not package.exists():
        print("inventory: no handoff, checking previously validated inventory and pin")
        exports = None
    else:
        exports = evidence(package, lock)
    validate(data, *source_index(), exports)
    page = render(data, lock)
    if args.check:
        if not DOC.exists() or DOC.read_text(encoding="utf-8") != page:
            raise ValueError("docs/inventory.md is stale. Run python tools/inventory.py")
    else:
        DOC.write_text(page, encoding="utf-8", newline="\n")
    print(f'inventory: {len(data["items"])} items, {len(data["unassigned"])} unassigned')


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, TypeError, OSError) as exc:
        sys.exit(f"inventory: {exc}")
