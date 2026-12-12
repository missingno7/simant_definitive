"""Unattended games. Reproduce game i independently with --games 1 --seed S+i.

python tests/soak.py --games 2000 --seed 41 --write gcc.txt
python tests/soak.py build/msvc/oracle/soak.exe --games 2000 --seed 41 --compare gcc.txt
Use --trace with one game for its commands and cumulative digest at each pass.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
DEFAULT = ROOT / "build/check/oracle" / ("soak.exe" if os.name == "nt" else "soak")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("executable", nargs="?", type=Path, default=DEFAULT)
    parser.add_argument("--games", type=int, default=1)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--passes", type=int, default=1000, help="outer passes per game")
    parser.add_argument("--trace", action="store_true")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", type=Path, help="write one digest record per game")
    mode.add_argument("--compare", type=Path, help="require an exact match to a --write run")
    args = parser.parse_args()
    if args.games < 1 or not 1 <= args.passes < 2**32 or not 0 <= args.seed <= 2**64 - args.games:
        parser.error("expected positive games and passes, and unsigned 64-bit game seeds")
    if args.trace and args.games != 1:
        parser.error("--trace requires one game")
    if "SIMANT_ASSETS" not in os.environ:
        for directory in (ROOT.parent / "simant_recon/assets", Path("D:/Prog/simant_recon/assets")):
            if directory.is_dir():
                os.environ["SIMANT_ASSETS"] = str(directory)
                break
        else:
            print("soak: set SIMANT_ASSETS to the original game directory", file=sys.stderr)
            return 77

    executable = args.executable.resolve(strict=True)
    jobs = min(4, os.cpu_count() or 1, args.games)
    # Bound a batch for long runs. Consume batches in seed order regardless
    # of completion order, so a digest file is independent of CPU count.
    size = min((args.games + jobs - 1) // jobs, max(1, 3000 // args.passes))

    def play(offset):
        seed = args.seed + offset
        count = min(size, args.games - offset)
        cmd = [executable, str(seed), str(count), str(args.passes)]
        if args.trace:
            cmd.append("--trace")
        result = subprocess.run(cmd, stdout=subprocess.PIPE, text=True)
        if result.returncode:
            raise ValueError(f"batch starting at seed {seed} exited with {result.returncode}")
        lines = result.stdout.splitlines()
        if len(lines) != count + 122:
            raise ValueError(f"expected {count} games and 122 catalogue counters at seed {seed}")
        return seed, lines[:count], lines[count:]

    passes = steps = 0
    stops = Counter()
    admitted, refused, avoided = Counter(), Counter(), Counter()
    with ExitStack() as stack:
        out = stack.enter_context(args.write.open("w", encoding="ascii", newline="\n")) if args.write else None
        ref = stack.enter_context(args.compare.open(encoding="ascii")) if args.compare else None
        pool = stack.enter_context(ThreadPoolExecutor(max_workers=jobs))
        for base in range(0, args.games, jobs * size):
            offsets = range(base, min(base + jobs * size, args.games), size)
            for first, games, counters in pool.map(play, offsets):
                for seed, row in enumerate(games, first):
                    tag, actual, length, sim, digest, stop = row.split()
                    if tag != "game" or int(actual) != seed or not 0 <= int(sim) <= int(length) <= args.passes:
                        raise ValueError(f"invalid game record for seed {seed}: {row}")
                    if stop == "ok":
                        if int(length) != args.passes:
                            raise ValueError(f"incomplete game for seed {seed}")
                    elif stop in ("InitSow", "GetOutB", "GetOutR"):
                        stops[stop] += 1
                    else:
                        raise ValueError(f"unexpected stop for seed {seed}: {stop}")
                    if ref:
                        expected = ref.readline().rstrip("\n")
                        if expected != row:
                            raise ValueError(f"first mismatch at seed {seed}: expected {expected!r}, got {row!r}. "
                                             f"Re-run with --games 1 --seed {seed} --passes {args.passes} --trace")
                    if out:
                        print(row, file=out, flush=True)
                    passes += int(length)
                    steps += int(sim)
                for row in counters:
                    tag, kind, yes, no, excluded = row.split()
                    if tag != "command":
                        raise ValueError(f"invalid command counter: {row}")
                    admitted[kind] += int(yes)
                    refused[kind] += int(no)
                    avoided[kind] += int(excluded)
        if ref and ref.readline():
            raise ValueError("unexpected extra records in reference digest file")
    print("command                               admitted  refused  avoided")
    for kind in sorted(admitted):
        print(f"{kind:37} {admitted[kind]:8} {refused[kind]:8} {avoided[kind]:8}")
    print(f"{args.games} games from seed {args.seed}, {passes} passes, {steps} steps, "
          f"{admitted.total()} admitted, {refused.total()} refused, {avoided.total()} avoided, "
          f"{stops.total()} zero-seed stops {dict(stops)}")
    if args.compare:
        print(f"All {args.games} game digests match {args.compare}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        sys.exit(f"soak: {error}")
