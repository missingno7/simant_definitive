"""Generate docs/stops.md, or check tags and the committed inventory with --check.

Place a single // stop: invalid, host, excluded ID or missing QUESTION immediately
above each construction, factory return or detail::fault call. Mark each test of
g.effects with // sink: native, dispatch or only DESCRIPTION. Use // sink: command
DESCRIPTION on command arms that consist solely of an unguarded effect call.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "docs/stops.md"
CLASSES = {"invalid": "Invalid input", "excluded": "Excluded by the reconstruction",
           "missing": "Not implemented", "host": "Host value"}


def reconstruction():
    # Linked worktrees on the development machine have no sibling checkout.
    sibling = ROOT.parent / "simant_recon"
    local = Path("D:/Prog/simant_recon")
    return local if not sibling.is_dir() and local.is_dir() else sibling


def handoff():
    return Path(os.environ.get("SIMANT_HANDOFF", reconstruction() / "build/current/handoff"))


def pinned_export(package, lock, name):
    raw = (package / "manifest.json").read_bytes()
    manifest = json.loads(raw)
    if (sha256(raw).hexdigest() != lock["manifest_sha256"] or
            any(lock[k] != manifest[k] for k in ("git_revision", "format_version"))):
        raise ValueError(f"{package} does not match recon.lock.json")
    path = package / "export" / name
    data = path.read_bytes()
    if sha256(data).hexdigest() != manifest["components"]["export"]["files"][path.name]:
        raise ValueError(f"{path} does not match the pinned manifest")
    return json.loads(data)


def exclusions(package, lock):
    return {e["id"] for e in pinned_export(package, lock, "contracts.json")["edge_cases"] if e["verdict"] == "excluded"}


# Tokenize the C++ spellings used in core. Strings and comments are atomic so
# braces, calls and tags inside them never affect the scope or site count.
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|R"(\w*)\(.*?\)\1"|"(?:\\.|[^"\\])*"|'
                   r"'(?:\\.|[^'\\])*'|\w+|::|->|\S", re.S)
TAG = re.compile(r"//\s*(stop|sink):\s*(.*)")
CONTROL = {"if", "while", "for", "switch", "catch", "requires"}


def scan(path, source, excluded, effects=None):
    annotations = defaultdict(list)
    tags, tokens, lines, offsets = {}, [], [], []
    line, last = 1, 0
    for m in TOKEN.finditer(source):
        line += source.count("\n", last, m.start())
        last = m.start()
        word = m[0]
        if tag := TAG.fullmatch(word):
            tags[line] = tag.groups()
        elif effects is not None and re.match(r"//\s*effect:", word):
            annotations[len(tokens)].append((line, word))
        elif not word.startswith(("//", "/*")):
            tokens.append(word)
            lines.append(line)
            offsets.append(m.start())

    # Match delimiters once, for both function signatures and complete messages.
    pairs, stack = {}, []
    for i, t in enumerate(tokens):
        if t in ("(", "{", "["):
            stack.append(i)
        elif t in (")", "}", "]"):
            if not stack or tokens[stack[-1]] != {")": "(", "}": "{", "]": "["}[t]:
                raise ValueError(f"{path}:{lines[i]}: unmatched {t}")
            start = stack.pop()
            pairs[start] = i
            pairs[i] = start
    if stack:
        raise ValueError(f"{path}:{lines[stack[-1]]}: unclosed delimiter")

    def take(kind, i):
        n = lines[i]
        key, value = tags.pop(n - 1, (None, None))
        if key != kind:
            raise ValueError(f"{path}:{n}: missing // {kind}: tag")
        category, _, detail = value.partition(" ")
        return category, detail.strip()

    def expression(start, end):
        return " ".join(line.strip() for line in source[offsets[start]:offsets[end]].splitlines())

    scopes = []
    function = ""
    factory = False
    for i, t in enumerate(tokens):
        for number, comment in annotations.pop(i, ()):
            if not function or t == "}":
                raise ValueError(f"{path}:{number}: misplaced effect")
            effects.append((path, number, function, comment))
        if t == "{":
            scopes.append((function, factory))
            # Skip qualifiers, including trailing return types on lambdas.
            j = i - 1
            while j >= 0 and tokens[j] not in (";", "{", "}", ")", "]"):
                j -= 1
            if j < 0 or tokens[j] not in (")", "]"):
                continue
            end = pairs[j] - 1 if tokens[j] == ")" else j
            if tokens[end] == "]":
                capture = pairs[end]
                if tokens[capture - 1] == "=":
                    name = tokens[capture - 2]
                elif end != j:
                    name = f"lambda at line {lines[end]}"
                else:
                    continue
                function = (function + "::" if function else "") + name
                factory = "->" in tokens[j+1:i] and tokens[i-1] == "Fault"
            elif tokens[end] not in CONTROL and re.fullmatch(r"\w+", tokens[end]):
                start = end
                while start >= 2 and tokens[start-1] == "::":
                    start -= 2
                function = "".join(tokens[start:end+1])
                factory = tokens[start-1] == "Fault" or ("->" in tokens[j+1:i] and tokens[i-1] == "Fault")
            continue
        if t == "}":
            function, factory = scopes.pop()
            continue

        location = f"{path}:{lines[i]}"
        if t == "effects" and tokens[i-2:i] == ["g", "."] and tokens[i+1] != "->":
            kind, note = take("sink", i)
            if kind in ("native", "dispatch") and not note:
                continue
            if kind != "only" or not note:
                raise ValueError(f"{location}: invalid sink classification")
            yield "only", path, lines[i], function, note, ""
            continue
        if t == "effect" and tokens[i+1] == "(" and lines[i]-1 in tags:
            kind, note = take("sink", i)
            if kind != "command" or not note:
                raise ValueError(f"{location}: expected sink command description")
            yield "command", path, lines[i], function, note, ""
            continue

        if factory and t == "return":
            end = tokens.index(";", i)
            if "Fault" in tokens[i:end]:
                continue  # explicit construction below
            message = expression(i+1, end)
        elif t == "Fault" or (t == "fault" and tokens[i-1] == "::"):
            if tokens[i-1] in ("struct", "class", "->"):
                continue
            start = i + 1
            if tokens[start].isidentifier():
                start += 1  # named instance or function returning Fault
                if tokens[start] == "(" and (not function or tokens[pairs[start]+1] in ("{", "const", "noexcept")):
                    continue
            if tokens[start] in ("(", "{"):
                message = expression(start+1, pairs[start])
            elif tokens[start] == "=":
                end = tokens.index(";", start)
                if "Fault" in tokens[start:end]:
                    continue
                message = expression(start+1, end)
            else:
                continue  # type reference
            if tokens[i-1] in ("throw", "return"):
                i -= 1
        else:
            continue
        if not function:
            raise ValueError(f"{location}: cannot identify enclosing function")
        kind, note = take("stop", i)
        if kind == "excluded":
            if not note or (excluded is not None and note not in excluded):
                raise ValueError(f"{location}: no pinned excluded edge case {note!r}")
        elif kind == "missing":
            if not note.endswith("?"):
                raise ValueError(f"{location}: missing reconstruction question")
        elif kind not in CLASSES or note:
            raise ValueError(f"{location}: invalid stop classification {kind} {note}")
        yield kind, path, lines[i], function, message, note
    if annotations:
        raise ValueError(f"{path}: trailing effect annotation")
    if tags:
        raise ValueError(f"{path}:{min(tags)}: unused annotation")


def inventory(excluded):
    rows = defaultdict(list)
    ids = set()
    for folder in ("core/include", "core/src", "engine/include", "engine/src", "reference/include", "reference/src"):
        for file in sorted((ROOT / folder).rglob("*")):
            if not file.is_file():
                continue
            relative = file.relative_to(ROOT).as_posix()
            for kind, path, line, fn, message, note in scan(relative, file.read_text(encoding="utf-8"), excluded):
                link = f"[{path}:{line}](../{path}#L{line})"
                if kind in CLASSES:
                    message = f"`{message}`"
                if kind == "excluded":
                    ids.add(note)
                    note = f"`{note}`"
                cells = [link, f"`{fn}`", message]
                if note:
                    cells.append(note)
                rows[kind].append("| " + " | ".join(c.replace("|", r"\|") for c in cells) + " |")
    return rows, ids


def render(rows, ids, lock):
    total = sum(len(rows[k]) for k in CLASSES)
    # A checkout without the private handoff can check the last verified ID set
    # against the same pin. Only a verified package can regenerate this stamp.
    stamp = sha256(json.dumps([lock, sorted(ids)], sort_keys=True).encode()).hexdigest()
    out = ["<!-- Generated by python tools/stops.py. Edit the tags in core, engine and reference, then regenerate. -->",
           f"<!-- Pinned exclusion set: {stamp} -->",
           "# Core, engine and reference stops", "",
           f"{total} sites, counting the shared throw in `detail::fault` and its call sites separately.",
           "Messages show the source expression so variable parts stay visible.", "",
           "| Class | Sites |", "|---|---:|"]
    for k, title in CLASSES.items():
        out.append(f"| [{title}](#{title.lower().replace(' ', '-')}) | {len(rows[k])} |")

    def section(key, title, labels, description):
        out.extend(["", f"## {title}", "", description, ""])
        if not rows[key]:
            out.append("None.")
            return
        out.extend([f"| Site | Enclosing function | {labels} |", "|---|---|" + "---|" * (labels.count("|") + 1)])
        out.extend(rows[key])

    section("invalid", CLASSES["invalid"], "Message",
            "Includes malformed state, missing resources or call inputs, and commands outside their session phase. "
            "The logical-v2 profile also bounds each pass and requires a nonzero first-step seed.")
    section("excluded", CLASSES["excluded"], "Message | Record ID",
            "Each record has verdict `excluded` in the pinned export’s `contracts.edge_cases`. "
            "Some direct calls within the same record are implemented, including smoothing at row −1.")
    section("missing", CLASSES["missing"], "Message | Question for simant_recon",
            "These guards stop a repeated search or recursive retry. The original has no known successful "
            "continuation here. The pinned `S.zero` record is reachable. "
            "The product applies [D15](engine.md) to zero yard seeds and recursive exit retries.")
    section("host", CLASSES["host"], "Message",
            "Missing BIOS, clock or input observations. A running session supplies logical inputs.")
    out.extend(["", "# Effect sink review", "",
                "The scanner checks each test of `g.effects`. A `native` tag marks a logical implementation "
                "and `dispatch` marks the sink interface itself. The tables list the paths with no corresponding "
                "core operation. A function may still do other work."])
    section("only", f"Sink-only branches ({len(rows['only'])})", "Operation",
            "The guarded part has no native branch.")
    section("command", f"Effect-only commands ({len(rows['command'])})", "Operation",
            "These command arms call `effect` directly. The app handles their presentation in "
            "[main.cpp](../app/main.cpp). Audio calls already reach native playback.")
    return "\n".join(out) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="reject stale documentation without writing it")
    args = parser.parse_args()
    try:
        package = handoff()
        lock = json.loads((ROOT / "recon.lock.json").read_bytes())
        if args.check and "SIMANT_HANDOFF" not in os.environ and not package.exists():
            print("stops: no handoff, checking the previously verified exclusion set and pin")
            excluded = None
        else:
            excluded = exclusions(package, lock)
        rows, ids = inventory(excluded)
        content = render(rows, ids, lock)
        if args.check:
            if not DOC.exists() or DOC.read_text(encoding="utf-8") != content:
                raise ValueError("docs/stops.md is stale. Run python tools/stops.py")
        else:
            DOC.write_text(content, encoding="utf-8", newline="\n")
        print("stops:", ", ".join(f"{len(rows[k])} {title.lower()}" for k, title in CLASSES.items()))
    except (ValueError, KeyError, OSError) as exc:
        sys.exit(f"stops: {exc}")


if __name__ == "__main__":
    main()
