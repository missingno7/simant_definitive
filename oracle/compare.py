"""Run the logical-v2 scenarios and compare every snapshot with the DOS observations."""
import argparse
from itertools import zip_longest
import json
import os
from pathlib import Path
import subprocess
import sys


MISSING = object()


def difference(expected, actual, path="$"):
    """First unequal leaf in the same stable path order as simant_recon/oracle/compare.py."""
    if type(expected) is not type(actual):
        return path, expected, actual
    if isinstance(expected, dict):
        for key in sorted(expected.keys() | actual.keys()):
            diff = difference(expected.get(key, MISSING), actual.get(key, MISSING), f"{path}.{key}")
            if diff:
                return diff
    elif isinstance(expected, list):
        for i, (a, b) in enumerate(zip_longest(expected, actual, fillvalue=MISSING)):
            diff = difference(a, b, f"{path}[{i}]")
            if diff:
                return diff
    elif expected != actual:
        return path, expected, actual


def describe(value):
    if value is MISSING:
        return "<missing>"
    return json.dumps(value, separators=(",", ":"))


def compare(reference, candidate, steps):
    count = 0
    for step, (left, right) in enumerate(zip_longest(reference, candidate), 1):
        # The writer emits the oracle's key order. Parse unequal lines to
        # distinguish a formatting change from a semantic difference.
        if left is None or right is None or left.rstrip(b"\r\n") != right.rstrip(b"\r\n"):
            expected = json.loads(left) if left is not None else MISSING
            actual = json.loads(right) if right is not None else MISSING
            diff = difference(expected, actual)
            if diff:
                # Missing device fields are themselves divergences. Use the
                # other observation for context when one header is incomplete.
                headers = [v for v in (actual, expected) if isinstance(v, dict)]
                phase = next((v["phase"] for v in headers if "phase" in v), "<missing>")
                clocks = [v.get("clocks") for v in headers]
                tick = next((v["software_tick"] for v in clocks
                             if isinstance(v, dict) and "software_tick" in v), "<missing>")
                path, a, b = diff
                if left is None or right is None:
                    a = MISSING if left is None else "snapshot"
                    b = MISSING if right is None else "snapshot"
                raise ValueError(f"step {step} phase {phase} T={tick} "
                                 f"{path} expected {describe(a)}, actual {describe(b)}")
        count += 1
    if count != steps:
        raise ValueError(f"expected {steps} steps, compared {count}")
    return count


def run(executable, directory):
    scenario = directory / "scenario.json"
    steps = json.loads(scenario.read_bytes())["steps"]
    # Only the comparator opens the reference. The child gets the input path
    # and writes one complete after_step observation per line.
    with (directory / "snapshots.jsonl").open("rb") as reference, subprocess.Popen(
            [executable, scenario], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)) as process:
        try:
            count = compare(reference, process.stdout, steps)
            if process.wait():
                raise ValueError(f"replay exited with code {process.returncode}")
            return count
        finally:
            if process.poll() is None:
                process.terminate()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("replay", type=Path)
    sibling = Path(__file__).resolve().parents[2] / "simant_recon"
    default = sibling / "build/current/handoff/scenarios-v2"
    parser.add_argument("--captures", type=Path, default=os.environ.get("SIMANT_SCENARIOS", default))
    parser.add_argument("names", nargs="*", help="scenario directories, defaults to every case in results.json")
    args = parser.parse_args()
    names = args.names
    if not names:
        if not args.captures.exists() and args.captures == default and "SIMANT_SCENARIOS" not in os.environ:
            print(f"no captures at {default}")
            return 77
        try:
            names = json.loads((args.captures / "results.json").read_bytes())["cases"]
            if not isinstance(names, dict) or not names:
                raise ValueError("expected nonempty cases in results.json")
        except (OSError, ValueError, KeyError) as error:
            parser.error(str(error))
    failed = False
    for name in names:
        try:
            count = run(args.replay.resolve(), args.captures / name)
            if not args.names and count != names[name]["steps"]:
                raise ValueError(f"results.json lists {names[name]['steps']} steps, compared {count}")
            print(f"{name}: {count} identical steps", flush=True)
        except (OSError, ValueError, KeyError) as error:
            failed = True
            print(f"{name}: {error}", file=sys.stderr, flush=True)
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
