"""Check the commands produced by real hit regions against the semantic export."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
EXCLUDED = {
    "debug.memory_statistics": "DOS allocator statistics",
    "debug.flush_cache": "DOS resource cache",
    "debug.heap_report": "DOS heap diagnostic",
    "debug.version": "DOS diagnostic version box",
    "window.move": "panels have fixed anchors in one resizable SDL window",
    "window.resize": "SDL resize changes the camera, not DOS window geometry",
    "window.zoom": "DOS maximization has no counterpart in the panel layout",
}


def enum(file, name, library="reference"):
    text = (ROOT / library / "include/simant" / file).read_text()
    block = re.search(r"enum class " + name + r" \{([^}]+)}", text)[1]
    return [word.strip() for word in block.split(",")]


def main(probe):
    os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                      SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    package = Path(os.environ.get("SIMANT_HANDOFF", ROOT.parent / "simant_recon/build/current/handoff"))
    export = package.parent / "semantic/export/commands.json"
    if not export.is_file():
        export = package / "export/commands.json"
    if not os.environ.get("SIMANT_ASSETS") or not export.is_file():
        return 77
    ids = {row["id"] for row in json.loads(export.read_bytes())["commands"]}
    kinds = enum("session.hpp", "Kind")
    windows = enum("game.hpp", "Window")
    cheats = enum("controls.hpp", "Cheat", "core")
    output = subprocess.check_output([Path(probe).resolve(), "--bindings"], text=True).splitlines()
    commands = set()
    for line in output:
        if not line.startswith("binding "):
            continue
        k, w, c = map(int, line.split()[1:])
        if kinds[k] == "open_view":
            commands.add("open_" + windows[w])
        elif kinds[k] == "cheat":
            commands.add("cheat_" + cheats[c])
        else:
            commands.add(kinds[k])
    source = (ROOT / "app/main.cpp").read_text()
    if "quit" in output and "Page::quit" in source:
        commands.add("quit")
    if "SDLK_UP" in source and "Kind::scroll" in source:
        commands.add("scroll")
    if "slots" in output and {"save", "load", "cancel_popup"} <= commands:
        if "panel.hit(" in source:
            commands.add("file_select")
        if "panel.move(" in source and '"--saves"' in source:
            commands.add("file_navigate")
        if "SDLK_A" in source and "SDLK_H" in source and "panel.select_slot(" in source:
            commands.add("file_name")
        if "SDLK_RETURN" in source and "panel.selected()" in source:
            commands.add("file_accept")
        if "panel.escape()" in source:
            commands.add("file_cancel")
    aliases = {
        "simulation.pause_toggle": "pause", "options.toggle": "option_toggle",
        "view.map_scent": "map_mode", "dialog.cancel_popup": "cancel_popup",
        "dialog.end_game_continue": "end_game_continue",
    }
    missing = []
    for key in ids - EXCLUDED.keys():
        group, action = key.split(".")
        name = action if group in {"session", "simulation", "view", "player"} else group+"_"+action
        if aliases.get(key, name) not in commands:
            missing.append(key)
    if missing or EXCLUDED.keys() - ids:
        raise ValueError(f"unbound {sorted(missing)}, stale exclusions {sorted(EXCLUDED.keys() - ids)}")
    print(f"{len(ids)} catalogue commands, {len(ids)-len(EXCLUDED)} bound, {len(EXCLUDED)} excluded")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
