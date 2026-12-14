"""Compile the artwork table without accessing any game data or Pillow."""
from pathlib import Path
import re
import sys

document = Path(__file__).resolve().parents[1] / "docs/windows-interface.md"
record = re.compile(r"([A-Z])(\d+)(?:/(\d+)\.(\d+))?(!?):(\d+)x(\d+)(?:\*(\d+))?(?:@(-?\d+),(-?\d+))?")


def mapping():
    text = document.read_text(encoding="utf8").split("| Identity | Windows records and states |")[1]
    seen = set()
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
        chosen = sides[["DOS", "Windows"].index(source)]
        if not chosen:
            raise ValueError(f"{name}: absent {source} artwork")
        yield name, *sides, chosen
    if not seen or len(seen) != text.split("\n##", 1)[0].count("| `"):
        raise ValueError("Incomplete artwork table")


def compile_table():
    for name, dos, _, chosen in mapping():
        for word in chosen:
            code, n, win, obj, inv, w, h, count, x, y = record.fullmatch(word).groups()
            key = record.fullmatch(dos[0])[2] if dos else n
            yield (f'{{"{name}", \'{code}\', {n}, {win or 0}, {obj or 0}, {int(bool(inv))}, '
                   f'{w}, {h}, {count or 1}, {x or 0}, {y or 0}, {key}}},\n')


if __name__ == "__main__":
    Path(sys.argv[1]).write_text("".join(compile_table()), encoding="ascii")
