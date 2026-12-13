"""Build the file:// prototype kit from the pinned package and native design_export.

Use an ordinary <script src="../kit/kit.js"></script> before the page script.
SimAntKit.state("full-late") includes absolute images["world-surface"] etc.
SimAntKit.content, .commands, .art and .states are synchronous too. Pass
relative art paths to SimAntKit.url(path). Grids use [x][y] as in the core.

Hand transcriptions of lettering baked into the pictures live with the
ignored kit in bitmap-text.json, keyed by picture ID. Keep that file when
moving the kit. Fresh exports without it still include all source images.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from PIL import Image

sys.dont_write_bytecode = True
import stops

ROOT = stops.ROOT
DEFAULT = ROOT / "build/design/kit"
STATES = {
    "quick-early": ("quick-normal", 8),
    "quick-late": ("quick-ultra", 1580),
    "full-early": ("full-victory", 1),
    "full-colonies": ("full-victory", 2300),
    "full-late": ("full-victory", 8384),
    "full-loss": ("full-loss", 44),
    "flight": ("full-victory", 900),
    "experimental": ("experimental-subtypes", 12),
    "fight": ("experimental-raid", 56),
    "house-fight": ("full-house-combat", 281),
    "flood": ("rain-black-residents", 66),
    "starvation": ("colony-starvation", 2816),
    "alarm": ("experimental-alarm", 3),
    # Last Full Game pass head. The next snapshot already shows Quick.
    "red-victory": ("full-red-victory", 192),
    "tutorial": ("tutorial-digging", 224),
    "rain": ("rain-drowning", 124),
    "red-nest": ("player-queen-attack", 116),
    "brood": ("brood-carry", 360),
    "house": ("full-house", 5300),
}
PLANES = ("surface", "black-nest", "red-nest")
COLORS = ("black", "red")


def write(out, name, obj):
    path = out / name
    path.parent.mkdir(parents=True, exist_ok=True)
    data = json.dumps(obj, separators=(",", ":"), allow_nan=False)
    path.with_suffix(".json").write_text(data + "\n", encoding="utf-8")
    path.with_suffix(".js").write_text(
        f"(globalThis.SimAntData ??= {{}})[{json.dumps(name)}] = {data};\n", encoding="utf-8")


class Package:
    def __init__(self):
        self.root = stops.handoff()
        raw = (self.root / "manifest.json").read_bytes()
        lock = json.loads((ROOT / "recon.lock.json").read_bytes())
        manifest = json.loads(raw)
        if (sha256(raw).hexdigest() != lock["manifest_sha256"] or
                any(manifest[k] != lock[k] for k in ("git_revision", "format_version"))):
            raise ValueError(f"{self.root} does not match recon.lock.json")
        self.components = manifest["components"]

    def path(self, component, name):
        path = self.root / component / name
        if sha256(path.read_bytes()).hexdigest() != self.components[component]["files"][name]:
            raise ValueError(f"{path} does not match pinned manifest")
        return path

    def export(self, topic):
        return json.loads(self.path("export", topic + ".json").read_bytes())


def native(exe, *args):
    assets = os.environ.get("SIMANT_ASSETS", stops.reconstruction() / "assets")
    return map(json.loads, subprocess.check_output([exe.resolve(), assets, *args]).splitlines())


def commands(export, mapped, excluded):
    # The native catalogue fixes selectors and excludes host-only operations.
    # test_catalogue checks each domain against this same export.
    if {cmd["id"] for cmd in export["commands"]} != mapped | excluded or mapped & excluded:
        raise ValueError("native catalogue and command export disagree")
    groups = defaultdict(list)
    for cmd in export["commands"]:
        prefix = cmd["id"].partition(".")[0]
        if cmd["id"] in excluded:
            group = "host" if prefix != "debug" else "diagnostics"
        else:
            group = {"session": "session", "dialog": "decisions", "view": "navigation",
                     "simulation": "time", "options": "preferences", "player": "player",
                     "behavior": "colony", "caste": "colony", "colony": "colony",
                     "spider": "spider", "yard": "expansion", "experiment": "experiments",
                     "history": "statistics", "info": "learning", "cheat": "cheats",
                     "window": "windows"}[prefix]
            if cmd["id"] in ("view.population", "view.score", "view.open_history"):
                group = "statistics"
            if cmd["id"] in ("view.help", "view.open_info", "view.about"):
                group = "learning"
        params = cmd["parameters"]
        groups[group].append(dict(id=cmd["id"], summary=cmd["summary"], parameters=params,
                                  constraints=cmd["parameter_constraints"],
                                  rule=cmd["availability"]["rule"], native=cmd["id"] in mapped))
    return groups


def tile_roles(registry, bank, index):
    """Resolve the same bank selectors used by the renderer and MagnifyMenu."""
    items = registry["items"]
    if bank.startswith("life."):
        mapping = items[bank]["mapping"]
        caste, low = divmod(index, 8)
        names = {v: k.removeprefix("ANT_CASTE_").lower() for k, v in mapping["caste"].items()}
        if caste not in names:
            return []
        if caste == mapping["caste"]["ANT_CASTE_EGG"]:
            return ["egg", f"stage {low}"]
        if caste == mapping["caste"]["ANT_CASTE_FIGHT"]:
            return ["fight", f"frame {low}"]
        directions = {v: k.removeprefix("WORLD_DIR_") for k, v in mapping["direction"].items()}
        return [names[caste], directions[low]]

    terrain = items[bank]["mapping"]
    objects = items[bank + ".objects"]["mapping"]
    roles = []
    for key in ("food", "entrance", "pebbleTestPlane1"):
        lo, hi = terrain[key]
        if lo <= index <= hi:
            roles.append("surface." + key)
    if bank == "terrain.yard":
        if objects["ground"][0] <= index <= objects["ground"][1]:
            roles.append("surface.ground")
        for key in ("rain", "pillarHead", "pillarBody", "pillarMovingSegment"):
            if index in objects[key]:
                roles.append("surface." + key)
        stamps = ("SowTab", "RT3", "RT5", "wallShape", "hole_border_tile_ids")
    else:
        for key, value in objects.items():
            if value == index or (isinstance(value, list) and index in value):
                roles.append("surface." + key)
        stamps = ("plugV", "plugH", "knob", "penny", "clip")
    for key in stamps:
        if index and index in registry["tables"][key]["indices"]:
            roles.append("surface." + key)
    nest = (index - terrain["nestBias"]) & 255
    bounds = terrain["nestRoles"]
    if terrain["nestFloor"][0] <= nest <= terrain["nestFloor"][1]:
        roles.append("nest.floor")
    for key in ("FOOD", "GRASS", "DIRT"):
        if bounds[f"WORLD_NEST_{key}_FIRST"] <= nest <= bounds[f"WORLD_NEST_{key}_LAST"]:
            roles.append("nest." + key.lower())
    for key in ("HOLE", "PEBBLE", "PEBBLE_HOLE", "WATER_OPEN"):
        if bounds["WORLD_NEST_" + key] == nest:
            roles.append("nest." + key.lower())
    return roles


def art(out, records, registry):
    labels = defaultdict(list)
    for key, entry in registry["items"].items():
        for ref in entry["records"]:
            if ref["kind"] in (2, 7, 8, 9):
                labels[ref["database"], ref["kind"], ref["id"]].append(
                    dict(name=key, description=entry["role"],
                         **{k: v for k, v in ref.items() if k not in ("database", "kind", "id")}))
    unassigned = {(r["database"], r["kind"], r["id"]): r["reason"] for r in registry["unassigned"]}
    palette = bytes.fromhex(records["HCEGANT", 15, 0])
    directory = out / "art"
    directory.mkdir(exist_ok=True)
    entries, pictures = [], {}
    for key, value in records.items():
        db, kind, number = key
        if kind not in (2, 7, 8, 9) or (kind == 9 and db != "HCEGANT"):
            continue
        if kind == 9 and not isinstance(value, list):  # non-image layout tables
            continue
        stem = f"{db}-{kind}-{number}"
        info = dict(database=db, kind=kind, record=number, labels=labels[key])
        if key in unassigned:
            info["unassigned"] = unassigned[key]

        def save(filename, size, pixels, alpha=None):
            im = Image.frombytes("P", size, bytes.fromhex(pixels))
            im.putpalette(palette)
            im = im.convert("RGBA")
            if alpha is not None:
                im.putalpha(alpha)
            path = directory / (filename + ".png")
            im.save(path)
            return "art/" + path.name

        if kind == 9:
            bank = next(label["name"] for label in labels[key] if "tile" in label)
            for index, (pixels, mask, prefix) in enumerate(value):
                name = f"{stem}-{index:03}"
                alpha = Image.frombytes("L", (16, 16), bytes.fromhex(mask)).point(lambda n: n*255) if mask else None
                tile = dict(info, tile=index, width=16, height=16, roles=tile_roles(registry, bank, index),
                            path=save(name, (16, 16), pixels, alpha))
                if prefix:  # pre-EMS banks store an additional recolour plane
                    tile["recolorMask"] = save(name + "-mask", (16, 16), prefix.replace("01", "0f"))
                entries.append(tile)
            continue
        w, h, depth, pixels = value
        source = Image.frombytes("L", (w, h), bytes.fromhex(pixels))
        if kind == 8:
            # The shipped cursor pairs have zero XOR ink wherever AND preserves.
            mask = next(v for (d, k, i), v in records.items() if k == 7 and i == number)
            alpha = Image.frombytes("L", (w, h), bytes.fromhex(mask[3])).point(lambda n: 0 if n else 255)
            if any(a and b for a, b in zip(bytes.fromhex(mask[3]), bytes.fromhex(pixels))):
                raise ValueError(f"{stem}: cursor uses background XOR")
        else:
            alpha = source.point(lambda n: 0 if n == 255 else 255)
        if depth == 1:
            pixels = source.point(lambda n: 15 if n else 0).tobytes().hex()
        path = save(stem, (w, h), pixels, alpha)
        entries.append(dict(info, width=w, height=h, path=path))
        if kind == 2:
            pictures[number] = path
    write(out, "art/index", entries)
    return entries, pictures


def decoded(encoded):
    # Macintosh punctuation survives in the DOS data. Strip embedded control
    # runs as DisplayCard does. Balloons use a literal backslash-n.
    raw = re.sub(rb"\x00[\x00-\x1f]*", b"", bytes.fromhex(encoded))
    return raw.decode("mac_roman").replace("\r", "\n").replace("\\n", "\n").replace("\x7f", "")


def content(records, registry, pictures, lettering):
    items = registry["items"]
    lists, texts, titles, windows, menus, cards = {}, {}, {}, {}, {}, {}
    for (db, kind, number), value in records.items():
        if kind == 4:
            lists[number] = list(map(decoded, value))
        elif kind == 10:
            texts[number] = decoded(value)
        elif kind == 19:
            titles[number] = decoded(value).replace("_", " ")
        elif kind == 17:
            cards[number] = value
        elif kind == 0 and value:
            windows[number] = [decoded(s) for s in value if s]
        elif kind == 6:
            menus[number] = [[decoded(s).strip() for s in row] for row in value]

    glossary = {}
    help_art, help_text = {}, {}
    info = {}
    tutorial, messages, endings = [], {}, {}
    for key, item in items.items():
        if not item["records"]:
            continue
        ref = item["records"][0]
        number = ref["id"]
        if ref["kind"] == 2 and "help" in item["role"].lower():
            help_art[key] = pictures[number]
            if number in lettering:
                help_text[key] = lettering[number]
        if key.startswith("info.popup."):
            glossary[number] = texts[number]
        if ref["kind"] == 17:
            links, paragraphs, art_refs = [], [], []
            for chunk, semantic in zip(cards[number], item["chunks"], strict=True):
                if "picture" in chunk:
                    pic = chunk["picture"]
                    # Some shipped invisible hotspots reference absent pictures.
                    art_refs.append(dict(record=pic, path=pictures.get(pic), missing=pic not in pictures,
                                         requested=semantic["requested"], text=lettering.get(pic),
                                         targets=chunk["links"]))
                    for target in chunk["links"]:
                        if target == 1:
                            links.append(dict(kind="back"))
                        elif target < 0:
                            links.append(dict(kind="glossary", target=-target))
                        elif target in titles:
                            links.append(dict(kind="card", target=target, title=titles[target]))
                        else:
                            links.append(dict(kind="missing", target=target))
                for frame in chunk.get("frames", []):
                    paragraphs.append(texts[frame])
                    style = items.get(f"info.styled_text.{frame}")
                    if not style and frame != 865:
                        raise ValueError(f"unbound style for card frame {frame}")
                    runs = style["runs"] if style else []
                    for run in runs:
                        if "popup" in run:
                            links.append(dict(kind="glossary", target=run["popup"], frame=frame,
                                              start=run["start"]))
            info[number] = dict(name=key, title=titles[number], text="\n".join(paragraphs),
                                pictures=art_refs, links=links)
        if ref["kind"] != 4 or not key.startswith("strings."):
            continue
        mapping = item.get("mapping", {})
        name = key.removeprefix("strings.")
        pic = registry["bindings"][mapping.get("picture", "PIC_NONE")]["value"]
        entry = dict(record=number, name=name, lines=lists[number],
                     text=" ".join(s.strip() for s in lists[number]),
                     picture=pictures[pic] if pic and pic != 17014 else None)
        if pic == 17014:  # GiveLesson(11), absent from the shipped databases
            entry["missingPicture"] = pic
        if "lesson" in mapping:
            tutorial.append(dict(entry, step=mapping["step"], lesson=mapping["lesson"],
                                 condition=mapping.get("LessonTemp")))
        elif name in ("defeated_by_reds", "defeated_reds", "no_black_breeders", "full_game_won",
                      "humans_driven_out", "reds_eliminated_from_yard", "eliminate_reds_to_win",
                      "take_house_to_win"):
            endings[name] = entry
        elif number >= 10000 or "balloons" in name:
            messages[name] = entry
    tutorial.sort(key=lambda t: t["step"])
    # All strings, including unused alternatives and inline labels, remain
    # addressable even when the game has no semantic name for them.
    names = dict(games=lists[1001], views=lists[1000], stages=lists[1100], castes=lists[1101],
                 activities=lists[1102], loads=lists[1103], history=lists[1050],
                 behaviors=["Foraging", "Digging", "Nursing"],
                 casteAllocation=["Breeders", "Workers", "Soldiers"],
                 tools=["Inspect", "Wall", "Dig", "Ant", "Food", "Scent", "Kill", "Return to ant"])
    return dict(names=names, tutorial=tutorial, cards=info, glossary=glossary, bitmapText=lettering,
                help=dict(pictures=help_art, text=help_text, topics={i: glossary[i] for i in range(950, 963)}),
                prompts=lists[1010], warnings=lists[1020], messages=messages,
                ratings=lists[1900], endGame=endings, credits=lists[1700], score=lists[1800],
                menus=menus, windowLabels=windows, strings=lists, texts=texts)




def features(x, y, grass, house):
    # MakeMap, MakeHousePatch (core/src/map_patches.cpp). The transfer
    # dialog has a different boundary. Use the actual terrain selector.
    patch = 16*x + y
    if patch > 37:
        return ["yard"] + (["grass"] if grass[x] & (1 << y) else [])
    labels = {"MakeKitchenWall": "kitchen", "MakeSink": "sink", "FloorTiles": "tile",
              "CarpetFloorL": "carpet", "CarpetFloorR": "carpet", "MakePenny": "penny",
              "MakeClip": "paperclip", "FillMapLegs(2)": "legs", "FillMap(2)": "furniture",
              "FillMap(0)": "floor-0", "FillMap(3)": "carpet"}
    return ["house", *(labels[item] for item in house.get(str(patch), house["default"]))]


def patches(yard, grass, house):
    result = []
    for y in range(16):
        for x in range(12):
            strength = {color: yard[color + "_populations"][x][y] for color in COLORS}
            present = [color for color in COLORS if strength[color]]
            holder = "contested" if len(present) == 2 else present[0] if present else "empty"
            result.append(dict(x=x, y=y, holder=holder, strength=strength,
                               features=features(x, y, grass, house)))
    return result


def observations(raw, content, excluded, house):
    state = raw["snapshot"]
    state.pop("schema")
    state["phase"] = "pass_head"
    names = content["names"]
    game, player = state["game"], state["player"]
    game["name"] = names["games"][game["type"]]
    game["toolName"] = names["tools"][game["experiment_tool"]] if game["type"] == 3 else None
    game["subtypes"] = raw["subtypes"]
    game["viewport"] = raw["viewport"]
    # No calendar or second energy meter. GameTime counts DoAntSim calls
    # and MeHealth is the player's combined health/nutrition quantity.
    state["date"] = dict(unit="simulation steps", elapsed=state["clocks"]["game_time"])
    player["energy"] = player["health"]
    player["planeName"] = PLANES[player["plane"]-1]
    caste = player["caste"]
    player["casteName"] = names["castes"][caste]
    player["carrying"] = names["loads"][caste] if caste & 1 else None
    ants = [ant for plane in state["ants"].values() for ant in plane if ant]
    for color in COLORS:
        colony = state["colonies"][color]
        colony["castes"] = dict(zip(("brood", "workers", "soldiers", "males", "newQueens", "queens"),
                                     colony["population_by_caste"], strict=True))
        # Census slot zero combines the whole brood. MagnifyMenu uses
        # STR_EGG_STAGES to distinguish the live low-bit stages.
        stages = [0]*8
        for ant in ants:
            if ant["colony"] == color and ant["egg_age"] is not None:
                stages[ant["egg_age"]] += 1
        colony.update(stages=stages, eggs=sum(stages[:3]), larvae=sum(stages[3:6]),
                      pupae=sum(stages[6:]), queens=[a for a in ants if a["colony"] == color
                                                   and a["caste"] == 12])
        if player["colony"] == color and caste == 12 and player["mode"] == 0:
            colony["queens"].append(dict(plane=player["planeName"].replace("-", "_"),
                                         x=player["x"], y=player["y"], player=True))
    allocation = state["colonies"]["allocation"]
    for key in ("behavior", "caste"):
        allocation[key + "Display"] = dict(values=raw[key], percent=bool(raw[key+"Percent"]))
    state["history"]["series"] = [dict(label=names["history"][label], values=values)
                                  for label, values in raw["series"]]
    state["score"].update(total=raw["total"], components=raw["components"],
                          rating=content["ratings"][raw["rating"]], rated=game["type"] != 3)
    state["yard"]["patches"] = patches(state["yard"], raw["grass"], house)
    state["inspection"] = []
    for plane, x, y, terrain, *life in raw["inspection"]:
        sample = dict(plane=PLANES[plane-1], x=x, y=y, terrain=terrain)
        if life:
            value, table, index, mode, load = life
            sample.update(life=value, name=content["strings"][table][index],
                          activity=names["activities"][mode], carrying=names["loads"][load])
        state["inspection"].append(sample)
    messages = [content["strings"][table][index] for table, index in raw["messages"]]
    state["message"] = messages[0] if messages else None
    state["messages"] = list(dict.fromkeys(messages))
    state["available"] = raw["available"] | {cmd: False for cmd in excluded}
    return state


def export_state(out, tmp, name, scenario, raw, texts, excluded, house):
    state = observations(raw, texts, excluded, house)
    prefix = f"states/{name}"
    state.update(name=name, scenario=scenario, step=state["tick"], images={})
    scents = state["world"].pop("pheromones")["surface"]
    write(out, f"{prefix}/scents", dict(width=64, height=32, cellsPerSample=2, **scents))

    def store(key, image):
        path = f"{prefix}/{key}.png"
        image.save(out / path)
        state["images"][key] = path

    for key, size in raw["images"].items():
        pixels = (tmp / (key + ".rgba")).read_bytes()
        store(key, Image.frombytes("RGBA", tuple(size), pixels))
    write(out, f"{prefix}/state", state)
    print(f"{name}: {scenario} step {state['step']}", flush=True)


# Classic parser-blocking script, loaded before the prototype's own scripts.
# All paths resolve relative to kit.js, including pages in other directories.
LOADER = r"""(() => {
  const base = new URL(".", document.currentScript.src);
  const url = path => new URL(path, base).href;
  const states = NAMES;
  const files = ["art/index", "commands", "content",
                 ...states.flatMap(name => ["state", "scents"].map(k => "states/"+name+"/"+k))];
  for (const file of files)
    document.write('<script src="' + url(file + ".js") + '"></script>');
  const get = key => {
    const value = globalThis.SimAntData?.[key];
    if (!value) throw Error("Missing kit data: " + key);
    return value;
  };
  globalThis.SimAntKit = {
    states, url,
    get content() { return get("content"); },
    get commands() { return get("commands"); },
    get art() { return get("art/index"); },
    state(name) {
      const prefix = "states/" + name + "/";
      const data = get(prefix + "state");
      const images = Object.fromEntries(Object.entries(data.images).map(([k,p]) => [k,url(p)]));
      return {...data, images, scents: get(prefix + "scents")};
    }
  };
})();
"""


def executable(build):
    return build / "oracle" / ("design_export.exe" if os.name == "nt" else "design_export")


def build_kit(out, exe, states):
    package = Package()
    out.mkdir(parents=True, exist_ok=True)
    records, mapped, excluded = {}, set(), set()
    for db, kind, i, value in native(exe):
        if db == "command":
            mapped.add(value)
        elif db == "excluded":
            excluded.add(value)
        else:
            records[db, kind, i] = value
    registry = package.export("content")
    house = registry["items"]["terrain.house.objects"]["mapping"]["byPatch"]
    entries, pictures = art(out, records, registry)
    source = out / "bitmap-text.json"
    if not source.exists():
        source = DEFAULT / "bitmap-text.json"
    lettering = {}
    if source.is_file():
        lettering = {int(i): text for i, text in json.loads(source.read_bytes()).items()}
        if missing := lettering.keys() - pictures.keys():
            raise ValueError(f"{source}: unknown picture IDs {missing}")
        write(out, "bitmap-text", lettering)
    else:
        print(f"No {source}: bitmap lettering is available only in the original PNGs", file=sys.stderr)
    texts = content(records, registry, pictures, lettering)
    write(out, "content", texts)
    write(out, "commands", commands(package.export("commands"), mapped, excluded))
    print(f"{len(entries)} art entries, {len(mapped)} native commands, {len(excluded)} exclusions")
    print(", ".join(f"{len(texts[k])} {k}" for k in ("tutorial", "cards", "glossary", "strings", "texts")))
    scenarios = defaultdict(dict)
    for name, (scenario, step) in states.items():
        scenarios[scenario][step] = name
    for scenario, steps in scenarios.items():
        script = package.path("scenarios-v2", scenario + "/scenario.json")
        with tempfile.TemporaryDirectory(dir=out) as tmp:
            results = native(exe, script, tmp, *map(str, sorted(steps)))
            for step, raw in zip(sorted(steps), results, strict=True):
                if raw["snapshot"]["tick"] != step:
                    raise ValueError(f"{scenario}: expected step {step}")
                export_state(out, Path(tmp)/str(step), steps[step], scenario, raw, texts, excluded, house)
    (out / "kit.js").write_text(LOADER.replace("NAMES", json.dumps(list(states))), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path, nargs="?", default=DEFAULT)
    args = parser.parse_args()
    build_kit(args.out.resolve(), executable(ROOT / "build/check"), STATES)
