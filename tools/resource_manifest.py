"""Generate the size/FNV-1a-64 fixture from simant_recon/tools/formats.py.

Run with the path to formats.py. SIMANT_ASSETS overrides its sibling assets/.
Rows are database, kind, signed ID, decoded size and lowercase digest. External
rows use DECODED or FILE, filename and '-' in the first three columns. FILE
covers all locked inputs, including bytes with no decoded interpretation.

Canonical form (also resources/src/canonical.cpp), in index order:
* Integers are LE, signed words keep their bits. Counts/lengths are u16 unless
  specified. Byte arrays have no implicit length or terminator.
* WIN uses the unpacked header, slots and objects in layout order including
  payload, then a length and text after each text object. Special IDs retain
  their byte layouts. STRS is count and length-prefixed strings. MENU is the
  titles STRS then each item STRS. TEXT/CARDTITLE are just the decoded bytes.
* BITMAP is type, depth byte, five unknown bytes, width, height, raster, then
  row-major pixels (ff transparent). Cursors use width, height, planes byte,
  raster and pixels. PALETTE is count/type bytes, values and tail.
* HEXA uses words in table order, or stride then each tile's pixels, replace,
  prefix (absent masks omitted, one byte per sample). Opaque HEXA/FONT are raw.
* FONT is 13 words, image, locations and offset/widths, then per slot through
  the missing glyph: width, height and one byte per bit excluding row zero.
  The uninterpreted tail follows. CFG is display/mode/sound bytes and unread tail.
* PCM is delta table then expanded bytes. SONG is MIDI ID, transpose then
  seven remaining words. MIDI is format, division, track count, then per track
  u32 event count and events (u32 delta, status, meta byte iff FF, u32 data
  length, data). Running status is explicit.
* CARD and STYLE use layout order with LE fields (style position u32).
* The unshipped PATS consumer prefix is followed by inverted bytes and tail.
"""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]


def fnv1a64(data):
    h = 14695981039346656037
    for b in data:
        h = ((h ^ b) * 1099511628211) & 0xffffffffffffffff
    return h


def words(*values):
    return struct.pack(f"<{len(values)}H", *(v & 65535 for v in values))


def dword(value):
    return struct.pack("<I", value)


def strings(values):
    return words(len(values)) + b"".join(words(len(s)) + s for s in values)


