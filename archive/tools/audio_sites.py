"""Join the pinned audio request inventory to native calls for condition review.

Run with the path to export/audio.json. The index lists below follow native source
order. A slash groups original branches collapsed onto one statement. Repeated
indices cover separate scheduled and isolated implementations. This checks calls
and argument literals. The output pairs enclosing conditions with native locations
for manual review, since a text scan cannot prove branch equivalence.
"""
import json
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SITES = {
    "black_nest": "0",
    "ant_lists": "1 2",
    "food_water_counts": "3",
    "adapter": "4 127",
    "life_tiles": "5 6 7/10 8 9 11 14 15 16 17 18 19 20 12 13 21",
    "red_nest": "22",
    "spider": "23/24 25",
    "strategy": "27",
    "world_generation": "28",
    "yard": "29 30 31 32 33 34 35 36 37 38 39 40 41 42 114/115/116 117 128 129 119 153/154 152",
    "creatures": "43 44 45",
    "yellow_ant": ("46 47 53 54 160 161 162 134 136 138 139 140/141 "
                   "142/143/144/147/148/149/150/151 145/146"),
    "animation": "48 49 50 51 51 52",
    "game_commands": "62 100 175 175 105/106/107 108 109 175 96",
    "session": "175 175 127 63 175 175",
    "cheat_commands": "67/125",
    "special": ("69/70/71/72/75/76/77/78/123/124 "
                       "121 122 126 101 64 65/66 68 73/74"),
    "experiment": "79/102 80/103 81 82 83 84/87 85/86 88/89 90 91 92 93 95/94",
    "controls": "97",
    "persistence": "104",
    "new_game": "112",
    "view_commands2": "163 113 127",
    "yard_commands": "118 120",
    "orders": "132 133 164/165/166 167/168 169 170 171/173 172 174",
    "presentation": ("175 175 175 158 159 131 175 155 156 157 110 175 111 110 111 "
                     "105/106/107 108 109 130 98 99 98 99 137 137 135 135"),
}
HELPERS = {"make_bark": "MakeBark", "on_theme": "TryAntTheme",
           "trace_effect_wait": "mySoundIsDone", "isolated_song_done": "mySongIsDone", "done": "mySongIsDone"}
INTERNAL = {
    55: "reverse shares effect gate in step.cpp", 56: "song service belongs to the backend",
    57: "stop before song lookup", 58: "loader guard redundant after stop",
    59: "host destroys stream and mixer on shutdown", 60: "service stops ended song",
}
# src/ui/save_load.c edits the DOS file selector's name (maxLen 9).
# The ui_edit_text_at_cells wrapper has no callers. Native save and load
# select A.ANT through H.ANT, so there is no editable filename to validate.
ABSENT = dict.fromkeys(range(176, 181), "ui_edit_text_field")


def calls(file, apis):
    # Count both scheduled and isolated sites. Exclude the implementations
    # of the shared probe helpers, counted at each call instead.
    forwarding = False
    for n, line in enumerate(file.read_text().splitlines(), 1):
        code = line.split("//")[0]
        if code.startswith("bool isolated_song_done(") or "auto done = [&]" in code:
            forwarding = True
        if forwarding:
            if code.strip() in ("}", "};"):
                forwarding = False
            continue
        if queued := re.search(r'queue_music\(g, (.+)\);', code):
            yield n, "myBeginSong", [queued[1], "0x7e"]
        for match in re.finditer(r'\b(effect|trace_audio)\(\*?g, "(\w+)"(?:, \{([^}]*)\})?\)'
                                 r'|\b(make_bark|trace_effect_wait|isolated_song_done)\(g\b|g\.(on_theme)\('
                                 r'|(?<!\.)(done)\(\)', code):
            fn, api, args, helper, theme, poll = match.groups()
            if helper or theme or poll:
                yield n, HELPERS[helper or theme or poll], None
            elif api in apis and api not in ("TryAntTheme", "MakeBark", "mySoundIsDone"):
                if fn == "trace_audio" and api == "myBeginSong":
                    assert args == "id, 0x7e"
                    continue
                yield n, api, args.split(", ") if args else []


def check_args(row, args):
    if args is None:
        return
    assert len(args) == len(row["args"]), (row, args)
    for i, (src, arg) in enumerate(zip(row["args"], args)):
        src = src.removesuffix("L")
        if not i and row.get("ids"):
            if len(row["ids"]) == 1:
                assert row["ids"][0] in [int(s, 0) for s in re.findall(r"\b(?:0x[\da-f]+|\d+)\b", arg)], (row, args)
        elif re.fullmatch(r"-?(?:0x[\da-f]+|\d+)", src):
            assert int(src, 0) in [int(s, 0) for s in re.findall(r"-?\b(?:0x[\da-f]+|\d+)\b", arg)], (row, args)


def main(path):
    rows = json.loads(Path(path).read_bytes())["requests"]
    apis = {r["api"] for r in rows}
    found = set()
    for name, groups in SITES.items():
        file, = (ROOT / folder / (name + ".cpp") for folder in ("core/src", "reference/src")
                 if (ROOT / folder / (name + ".cpp")).exists())
        for group, (line, api, args) in zip(groups.split(), calls(file, apis), strict=True):
            for i in map(int, group.split("/")):
                row = rows[i]
                assert row["api"] == api, (i, name, line, api)
                check_args(row, args)
                print(i, row["function"], row["anchor"], row["conditions"], "->", f"{file.name}:{line}", args)
                found.add(i)
    shutdown = ROOT / "app/sound.hpp"
    assert rows[61]["api"] == "snd_shutdown_device_channels"
    assert "stream_.reset();" in shutdown.read_text()
    print(61, rows[61]["anchor"], "-> app/sound.hpp")
    found.add(61)
    for i, detail in INTERNAL.items():
        print(i, rows[i]["anchor"], "-> audio/playback.cpp", detail)
    for i, name in ABSENT.items():
        assert name == rows[i]["function"]
        print(i, name, rows[i]["anchor"], "excluded: fixed A.ANT-H.ANT slots, no filename input")
    # D12 removes the chatter-dependent burp roll and sound from MoveSpider.
    assert rows[26]["function"] == "MoveSpider"
    assert found | {26} | INTERNAL.keys() | ABSENT.keys() == set(range(len(rows)))
    print(len(found), "request sites,", len(INTERNAL), "driver-internal,", len(ABSENT), "outside the session")


if __name__ == "__main__":
    if len(sys.argv) > 1:
        main(sys.argv[1])
    elif "SIMANT_VECTORS" in os.environ:
        main(Path(os.environ["SIMANT_VECTORS"]).parent / "export/audio.json")
    else:
        sys.exit(77)
