"""Build the offline original-art contact sheets. See docs/design/original-art.md."""
from collections import defaultdict
import json
import os
from pathlib import Path
import re
import subprocess
from check import find

from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
os.chdir(root)
assets = Path(os.getenv("SIMANT_ASSETS", "D:/Prog/simant_recon/assets")).resolve()
windows = Path(os.getenv("SIMANT_WINDOWS_ASSETS", "D:/Prog/simantw_recon/assets")).resolve()
recon = Path(os.getenv("SIMANT_RECON", assets.parent))
work = root / "build/workers/catalogue"
out = root / "build/catalogue"
items = out / "items"
for folder in [work, items]:
    folder.mkdir(parents=True, exist_ok=True)
doc = json.loads((recon / "evidence/semantic/content/catalogue.json").read_text("utf8"))
catalogue = doc["items"]


def native():
    build = Path("build/product")
    if not (build / "CMakeCache.txt").exists():
        subprocess.run([find("cmake", "CMake/bin/cmake.exe"), "-S", ".", "-B", build, "-G", "MinGW Makefiles"], check=True)
    subprocess.run([find("cmake", "CMake/bin/cmake.exe"), "--build", build, "--target", "simant_render", "simant_engine", "-j4"], check=True)
    exe = work / "art_catalogue.exe"
    subprocess.run(["g++", "-std=c++20", "-Wall", "-Wextra", "-Iresources/include", "-Irender/include",
                    "-Iengine/include", "-Iresources/src", "tools/art_catalogue.cpp",
                    *[build / name / f"libsimant_{name}.a" for name in ("render", "resources", "engine", "core")],
                    "-o", exe], check=True)
    inputs = [f"{r['kind']} {r['id']}" for r in doc["unassigned"] if r["kind"] in (4, 10)]
    inputs.append("0 0")
    src = (recon / "src/graphics/balloons.c").read_text("latin1")
    for line in re.findall(r"g_1D.A\[16\] = \{(.*?)\}", src):
        inputs.extend(str(int(s, 0)) for s in line.split(","))
    for pair in catalogue["map.cells"]["mapping"]["highResolutionPairs"]:
        inputs.extend(map(str, pair))
    rc = (windows.parent / "src/resources/SIMANTW.RC").read_text("latin1")
    for name, file, number in re.findall(r'^"(\w+)" (?:ICON|CURSOR).*?"payloads/(R(\d+)\.\w+)"', rc, re.M):
        inputs.append(f"{int(number)} {file} {name}")
    with (work / "records.tsv").open("wb") as stream:
        report = subprocess.run([exe, assets, windows, recon / "build/workers/enhanced-style/assets/mac"], cwd=out, env=dict(os.environ, SIMANT_ASSETS=str(assets)),
                       input="\n".join(inputs).encode(), stdout=stream, stderr=subprocess.PIPE)
    (work / "records.log").write_bytes(report.stderr)
    print(report.stderr.decode(errors="replace"))
    report.check_returncode()


native()

roles = defaultdict(list)
windows_by_id = {}
for key, item in catalogue.items():
    for ref in item.get("records", []):
        roles[ref["database"], ref["kind"], ref["id"]].append(key)
        if key.startswith("window."):
            windows_by_id[ref["id"]] = item
unassigned = {(r["database"], r["kind"], r["id"]): r["reason"] for r in doc["unassigned"]}
tools = {5100 + n: k.removeprefix("EXP_TOOL_").lower().replace("_", " ")
         for k, n in catalogue["tools.experiment"]["mapping"]["tools"].items()}

records = (work / "records.tsv").read_text("latin1").splitlines()
pairs = {}
for line in records:
    if line.startswith("pair "):
        _, db, window, obj, selected, normal = line.split()
        pairs[db, int(selected)] = (int(normal), f"window {window} / object {obj}")
for db in ("WINGANT", "MWINNT"):
    # SetUserButton, DoBookMark and MapToolsMenu assign these at runtime.
    for n in range(16):
        pairs[db, 14473+n] = (14423+n, f"user button {n}")
    for n in range(7):
        pairs[db, 14557+n] = (14507+n, f"saved bookmark {n+1}")
        pairs[db, 14550+n] = (14500+n, tools[5100+n])
states = {}
for (db, selected), (normal, role) in pairs.items():
    # win_SetObjVisibleState tests selection bit 4. Offset 40 is selected,
    # offset 42 is normal, despite win_SetButtonBitmaps parameter names.
    states[db, normal] = (role+" up", normal, 0)
    states[db, selected] = (role+" selected", normal, 1)