def font(value):
    h, loc = value["header"], value["locations"]
    image = value["image"]
    out = bytearray(words(*h.values()) + image + words(*loc) + words(*value["offset_widths"]))
    for left, right in zip(loc, loc[1:]):
        out += words(right - left, h["fRectHeight"] - 1)
        for y in range(1, h["fRectHeight"]):
            for x in range(left, right):
                b = image[y * 2 * h["rowWords"] + x // 8]
                out.append((b >> (7 - x % 8)) & 1)
    return out + value["tail"]


def canonical(record, v):
    kind = record.kind
    if "unresolved" in v:
        if (record.database, kind, record.id) not in {
                ("SHARED", 9, 1001), ("SHARED", 11, 0), ("SHARED", 11, 1)}:
            raise ValueError(v["unresolved"])
        return v["data"]
    if kind == 0:
        if "counts" in v:
            return words(*v["counts"]) + v["unknown"]
        if "color_rows" in v:
            return b"".join(map(bytes, v["color_rows"]))
        if "purge_flags" in v:
            return bytes(v["purge_flags"])
        out = bytearray(v["header"] + v["pointer_slots"])
        for obj in v["objects"]:
            out += words(*obj["bounds"], *obj["layout"], *obj["operands"], *obj["modes"])
            out += bytes([obj["group"], obj["type"]]) + words(obj["size"], obj["flags"])
            out += bytes(obj["colors"]) + obj["payload"]
            if "text" in obj:
                out += words(len(obj["text"])) + obj["text"]
        return out
    if kind in (2, 7, 8):
        size = words(v["width"], v["height"])
        if kind == 2:
            prefix = words(v["type"]) + bytes([v["depth"]]) + v["prefix_unknown"] + size
        else:
            prefix = size + bytes([v["planes"]])
        return prefix + v["raster"] + bytes(255 if p is None else p for p in v["pixels"])
    if kind == 4:
        return strings(v["strings"])
    if kind == 5:
        return bytes(v["delta_table"]) + v["samples"]
    if kind == 6:
        return b"".join(map(strings, v["lists"]))
    if kind == 9:
        if "sine_q15" in v:
            return words(*v["sine_q15"])
        if "layouts" in v:
            return b"".join(words(*row) for row in v["layouts"])
        out = bytearray(words(v["stride"]))
        for tile in v["tiles"]:
            for key in ("pixels", "replace", "prefix"):
                out += bytes(tile[key] or [])
        return out
    if kind in (10, 19):
        return v["text"]
    if kind == 11:
        return font(v)
    if kind == 15:
        return bytes([v["count"], v["type"]]) + v["values"] + v["unknown"]
    if kind == 17:
        out = bytearray(words(*v["size"]))
        for c in v["chunks"]:
            out += c["tag"]
            if "picture" in c:
                out += words(c["picture"], *c["rect"], len(c["links"]))
                for link in c["links"]:
                    out += words(*link)
            else:
                out += words(*c["rect"], len(c["frames"]), *c["frames"])
        return out
    if kind == 18:
        return words(v["midi_id"], v["transpose"], *v["uninterpreted_words"])
    if kind == 20:
        out = bytearray(words(v["format"], v["division"], len(v["tracks"])))
        for track in v["tracks"]:
            out += dword(len(track))
            for e in track:
                out += dword(e["delta"])
                out.append(e["status"])
                if e["meta"] is not None:
                    out.append(e["meta"])
                out += dword(len(e["data"])) + e["data"]
        return out
    if kind == 21:
        out = bytearray(words(len(v["runs"])))
        for run in v["runs"]:
            out += dword(run["position"])
            out += words(*(run[k] for k in ("height", "ascent", "font", "face", "size",
                                            "red", "green", "blue")))
        return out
    if kind == 22:
        return record.payload[:2] + v["inverted"] + v["unknown"]
    raise ValueError(f"unhandled kind {kind}")


def manifest(f, assets):
    def row(key, data):
        return f"{key} {len(data)} {fnv1a64(data):016x}\n"

    inputs = json.loads((f.ROOT / "layout/oracle.lock.json").read_text())["inputs"]
    files = {}
    for name, info in sorted(inputs.items()):
        data = (assets / name).read_bytes()
        if len(data) != info["size"] or hashlib.sha256(data).hexdigest() != info["sha256"]:
            raise ValueError(f"{name} differs from oracle.lock.json")
        files[name] = data
    rows = []
    for db in ("HCEGANT", "SHARED", "SOUND"):
        for record in f.database(files[db + ".NDX"], files[db + ".DAT"], db):
            data = canonical(record, f.payload(record))
            rows.append(row(f"{db} {record.kind} {record.id}", data))
    if len(rows) != 840:
        raise ValueError(f"expected 840 records, got {len(rows)}")
    for n in range(1, 5):
        rows.append(row(f"DECODED FONT{n} -", font(f.font(files[f"FONT{n}"]))))
    cfg = f.config(files["SIMANT.CFG"])
    selectors = bytes([ord(cfg["display"]), cfg["mode"] & 255, cfg["sound"] & 255])
    rows.append(row("DECODED SIMANT.CFG -", selectors + cfg["unread"]))
    rows.extend(row(f"FILE {name} -", data) for name, data in files.items())
    return "".join(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("formats", type=Path, help="path to simant_recon/tools/formats.py")
    parser.add_argument("--out", type=Path, default=ROOT / "tests/resources/manifest.txt")
    args = parser.parse_args()
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("recon_formats", args.formats)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    assets = Path(os.environ.get("SIMANT_ASSETS", module.ROOT / "assets"))
    args.out.write_bytes(manifest(module, assets).encode("ascii"))


if __name__ == "__main__":
    main()
