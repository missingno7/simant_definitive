"""Compile the artwork table without accessing any game data or Pillow."""
from collections import defaultdict
from pathlib import Path
import re
import sys

# Win16 system index -> HCEGANT 15/0 slot, shared with the PNG survey.
vga_slots = (15, 3, 9, 11, 6, 5, 7, 13, 12, 3, 8, 1, 6, 4, 7, 0)
document = Path(__file__).resolve().parents[1] / "docs/windows-interface.md"
reference = re.compile(r"([A-Z])(\d+)(?:/(\d+)\.(\d+))?(?:\+D(\d+))?([!~]?)")
record = re.compile(reference.pattern +
                    r":(?P<width>\d+)x(?P<height>\d+)(?:\*(\d+))?(?:@(-?\d+),(-?\d+))?")


def mapping():
    text = document.read_text(encoding="utf8").split("| Identity | Windows records and states |")[1]
    seen = set()
    palettes = {}
    for line in text.splitlines()[2:]:
        if not line:
            break
        _, name, win, dos, _, source, _, end = map(str.strip, line.split("|"))
        name = name.strip("`")
        if end or not re.fullmatch(r"[a-zA-Z0-9.]+", name) or name in seen:
            raise ValueError(f"Invalid or duplicate artwork identity in {line}")
        seen.add(name)
        sides = []
        for field in (dos, win):
            values = [] if field == "-" else field.split()
            for word in values:
                if not record.fullmatch(word):
                    raise ValueError(f"{name}: invalid artwork record {word}")
            sides.append(values)
        policy = {"DOS": "dos", "Windows": "native", "Windows/VGA": "vga"}[source]
        chosen = sides[int(policy != "dos")]
        if any((word[0] in "DSKTCFV") != (policy == "dos") for word in chosen):
            raise ValueError(f"{name}: {source} disagrees with source bank")
        if policy == "vga" and name != "lesson.foodKey" and any(word[0] not in "WH" for word in chosen):
            raise ValueError(f"{name}: no system palette for remapping")
        if not chosen:
            raise ValueError(f"{name}: absent {source} artwork")
        for word in chosen:
            bank = record.fullmatch(word).group(1, 2)
            if palettes.setdefault(bank, policy) != policy:
                raise ValueError(f"{name}: inconsistent palette for {word}")
        yield name, *sides, chosen, policy
    if not seen or len(seen) != text.split("\n##", 1)[0].count("| `"):
        raise ValueError("Incomplete artwork table")


def compile_table():
    for name, dos, _, chosen, policy in mapping():
        for word in chosen:
            code, n, win, obj, stamp, inv, w, h, count, x, y = record.fullmatch(word).groups()
            if stamp and (code != "D" or not obj or inv == "~"):
                raise ValueError(f"{name}: tool stamp requires a DOS well and index press")
            press = "rgb" if inv == "~" or (inv and code == "W") else "index" if inv else "none"
            key = record.fullmatch(dos[0])[2] if dos else n
            yield (f'{{"{name}", \'{code}\', {n}, {win or 0}, {obj or 0}, {stamp or 0}, Press::{press}, '
                   f'{w}, {h}, {count or 1}, {x or 0}, {y or 0}, {key}, ArtSource::{policy}}},\n')


def dependencies():
    """Group identities by purpose, then by native pixel sizes in state order."""
    groups = {
        "Windows-only control art": {
            "ribbon": "Ribbon bases, readouts and assignment menu. Required for this layout",
            "button": "Assignable keys and bookmark states. Required for these controls",
            "assign": "Slot action rows. Without them, no reassignment",
            "count": "Count fields. Simple inset wells would do",
            "gauge": "Health and warning bars. Simple wells would do",
            "population": "Population bars. Simple wells would do",
            "property": "Yard message surround. A plain well would do",
        },
        "Help illustrations": {"help": "Topic figures and linked plates. Text alone loses the illustrated targets"},
        "Cards": {"info": "Missing drawings and link labels. Omitting them leaves invisible targets",
                  "card": "Completed pages. Without them these articles would be incomplete"},
        "Cursors": {"cursor": "Help and experiment pointers. Own pointers could replace them"},
        "Other": {"icon": "Application and minimized states. Generic window icon would do",
                  "font": "Fixed faces. Live text can run without them",
                  "lesson": "Ribbon examples and food key. Lessons would lose these figures",
                  "spare": "Unused variants. No effect on play"},
    }
    sizes = defaultdict(lambda: defaultdict(list))
    files = set()
    for name, _, _, chosen, policy in mapping():
        if policy == "dos":
            continue
        family, suffix = name.split(".", 1)
        dimensions = []
        for word in chosen:
            match = record.fullmatch(word)
            dims = "x".join(match.group("width", "height"))
            if dims not in dimensions:
                dimensions.append(dims)
            files.add(dict(W="WINGANT", M="MWINNT", A="SHARED", P="SHARED", H="SIMANT.HLP",
                           I="SIMANTW.EXE", R="SIMANTW.EXE", G="FONTRES.FON")[word[0]])
        sizes[family]["/".join(dimensions)].append(suffix)
    rows = []
    total = 0
    for group, uses in groups.items():
        count = sum(len(names) for family in uses for names in sizes[family].values())
        rows.append(f"**{group} ({count})**")
        total += count
        for family, use in uses.items():
            items = [f"{size} `{', '.join(names)}`" for size, names in sizes.pop(family).items()]
            if items:
                rows.append(f"* `{family}.` {use}. " + " / ".join(items))
        rows.append("")
    if sizes:
        raise ValueError(f"Unclassified Windows dependencies: {list(sizes)}")
    paths = [file + ("" if "." in file else ".NDX + " + file + ".DAT") for file in sorted(files)]
    yield f"**{total} identities require Windows data.** Files are " + ", ".join(paths) + "."
    yield "The two ribbon bases and configurable keys are essential. Dropping Windows would"
    yield "also remove menu and layout data, Help and linked card content. Both editions stay required."
    yield "Each bullet gives a prefix, purpose, impact of removal and suffixes by size in pixels."
    yield "A slash separates different sizes within one sequence. Counts include unused variants."
    yield ""
    yield from rows


def update_dependencies():
    text = document.read_text(encoding="utf8")
    start = text.index("<!-- art_mapping:begin -->") + len("<!-- art_mapping:begin -->")
    end = text.index("<!-- art_mapping:end -->", start)
    updated = text[:start] + "\n" + "\n".join(dependencies()) + "\n" + text[end:]
    if updated != text:
        document.write_text(updated, encoding="utf8", newline="\n")


if __name__ == "__main__":
    if sys.argv[1:] == ["--dependencies"]:
        update_dependencies()
        sys.exit()
    Path(sys.argv[2]).write_text(", ".join(map(str, vga_slots)), encoding="ascii")
    Path(sys.argv[1]).write_text("".join(compile_table()), encoding="ascii")