def cursor_mask(db, n):
    if db == "WIN-SHARED":
        return db
    role = catalogue["cursor.default" if n == 0 else "cursor.wait"]
    return next(r["database"] for r in role["records"] if r["kind"] == 7)


def describe(db, k, n, variant, note):
    if (db, k, n) in unassigned:
        return "K-unassigned", "unassigned" + (" / "+note if note else "")
    if k == 6 and db == "SHARED":
        return "A-menus", note
    if db == "FONTRES":
        return "Win-fonts", "32-255 / "+note
    if variant.startswith("layer"):
        return "F-dialogs", catalogue[roles[db,k,n][0]]["role"]+" / "+variant
    if db == "SIMANT.HLP":
        return "Win-help", note
    if db == "SIMANTW":
        return "Win-icons", note
    if k == 15:
        return "I-palettes" if db == "HCEGANT" else "Win-palettes", note
    if db == "MAP":
        return "J-dithers", "map pair "+str(n)
    if k == 22:
        return "Win-patterns", ("yard" if n == 10000 else "DMPat")+" / "+variant
    if k == 11:
        return "H-fonts", ("reference BIOS" if db == "BIOS" else f"FONT{n}")+" / "+note
    if k == 9:
        if note:
            return "Win-fonts", note
        group = "house" if n == 9 else "yard" if n == 10 else "Life"
        if db != "HCEGANT":
            return "Win-banks", group+(" / "+variant if variant else "")
        if n >= 13:
            group += " surface" if n in (13, 15, 16, 17) else " nest"
            group += " compact " if n < 15 else " "+["black", "red", "player"][n % 3]
        return "G-banks", (group+" "+variant).strip()
    if k == 0:
        j, state = variant.split("-")
        w = windows_by_id[n]
        obj = int(re.match(r"\d+",j)[0])
        return "B-controls", f"{w['role']} / {w['objects'][obj]['role']} / {state}"
    if k == 8 and db == "WIN-SHARED":
        return "Win-icons", "unassigned / WIN-SHARED 7 AND + XOR"
    if k == 8:
        return "C-cursors", ("default" if n == 0 else "wait")+f" / {cursor_mask(db,n)} 7 AND + XOR"
    if k == 17:
        return "E-cards", note
    if k == 4:
        balloon = catalogue["text.rendering"]["mapping"]["balloon"]
        name = next(key for key, value in balloon["messages"].items() if value == n)
        clock = balloon["clock"].get(name.replace("_f", "F"))
        timing = f" / >{clock[0]}+S({clock[1]}) ticks" if clock else ""
        return "F-speech", name.replace("_", " ")+" / "+variant+timing
    matches = roles["HCEGANT", 2, n] or roles["SHARED", 2, n]
    name = matches[0] if matches else ""
    role = catalogue[name]["role"] if name else "unassigned"
    if name.startswith("info."):
        role = name.replace("info.", "card / ").replace("_", " ")
    if n in tools:
        role = "tool / "+tools[n]
    if n in (7000, 7001):
        role = "yard" if n == 7000 else "house"
    if n == 2000 and db in ("PICT", "MWINNT"):
        role = "title"
    if db not in ("HCEGANT", "SHARED") and n in (16210,16211,16212,9200,9201,9202,9203,12001,12002,12003):
        role = "payoff" if n >= 16210 else "spider dialog" if n >= 12001 else "antlion dialog"
    if n in (14300, 14301):
        role = ("yard" if n == 14300 else "map")+" ribbon"
    if name == "map.mower":
        role = "map mower"
    if db == "PICT":
        return "Mac-bitmaps" if k == 2 else "Mac-embedded", role
    if db in ("MWINNT", "WINGANT", "WIN-SHARED"):
        if (db, n) in states:
            return "Win-buttons-"+db, states[db, n][0]
        return "Win-"+db, role
    if variant.startswith("stride"):
        return "F-strides", f"heading {n-1000} / {variant}"
    if name.startswith("picture.tutorial"):
        return "E-tutorial", role
    if name.startswith("info."):
        return "E-illustrations", role
    if n in tools or n == 1400:
        return "B-tools", role
    if name.startswith(("spider.", "map.", "yard.")) and n < 9000 and n not in (7020,7021,7022):
        return "F-actors", role
    if n in (2000,2001,7000,7001,7003,7020,7021,7022,16100) or n >= 9000 and name.startswith(("picture.", "startup.")):
        return "D-pictures", role
    return "A-interface", role


