"""Regenerate tests/core/num_*.txt with python tools/num_oracle.py PATH_TO_SIMANT_RECON.

Requires recon's toolchain, locked executable, period LIBH and Unicorn. Each
function returns unsigned long so DX:AX captures all bits, including the sign
extension of a negative byte or word. Only numeric observations leave build/.
"""
import argparse
from itertools import product
from pathlib import Path
import random
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
TYPES = dict(i8="signed char", u8="unsigned char", i16="int", u16="unsigned",
             i32="long", u32="unsigned long")
OPS = "+ - * / % & | ^ << >>".split()
CONVERSIONS = ("to", "cast")
SEED = 0x600A
LIBH_SHA256 = "a4492e8f63da409d949643fd448f29e65e2cc9a8f2deea977372177bbe0ad818"


def probes():
    for a, ta in TYPES.items():
        for op in ("+", "-", "~", "!", "++", "--"):
            yield (a, op, "-"), f"{ta} x", f"return {op}x;"
        for op in ("++", "--"):
            yield (a, "post" + op, "-"), f"{ta} x", f"return x{op};"
        yield (a, "char", "-"), f"{ta} x", "return (char)x;"
        for b, tb in TYPES.items():
            yield (a, "to", b), f"{ta} x", f"{tb} y = x; return y;"
            yield (a, "cast", b), f"{ta} x", f"return ({tb})x;"
            args = f"{ta} x, {tb} y"
            for op in OPS + "== != < <= > >= && ||".split():
                yield (a, op, b), args, f"return x {op} y;"
            for op in OPS:
                yield (a, op + "=", b), args, f"x {op}= y; return x;"


def limits(t):
    bits = int(t[1:])
    low = -(1 << (bits - 1)) if t.startswith("i") else 0
    return low, low + (1 << bits) - 1


def edges(t):
    lo, hi = limits(t)
    if lo < 0:
        return [lo, lo + 1, -2, -1, 0, 1, 2, hi - 1, hi]
    sign = 1 << (int(t[1:]) - 1)
    return [0, 1, 2, sign - 1, sign, sign + 1, hi - 1, hi]


def operands(a, op, b):
    # Reuse the same random pairs across operators, including compound forms.
    rng = random.Random(SEED)
    if b == "-" or op in CONVERSIONS:
        values = edges(a) + [rng.randint(*limits(a)) for _ in range(16)]
        return [(x, 0) for x in dict.fromkeys(values)]
    pairs = list(product(edges(a), edges(b)))
    pairs += [(rng.randint(*limits(a)), rng.randint(*limits(b))) for _ in range(16)]
    if op.startswith(("<<", ">>")):
        width = 32 if a.endswith("32") else 16
        pairs += [(rng.randint(*limits(a)), n) for n in range(width)]
        lo, hi = limits(b)
        for n in (-32, -1, 7, 8, 15, 16, 31, 32, 33, 63, 255, 256, 257):
            if lo <= n <= hi:
                pairs += [(x, n) for x in edges(a)]
    return dict.fromkeys(pairs)


def exclusion(a, op, b, x, y):
    if op.startswith(("<<", ">>")) and not 0 <= y < (32 if a.endswith("32") else 16):
        return "count"
    if op[0] in "/%":
        if y == 0:
            return "zero"
        # Two signed chars use byte IDIV, even though the result is int.
        # A long divisor widens an int dividend before division.
        if y == -1 and x == min(limits(a)[0], limits(b)[0]):
            return "overflow"
    return None


def argument(t, value):
    # behavior.words masks each stack slot to 16 bits. cdecl passes low word first.
    return [value, value >> 16] if t.endswith("32") else [value]


def ulshr():
    # The game did not link unsigned long right shift. Use the far entry from
    # the same historical helper library identified by recon's runtime.py.
    import omf
    import runtime

    lib = Path(runtime.LIBS["libh.lib"]).read_bytes()
    if runtime.sha(lib) != LIBH_SHA256:
        raise ValueError("unexpected LIBH.LIB hash")
    reader = omf.OmfReader()
    for name, blob in reader.split_library(lib):
        if name == "ulshr.asm":
            obj = reader.read(blob)
            for p in obj.publics:
                if p["name"] == "__aFulshr" and not obj.linker_fixups:
                    return obj.segment_bytes(p["segment"])[p["offset"]:]
    raise ValueError("missing standalone __aFulshr")


def compile_probes(b, specs):
    import compiler
    import omf

    # Verify includes against recon first. Redirect both compiler scratch
    # and DOSBox's pinned tool copies into this worktree before compiling.
    compiler.verify_profile("msc600ax")
    compiler.ROOT = ROOT
    compiler.WORK = ROOT / "build/num_oracle"
    source = "".join(f"unsigned long p{i}({args}) {{ {body} }}\n"
                     for i, (_, args, body) in enumerate(specs))
    result = compiler.compile_c(source, "msc600ax", ["/AL", "/Os", "/Oe"])
    if not result.ok:
        raise RuntimeError(f"{result.workdir}: {result.log}")
    obj = omf.OmfReader().read(result.obj)
    code = bytearray(obj.segment_bytes("UNIT_TEXT"))
    extra = len(code)
    code.extend(ulshr())
    if len(code) > 65536:
        raise ValueError("probe code exceeds one segment")
    for f in obj.linker_fixups:
        if (f["segment"] != "UNIT_TEXT" or f["loc"] != "pointer32" or f["self_relative"]
                or f["target_kind"] != "external" or f["displacement"]
                or f["encoded_addend"] != "00000000"):
            raise ValueError(f"unexpected probe fixup {f}")
        if f["target"] == "__aFulshr":
            off, seg = extra, b.CODE_SEG
        else:
            s = b.symbol(f["target"])
            off, seg = s["off"], s["seg"]
        code[f["offset"]:f["offset"] + 4] = b.words(off, seg)
    entries = {p["name"]: p["offset"] for p in obj.publics_in("UNIT_TEXT")}
    pair = SimpleNamespace(function={"unit": "root"}, code=bytes(code), delegate={}, vectors={})
    return b.Machine(pair, candidate=True), entries


def generate(b):
    specs = list(probes())
    machine, entries = compile_probes(b, specs)
    clean = machine.cpu.context_save()
    defined, excluded = [], []
    for i, ((a, op, t), _, _) in enumerate(specs):
        machine.pair.candidate_entry = b.CODE_SEG, entries[f"_p{i}"]
        for x, y in operands(a, op, t):
            label = f"{a} {x} {op} {t} {y}"
            args = argument(a, x)
            if t != "-" and op not in CONVERSIONS:
                args += argument(t, y)
            reason = exclusion(a, op, t, x, y)
            try:
                value = machine.run(b.Case(label, args=args, return_kind="u32"))["return"]
            except b.ExecutionError:
                if reason not in ("zero", "overflow") or machine.error != "unmodeled interrupt 00":
                    raise
                # Unicorn retains the pending exception across emu_start calls.
                machine.cpu.context_restore(clean)
                value = "DE"
            if reason:
                excluded.append(f"{label} {reason} {value}\n")
            else:
                defined.append(f"{label} {value}\n")
    for filename, rows in (("num_compiler.txt", defined), ("num_excluded.txt", excluded)):
        path = ROOT / "tests/core" / filename
        path.write_text("".join(rows), encoding="ascii", newline="\n")
        print(f"{path}: {len(rows)} cases")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recon", type=Path)
    args = parser.parse_args()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(args.recon.resolve() / "tools"))
    import behavior
    generate(behavior)


if __name__ == "__main__":
    main()