index, groups = [], defaultdict(list)
lookup = {}
for line in records:
    if line.startswith(("pair ", "rect ", "card ")):
        continue
    db, k, n, variant, file, note = line.split("\t")
    k, n = int(k), int(n)
    section, role = describe(db, k, n, variant, note)
    with Image.open(items / file) as image:
        size = image.size
        empty = not image.getbbox()
        if empty and not (k == 9 and db in ("WINGANT", "MWINNT") and "tile" in variant):
            raise ValueError(f"Empty image {file}")
    entry = dict(database=db, kind=k, id=n, variant=variant, size=size, role=role,
                 file="items/"+file, section=section)
    if k == 0 and db == "HCEGANT" and note:
        entry["source_picture"] = int(note)
    if (db, k, n) in unassigned:
        entry["reason"] = unassigned[db, k, n]
    if k == 8 and db != "FONTRES":
        entry["mask"] = dict(database=cursor_mask(db,n), kind=7, id=n)
    if k == 9 and "tile" in variant:
        entry["tile"] = int(variant.split("tile")[1])
        if empty:
            entry["fully_masked"] = True
        entry["bank"] = "items/"+file.split("tile")[0].rstrip("-")+".png"
    elif section != "F-dialogs":
        groups[section].append(entry)
    index.append(entry)
    if (db, k, n, variant) in lookup:
        raise ValueError(f"Duplicate specimen {file}")
    lookup[db, k, n, variant] = entry
for (db, k, n), reason in unassigned.items():
    if (db, k, n, "") not in lookup:
        if (k, n) not in [(11, 0), (11, 1), (9, 1001)]:
            raise ValueError(f"Missing unassigned specimen {db} {k}/{n}")
        entry = dict(database=db, kind=k, id=n, size=None, role="unassigned", reason=reason,
                     file=None, section="K-unassigned")
        index.append(entry)
        groups["K-unassigned"].append(entry)

for (db, selected), (normal, _) in pairs.items():
    for n in (selected, normal):
        if (db, 2, n, "") not in lookup:
            raise ValueError(f"Missing button {db} 2/{n}")

ink, muted, paper = "#19242d", "#465360", "#e7e8e8"
font = ImageFont.truetype("segoeui.ttf", 17)
bold = ImageFont.truetype("segoeuib.ttf", 19)
title = ImageFont.truetype("segoeuib.ttf", 30)
mono = ImageFont.truetype("consola.ttf", 16)


def pixels(e):
    with Image.open(out / e["file"]) as image:
        return image.convert("RGBA")


def zoom(pic, scale):
    return pic.resize((pic.width*scale, pic.height*scale), Image.Resampling.NEAREST)


def block(pic, role, label, width=184):
    w = max(width, pic.width+24, int(mono.getlength(label))+26)
    lines = [""]
    for word in role.split():
        trial = (lines[-1]+" "+word).strip()
        if bold.getlength(trial) > w-20:
            lines.append(word)
        else:
            lines[-1] = trial
    h = pic.height+58+24*len(lines)
    cell = Image.new("RGB", (w, h), "#f8f8f7")
    draw = ImageDraw.Draw(cell)
    draw.rectangle((0, 0, w-1, pic.height+23), fill="#cbcdcf")
    cell.paste(pic, ((w-pic.width)//2, 12), pic)
    for i, line in enumerate(lines):
        draw.text((10, pic.height+28+i*24), line, font=bold, fill=ink)
    draw.text((10, h-24), label, font=mono, fill=muted)
    return cell


def caption(e):
    key = f"{e['database']} {e['kind']}/{e['id']}"
    if e.get("variant"):
        key += "."+e["variant"]
    return key+"  "+("x".join(map(str, e["size"])) if e["size"] else "opaque")


def panel(e):
    if not e["file"]:
        return block(Image.new("RGBA", (230, 32)), "unassigned / no traced decoder", caption(e))
    pic = pixels(e)
    if pic.height > 1000:
        columns = Image.new("RGBA", (4*pic.width, 486), "white")
        for j in range(4):
            columns.paste(pic.crop((0, 2+j*480, pic.width, 482+j*480)), (j*pic.width, 3))
        pic = columns
    if e["kind"] == 15:
        strip = Image.new("RGBA", (1176, 228), paper)
        d = ImageDraw.Draw(strip)
        for j in range(16):
            rgb = pic.getpixel((j, 0))[:3]
            x, y = j%8*147, j//8*114
            d.rectangle((x, y, x+140, y+62), fill=rgb)
            d.text((x, y+65), f"{j:02}  #{bytes(rgb).hex().upper()}", font=mono, fill=ink)
            d.text((x, y+85), str(rgb), font=mono, fill=muted)
        pic = strip
    else:
        pic = zoom(pic, 3 if max(pic.size) <= 144 or e["kind"] == 9 else 2)
    return block(pic, e["role"], caption(e))


def strip(entries, role, label, scale=3):
    frames = [zoom(pixels(e), scale) for e in entries]
    pic = Image.new("RGBA", (sum(p.width+8 for p in frames), max(p.height for p in frames)))
    x = 4
    for p in frames:
        pic.alpha_composite(p, (x, (pic.height-p.height)//2))
        x += p.width+8
    return block(pic, role, label)


def panels(section, entries):
    if section == "Win-icons":
        ants = [e for e in entries if re.fullmatch("ANT[0-7]", e["role"])]
        for e in entries:
            if e is ants[0]:
                yield strip(ants, "ANT0-7 / MYTIMERFUNC uses SRand1(7) while running",
                            "SIMANTW 3/9-16  32x32"), ants
            elif e not in ants:
                yield panel(e), [e]
    elif section == "B-controls" or section.startswith("Win-buttons"):
        def order(e):
            if section == "B-controls":
                j, state = e["variant"].split("-")
                return e["id"], j.zfill(3), state != "up"
            return states[e["database"], e["id"]][1:]
        ordered = sorted(entries, key=order)
        for a,b in zip(ordered[::2], ordered[1::2], strict=True):
            if order(a)[:-1] != order(b)[:-1]:
                raise ValueError(f"Unpaired controls {a} {b}")
            yield strip([a,b], a["role"]+" / "+b["role"].split()[-1],
                        caption(a)+"  "+str(b["id"] if section.startswith("Win") else b["variant"])), [a,b]
    elif section == "F-strides":
        for d in range(8):
            yield strip(entries[8*d:8*d+8], f"Spider / heading {d} / MoveSpider +1 wander, +2 chase, reverse subtracts",
                        f"HCEGANT 2/{1000+d} + legs and palps  80x80  phases 0-7", 2), entries[8*d:8*d+8]
    else:
        for e in entries:
            yield panel(e), [e]


def sheets(section, blocks):
    # Shelf packing preserves reading order, especially for paired controls.
    width, limit, gap = 2140, 2470, 14
    count, row, height = 0, [], 0
    page = Image.new("RGB", (width, limit), paper)
    x, y = 24, 84

    def save():
        name = f"{section}-{count+1:02}.png"
        d = ImageDraw.Draw(page)
        d.rectangle((0, 0, width, 63), fill=ink)
        d.text((24, 10), f"SimAnt    /    {section.replace('-', '   ')}    /    {count+1:02}", font=title, fill="white")
        d.text((width-26, 22), "DATABASE   KIND / ID.VARIANT    NATIVE PIXELS", font=mono, fill="white", anchor="ra")
        page.crop((0, 0, width, y+height+24)).save(out/name)
        for entry in row:
            entry["sheet"] = name

    for block_image, members in blocks:
        if block_image.width+48 > width or block_image.height+108 > limit:
            raise ValueError(f"Oversize {section} {block_image.size}")
        if x+block_image.width+24 > width:
            y += height+gap
            x, height = 24, 0
        if y+max(height,block_image.height)+24 > limit:
            save()
            count += 1
            page = Image.new("RGB", (width, limit), paper)
            x, y, height, row = 24, 84, 0, []
        page.paste(block_image, (x, y))
        x += block_image.width+gap
        height = max(height, block_image.height)
        row.extend(members)
    save()
    print(section, count+1, "sheets")


def sequences():
    def frames(label, ids, bank=None):
        keys = [("HCEGANT", 9, bank, f"tile{n}") if bank else ("HCEGANT", 2, n, "") for n in ids]
        entries = [lookup[key] for key in keys]
        prefix = f"HCEGANT 9/{bank} 16x16 / " if bank else "HCEGANT 2 / "
        sizes = " ".join(dict.fromkeys(f"{e['size'][0]}x{e['size'][1]}" for e in entries))
        suffix = "" if bank else " / "+sizes
        return strip(entries, label, prefix+" ".join(map(str, ids))+suffix), []

    ground = catalogue["terrain.yard.objects"]["mapping"]
    for n, colour in enumerate(("black", "red", "player")):
        yield frames(colour+" worker / headings 0-7, pose follows direction", range(16, 24), 15+n)
    yield frames("Brood / Cycle & 127 = 0, fast brood & 31", range(1,8), 15)
    yield frames("Player birth / 10 Mac ticks between later stages, interruptible", range(1,8), 17)
    yield frames("Fight / S(7) each call, winner on S(16) = 0", range(112,119), 15)
    yield frames("Player fight / S(8), > 6 Mac ticks after first", range(112,120), 17)
    yield frames("Rain / advance each active yard drop per pass, relocate after 119", ground["rain"], 10)
    yield frames("Sowbug / headings, odd Cycle, skip on S(4) = 0", ground["sowByHeading"], 10)
    for j,d in enumerate(ground["PillDir"]):
        yield frames(f"Caterpillar {d} / head, body, moving segment / phase 4..0, odd Cycle",
                     [ground[k][j] for k in ("pillarHead", "pillarBody", "pillarMovingSegment")], 10)
    lion = ground["lionCycle"]
    yield frames("Antlion / wait, start, hold choices on odd counts, retract, killed",
                 [lion["wait"], *lion["start"], *lion["hold"]["oddAfterDecrement"], *lion["retract"], lion["killed"]], 10)
    yield frames("Spider dying / countdown 500, change on S(1000) < remaining, omit 1 at 400", range(1050,1054))
    yield frames("Map spider / headings", range(1100,1108))
    yield frames("Map foot / BoyDir or indoor frameDir", range(1200,1204))
    yield frames("Map mower / BoyDir parity while mowing", [1210,1211])
    yield frames("Bird / enter 0 then alternate each DoSimYard", [1250,1251,1250])
    yield frames("Cat east / accepted moves, repeat last two", [1300,1301,1302])
    yield frames("Cat west / accepted moves, repeat last two", [1303,1304,1305])
    yield frames("Cat sitting / CatCycle +2, leaves above 30", [1310,1311,1312])
    yield frames("Cat state 3 / hide at frame 30", range(1320,1330))
    yield frames("Mower / parked, BoyFrame 103-105, 109-111", range(8800,8803))
    human = catalogue["yard.human"]["mapping"]
    dog = catalogue["yard.dog"]["mapping"]
    for action in ("walk", "mow"):
        for direction, order in zip(human["outsideDirections"], human[action], strict=True):
            yield frames(f"Human {action} {direction} / YardCycle mod 4, only phase 0 with foot",
                         [8000+n for n in order])
    for j, order in enumerate(dog["byDirection"]):
        yield frames(f"Dog direction {j} / YardCycle mod {len(order)}", [8500+n for n in order])
    tables = doc["tables"]
    for node, (table, _, _) in human["indoors"].items():
        length = tables["nodeLen"]["indices"][int(node)]+1
        yield frames(f"House node {node} / NodeCnt 0-{length-1}",
                     [8000+n for n in tables[table]["indices"][:length]])
    yield frames("House exits / nodes 32-34, 36-38, hidden at 30,31,35",
                 [8000+n for n in tables["outF"]["indices"] if n >= 0])


def dialogs():
    for base, order, label in [
        (9110, [0,1], "Eating / myDelay(45) before and after overlay"),
        (9200, [0,1,2,3,2], "Antlion / 30 Mac ticks, repeat layers 2 and 3 up to 300"),
        (12000, [0,2,3,2,1], "Spider / 8 Mac ticks, repeat overlays until dismissed"),
        (16200, [0,2,3,1], "Payoff / start after 30, every 8 Mac ticks, deadline 600"),
    ]:
        entries = [lookup["HCEGANT", 2, base, f"layer{j}" if j else ""] for j in order]
        overlays = [base+(9 if base == 16200 else 0)+j for j in order[1:]]
        yield strip(entries, label, caption(entries[0])+" / overlays "+" ".join(map(str, overlays)), 2), entries[1:]


sheets("F-sequences", sequences())
sheets("F-dialogs", dialogs())
for section, entries in sorted(groups.items()):
    print(len(entries), section)
    sheets(section, panels(section, entries))
sheets_by_file = {e["file"]: e["sheet"] for e in index if "sheet" in e}
for entry in index:
    if "bank" in entry:
        entry["sheet"] = sheets_by_file[entry["bank"]]
    if "sheet" not in entry:
        raise ValueError(f"Missing sheet for {entry}")

# Cross-check source coverage and native dimensions against the semantic export.
for ref in [*doc["unassigned"], *(r for v in catalogue.values() for r in v.get("records", []))]:
    if "raster" not in ref:
        continue
    db, k, n = ref["database"], ref["kind"], ref["id"]
    if k == 7:
        db, k = "HCEGANT", 8
    variant = ("black" if n in (13, 14) else "")+"tile0" if k == 9 else ""
    actual = lookup[db, k, n, variant]
    if "size" in ref["raster"] and list(actual["size"]) != ref["raster"]["size"]:
        raise ValueError(f"Raster size mismatch {ref}")
(out / "index.json").write_text(json.dumps(index, indent=2, ensure_ascii=False), "utf8")


from art_compare import compare
from art_mapping import mapping

compare(out, index, records, mapping())
