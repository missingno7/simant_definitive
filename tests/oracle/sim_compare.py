"""Differential simulation vectors. Run from the repository root after tools/check.py.

python tests/oracle/sim_compare.py build/check/core/libsimant_core.a [function ...]

Use the locked DOS image under recon's behavior.Machine. Generate two worlds,
then advance one with original routines before taking the input snapshot.
Directed mutations are inputs to both sides. No return, effect or draw from
the measured DOS invocation is available to the native implementation.
"""
import collections
import itertools
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import types

from capstone import Cs, CS_ARCH_X86, CS_MODE_16

from worldgen_compare import address, b, e, formats, g as globals_by_name, r, read, sine


def message_lists():
    # LoadStringAnt reads the low byte of the kind 4 count. Test identities are also valid
    # far pointers in scratch memory. The native side never sees DOS addresses
    # as anything other than opaque token values.
    records = formats.database((r / "assets/SHARED.NDX").read_bytes(),
                               (r / "assets/SHARED.DAT").read_bytes())
    counts = {a.id: a.payload[1] for a in records if a.kind == 4}  # LoadStringAnt
    names = "WindPromptStrs SpiderMsgs BFightMsgs RFightMsgs EggMsgs QueenMsgs RestMsgs"
    ids = (1010, 1210, 1220, 1230, 1240, 1250, 1260)
    return {name: (0x9300 + i * 0x10, counts[ids[i]]) for i, name in enumerate(names.split())}


messages = message_lists()
nest_sources = {"src/simulation/black_nest.c", "src/simulation/red_nest.c"}
reporters = {"EggBalloons", "FightBalloons", "QueenBalloons", "RestBalloons"}


def inventory():
    files = "ant_lists digging life_tiles maps_lists food_water_counts pheromones random".split()
    paths = {f"src/simulation/{name}.c" for name in files} | nest_sources
    actions = {"reimplement_behaviour", "preserve_algorithm", "extract_side_effects"}
    for f in read(e / "functions.json")["functions"]:
        decl = f["signature"].get("declaration", {})
        if ((decl.get("path") in paths and f["disposition"] in actions)
                or f["name"] in ("GotoMyAnt", "DoAntSim") or f["name"] in reporters):
            yield f["name"], f["signature"]


def leaders(name):
    """Static DOS basic blocks within this function only, split also at calls.

    Count a fall-through into a branch target even if Unicorn merged it into
    a larger translation. The nest partitions include switch destinations.
    """
    f = b.functions.get(name)
    base, start = f["seg"] * 16, f["off"]
    if name in nest_functions:
        # Use the handoff's static partition (including the two inline
        # switch tables and the S25 overlay). Hits come only from this run.
        info = nest_blocks[name]
        assert len(info["starts"]) == info["blocks_total"]
        return {base + int(pc.split(":")[-1], 16) for pc in info["starts"]}
    pos = base + start
    code = b.exe.load().image[pos:pos + f["size"]]
    result = {start}
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_16).disasm(code, start))
    assert instructions[-1].address + instructions[-1].size == start + len(code), name
    for ins in instructions:
        op = ins.mnemonic
        branch = op.startswith(("j", "loop"))
        if branch:
            result.add(int(ins.op_str, 0))
        if (branch and op != "jmp") or op in ("lcall", "call"):
            result.add(ins.address + ins.size)
    assert result <= {i.address for i in instructions}, name
    return {base + off for off in result}


class Original(b.Machine):
    def _on_block(self, cpu, pc, size, userdata):
        if self.first <= pc < self.last and (self.unit == "root" or self.unit in self.loaded_units):
            self.ranges.add((pc, size))
        # A callback in another overlay can share an address with live
        # black-nest code. Only intercept its vector or its loaded body.
        if pc in self.callback_addresses:
            name, _ = self.callback_addresses[pc]
            unit = b.symbol(name).get("unit", "root")
            if pc == address(name) and unit != "root" and unit not in self.loaded_units:
                saved = self.callback_addresses.pop(pc)
                try:
                    return super()._on_block(cpu, pc, size, userdata)
                finally:
                    self.callback_addresses[pc] = saved
        super()._on_block(cpu, pc, size, userdata)

    def invoke(self, name, args, state, keys=0, ticks=(1000, 1001), opened=False, repeat=1):
        f = b.functions.get(name)
        self.first = address(name)
        self.unit = f["unit"]
        self.calls = []
        self.last = self.first + f["size"]
        self.ranges = set()
        # Install the full snapshot outside the undo log after undoing the
        # previous call. No unbound bytes from that call survive the reset.
        self._reset()
        for key, data in state.items():
            self.cpu.mem_write(address(key), data)
        self.cpu.mem_write(b.symbol_address("sine_quadrant_resource"), b.words(0, 0x9000))
        # Opaque, distinct non-null identities. No string content required.
        for seg, count in messages.values():
            tokens = [seg * 65536 + i for i in range(count)]
            self.cpu.mem_write(seg * 16, struct.pack(f"<{count+1}I", *tokens, 0))
        self.cpu.mem_write(0x417, bytes([keys]))
        tick_stream = iter(range(ticks[0], ticks[0] + 32) if opened else ticks)

        def clock(vm, argv):
            tick = next(tick_stream)
            return tick & 65535, tick >> 16

        # No input events. Run the real DOS sound-completion probe.
        callbacks = {key: b.Callback(0, lambda *_: 0) for key in (
            "ZapEuMapAt myBeginSound myBeginSong clip_SetWin clip_Off "
            "win_SetObjSelectedState SetMenuEntries edit_invalidate_life_cache"
        ).split()}
        callbacks["win_IsWinOpen"] = b.Callback(0, lambda *_: int(opened))
        if opened or name == "GotoMyAnt":
            self.graphics(callbacks)
        callbacks["TickCount"] = b.Callback(0, clock)
        if name in nest_functions:
            def double(key):
                def invoke(vm, words):
                    self.calls.append(",".join([key, *map(str, words)]))
                    if key in ("YellowFight", "DoTroph"):
                        return None
                    return words[1] if key == "GetWinner" else words[0]
                return invoke

            for key, count in (("GetWinner", 2), ("RandTurn", 1), ("GetNewMode", 2),
                               ("GetNewModeB", 1), ("GetNewModeR", 1),
                               ("YellowFight", 2), ("DoTroph", 3)):
                callbacks[key] = b.Callback(count, double(key))
            callbacks["PictStrnDialog"] = b.Callback(0, lambda *_: 0)
        argv = list(args)
        outputs = 5 if name == "GetAntIndex" else 1 if name in ("FindLifeAt", "FindEggAt") else 0
        if outputs:
            self.cpu.mem_write(0x92000, b.words(*range(-123, -123 - outputs, -1)))
            pointers = [v for i in range(outputs) for v in (2 * i, 0x9200)]
            argv = argv + pointers if outputs == 5 else pointers + argv
        kind = {"void": "void", "signed int": "s16", "signed long": "s32",
                "signed long int": "s32"}[signatures[name]["type"]["returns"]["name"]]
        case = b.Case(f"{name}{args}", args=argv, callbacks=callbacks, return_kind=kind,
                      max_instructions=3000000, max_blocks=500000)
        result = self.run(case, original_entry=f)
        for _ in range(1, repeat):
            result = self.run(case, original_entry=f, preserve=True)
        values = [] if kind == "void" else [result["return"]]
        values.extend(struct.unpack(f"<{outputs}h", self.read(0x92000, 2 * outputs)) if outputs else ())
        post = {key: self.read(address(key), len(data)) for key, data in state.items()}
        return values, post

    def graphics(self, callbacks):
        # Supply pixel-only services, leaving all admission, random selection,
        # queue production, consumption and ribbon logic in the original code.
        for key in ("clip_Push clip_Pop edit_set_viewport_clip edit_prepare_life_tiles "
                    "edit_redraw_changed_tile edit_restore_tile_ems_map GPutPic DrawEditGraphs "
                    "win_SetColorNum ui_draw_centered_clipped_text font_SetFont DoCalcTile "
                    "edit_copy_ground_tile edit_compose_life_tile DrawLegs anim_bitmap_to_buffer "
                    "gfx_buffer_line_target ConvColor ed_MoveTo ed_LineTo WinPrintf mem_Unlock "
                    "mem_Free InvalEuMap SetMapTitle win_MakeObjSelected win_MakeGroupUnselected"
                    ).split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        target = b.symbol("ed_MoveTo")
        for key in ("gfx_scratch_to_buffer_hook", "gfx_set_attributes_hook",
                    "gfx_mask_to_buffer_hook", "gfx_buffer_intersection_hook"):
            self.cpu.mem_write(address(key), b.words(target["off"], target["seg"]))
        self.cpu.mem_write(address("edit_tile_renderer_kind"), b.words(1))
        # Synthetic 16x16 balloon bitmap and a separate composition buffer.
        self.cpu.mem_write(0x95000, b.words(0, 0, 0, 0, 16, 16))
        callbacks["MakeBalloon"] = b.Callback(0, lambda *_: (1, 0))
        callbacks["mem_Alloc"] = b.Callback(0, lambda *_: (2, 0))
        callbacks["mem_Lock"] = b.Callback(2, lambda _, args: (0, 0x9500 if args[0] == 1 else 0x9600))


class Compare:
    def __init__(self, process, only):
        self.process = process
        self.only = only
        self.counts = collections.Counter()
        self.blocks = {}
        self.hit = collections.defaultdict(set)
        self.doubles = collections.defaultdict(list)
        self.vm = Original(types.SimpleNamespace(
            function=b.functions.get("DoAntSimB"),  # preload S25 for direct nest entries
            vectors={b.exe.MANAGER_SEG * 16 + v.offset: v for v in b.exe.load().vectors}))
        self.schema = {}
        while (line := self.line()) != "-":
            key, t, count = line.split()
            fmt = "bBhHiI"[int(t)]
            size = struct.calcsize("<" + count + fmt)
            if key not in ("runtime_lcg", "sine_quadrant_resource"):
                assert size == globals_by_name[key]["size_bytes"]["bytes"], key
            self.schema[key] = (fmt, size)
        self.send(" ".join(str(length) for _, length in messages.values()))
        self.fresh = self.world(0x75af)
        for key in ("UnCarryCaste", "absSearchDirs", "food_walk_dx", "food_walk_dy",
                    "fd_3D57_0798", "MeFoodInType", "AdviceFeedbackEnabled", "PictureDialogsEnabled",
                    "SillySoundsOptionStorage", "spider_message_variant", "gfx_display_mode",
                    "tileWidth", "tileHeight", "edit_message_dirty", "CasteTabC", "MakeMe"):
            data = self.fresh[key]
            assert self.vm.read(address(key), len(data)) == data, key
        state = self.world(0xba61)
        state["RainOn"] = b.words(1)
        _, state = self.vm.invoke("InitWater", (), state)
        # Preserve *all* DOS memory, including fields outside this layer, for
        # ten consecutive original simulation steps before taking the snapshot.
        _, self.advanced = self.vm.invoke("DoAntSim", (), state, ticks=range(100, 3000), repeat=10)
        assert self.advanced["GameTime"] == struct.pack("<I", 10)

    def line(self):
        data = self.process.stdout.readline()
        if not data:
            raise RuntimeError("native driver exited")
        return data.strip()

    def send(self, line):
        self.process.stdin.write(line + "\n")
        self.process.stdin.flush()

    def state(self):
        raw = bytes.fromhex(self.line())
        out = {}
        pos = 0
        for key, (_, size) in self.schema.items():
            out[key] = raw[pos:pos + size]
            pos += size
        assert pos == len(raw)
        return out

    def world(self, seed):
        self.send("world " + " ".join(map(str, (seed, *sine))))
        state = self.state()
        for key, (seg, _) in messages.items():
            state[key] = b.words(0, seg)
        return state

    def run(self, fn, *args, base=None, keys=0, ticks=(1000, 1001), opened=False, **changes):
        if self.only and fn not in self.only:
            return
        if base is None:
            base = self.advanced if self.counts[fn] % 2 else self.fresh
        state = base.copy()
        for key, value in changes.items():
            fmt, size = self.schema[key]
            if isinstance(value, dict):
                data = bytearray(state[key])
                for index, v in value.items():
                    struct.pack_into("<" + fmt, data, index * struct.calcsize(fmt), v)
                value = bytes(data)
            elif isinstance(value, int):
                value = struct.pack("<" + fmt, value)
            assert len(value) == size, key
            state[key] = value
        label = f"{fn} #{self.counts[fn] + 1} {args} keys={keys} ticks={ticks} opened={opened}"
        try:
            self.send(" ".join(map(str, (fn, keys, *ticks, int(opened), *args))) + "\n" +
                      b"".join(state.values()).hex())
            result, calls = self.line().split("|")
            native_return = list(map(int, result.split()))
            native = self.state()
            expected, original = self.vm.invoke(fn, args, state, keys, ticks, opened)
            for key, data in original.items():
                if data != native[key]:
                    i = next(i for i, v in enumerate(data) if v != native[key][i])
                    raise AssertionError(f"{key} byte {i}: DOS {data[i]}, C++ {native[key][i]}")
            if native_return != expected:
                raise AssertionError(f"return/out: DOS {expected}, C++ {native_return}")
            if calls.split() != self.vm.calls:
                raise AssertionError(f"calls: DOS {self.vm.calls}, C++ {calls}")
            for key in {call.split(",")[0] for call in self.vm.calls}:
                self.doubles[fn, key].append(self.counts[fn] + 1)
        except Exception:
            print(label, "advanced" if base is self.advanced else "fresh",
                  "changes", {k: v if not isinstance(v, bytes) else f"{len(v)} bytes"
                              for k, v in changes.items()}, file=sys.stderr)
            raise
        self.counts[fn] += 1
        if fn not in self.blocks:
            self.blocks[fn] = leaders(fn)
        for pc, length in self.vm.ranges:
            self.hit[fn].update(self.blocks[fn].intersection(range(pc, pc + length)))

    def report(self):
        if self.only:
            missing = set(self.only) - self.counts.keys()
            if missing:
                raise ValueError(f"No runnable cases for {sorted(missing)}")
        else:
            dispatch = set(re.findall(r'fn == "(\w+)"', Path(__file__).with_suffix(".cpp").read_text()))
            if dispatch != self.counts.keys():
                raise AssertionError(f"Unexercised dispatch: {dispatch ^ self.counts.keys()}")
        print(f"{len(self.schema)} bindings, {sum(k[1] for k in self.schema.values())} bytes")
        print("| Function | Cases | DOS blocks | Share | Unreached DOS offsets |")
        print("|---|---:|---:|---:|---|")
        for fn in sorted(self.counts):
            total = len(self.blocks[fn])
            covered = len(self.hit[fn])
            base = b.functions.get(fn)["seg"] * 16
            missed = " ".join(f"{p-base:04X}" for p in sorted(self.blocks[fn] - self.hit[fn]))
            print(f"| {fn} | {self.counts[fn]} | {covered}/{total} | {covered/total:.1%} | {missed} |")
        print(f"\n{sum(self.counts.values())} cases on {len(self.counts)} functions, zero differences.")
        if self.doubles:
            print("\n| Function | Double | Cases (1-based) |\n|---|---|---|")
            for (fn, key), cases in sorted(self.doubles.items()):
                print(f"| {fn} | {key} | {', '.join(map(str, cases))} |")
        if not self.only:
            print("\nPending external simulation definitions, all blocks untested.\n")
            print("| Function | Cases | DOS blocks | Share | Required definition(s) |")
            print("|---|---:|---:|---:|---|")
            for fn, required in sorted(pending.items()):
                print(f"| {fn} | 0 | 0/{len(leaders(fn))} | 0% | {required} |")


signatures = dict(inventory())
nest_functions = {name for name, sig in signatures.items()
                  if sig["declaration"]["path"] in nest_sources}
nest_blocks = read(r / "build/current/handoff/vectors/coverage.json")["functions"]

pending = {
    "CountUpdate": "Feedback", "FullCount": "Feedback",
}


def slots(letter, types=(16, 0, 0x92, 3, 0, 0x60)):
    n = len(types)
    data = {"ListIndex" + letter: n}
    for field, values in zip("XYTMS", ([7, 7, 7, 7, 7, 9], [9, 9, 9, 9, 9, 10],
                                        types, [1, 4, 3, 1, 5, 6], [3, 5, 7, 9, 10, 11])):
        data[letter + "list" + field] = dict(enumerate(values))
    return data


def lists(run):
    for plane, letter in enumerate("ABR", 1):
        inputs = slots(letter)
        run("CompactList" + letter, **inputs)
        run("CompactList" + letter, **{"ListIndex" + letter: 0})
        for i in (-1, 0, 4, 6):
            run("GetAntIndex", plane, i, **inputs)
            run("SetAntIndex", plane, i, 260, -1, 0x113, 9, 0x382, **inputs)
        for x, y, t in ((7, 9, 0), (7, 9, 3), (9, 9, 0x60), (7, 9, 17), (8, 9, 3)):
            extra = () if plane == 1 else (t,)
            run("FindIn" + letter + "List", x, y, *extra, **inputs)
            run("FindAntIndex", plane, x, y, t, **inputs)
            run("FindLifeIndex", plane, x, y, t, t + 2, 0x7f, **inputs)
        for count in (0, 1000 if plane == 1 else 500):
            run("AddAntToList", plane, 7, 9, 19, 3, 263, **{"ListIndex" + letter: count})
        if plane > 1:
            run("Drown" + letter + "List", 9, **slots(letter, (0, 1, 9, 0xd8, 0x60, 16)))
    for i in (0, 2, 5):
        run("RemoveFromAList", i, **slots("A"), LifeA={7*64+9: 3, 9*64+10: 0x60})
    for colony in (0, 1):
        for types in ((16,), (16, 0, 0x90, 0, 0), (16, 0, 17, 0x90)):
            run("GetFromAlist", colony, **slots("A", types))
    for count in (0, 999, 1000):
        run("AddAntToAList", 6, 8, 144, 6, 257, ListIndexA=count)
    for x, t, mode in ((0, 16, 0), (64, 16, 2), (64, 144, 2), (122, 144, 0),
                       (14, 16, 3), (15, 16, 6), (16, 16, 7)):
        run("ExitHole", x, 0, t, mode, 257, MapA=bytes(8192))
    run("ExitHole", 11, 11, 16, 3, 0, MapA=bytes([0x50])*8192)
    for tail in (0, 16):
        run("ExitHole", 11, 11, 16, 6, 10, MapA=bytes(8192), ListIndexA=1000,
            AlistT=bytes([16])*999 + bytes([tail, 1]))


def digging(run):
    for fn in ("DigMyNewHole", "CreateNewHole"):
        for x, y in ((-1, 1), (128, 1), (2, 0), (2, 64), (127, 3), (3, 63), (2, 3), (64, 8)):
            run(fn, x, y, TERRAINset=1)
        for x in (2, 76):
            run(fn, x, 12, TERRAINset=0, MapA=bytes(8192), LifeA=bytes(8192))
    run("DigMyNewHole", 10, 10, TERRAINset=1, MapA={650: 200})
    run("DigMyNewHole", 10, 10, TERRAINset=0, MapA={650: 80})
    run("FloodNestB", MapB=bytes(range(256))*16)


def water_food(run, advanced):
    for seed, level in ((0, 5), (1, 64), (0, 4)):
        run("DoWater", base=advanced, RainOn=1, WaterTable=level,
            simulation_lfsr_state=seed, RxTab={0: 1, 1: 2, 2: 3, 3: 4},
            RyTab={0: 0, 1: 0, 2: 0, 3: 0}, MapA={64: 0x74, 128: 0x77, 192: 0x78, 256: 0})
    run("DoWater", RainOn=1, TERRAINset=1)
    for seed, level, clear in ((0, 63, 1), (1, 62, 1), (1, 64, 0)):
        run("DoWater", RainOn=0, WaterTable=level, ClearRainFlag=clear,
            simulation_lfsr_state=seed, MapA={0: 0x77, 64: 0x78, 128: 0},
            RxTab={0: 0, 1: 1, 2: 2}, RyTab={0: 0, 1: 0, 2: 0})
    for level in (0, 20, 200):
        run("PlaceDrop", 99, MapA=bytes(8192), PherMapBN=bytes([level])*2048,
            PherMapRN=bytes([200-level])*2048)
    run("PlaceDrop", 0, MapA=bytes([14])*8192)
    run("InitWater")
    run("InitWater")
    for fn in ("AddWater", "DropWater"):
        run(fn, 9, MapB={9: 0, 73: 0x4e}, MapR={9: 0x4e, 73: 0},
            **slots("B"), **slots("R"))
    for house, tiles in ((0, [0, 0x48, 0x4a, 0x4b]), (1, [3, 4, 8, 23, 24, 26, 39, 64])):
        for tile in tiles:
            kwargs = dict(TERRAINset=house, MapA={650: tile}, FoodA=tile % 2, DROPdir=3)
            run("PickupFoodA", 10, 10, **kwargs)
            run("DropFoodA", 10, 10, **kwargs)
    for direction in range(4):
        run("FoodFall", 10, 10, DROPdir=direction, MapA={650: 40, 714: 2, 651: 3})
    for letter in "BR":
        for v in (0, 16, 17, 19, 20):
            run("PickupFood" + letter, 1, 1, **{"Map" + letter: {65: v}, "Food" + letter: v % 2})
        for y, count in ((0, 2), (1, 2), (5, 500), (56, 499)):
            run("PlaceEgg" + letter, 7, y, 0x84, **{"ListIndex" + letter: count})
        for x, y in ((0, 0), (63, 63), (8, 1), (9, 1), (3, 4)):
            run("GetExitDir" + letter, x, y, 4, **{"Map" + letter: {512: 24, 576: 7},
                "ExitMap" + letter: {3*64+3: 80, 4*64+4: 55}})
            run("GetEnterDir" + letter, x, y, 1)
        for seed in (0, 0xffff):
            run("GetEnterDir" + letter, 4, 4, 1, simulation_lfsr_state=seed,
                **{"ExitMap" + letter: {260: 100, 259: 101, 323: 0, 324: 90, 325: 90}})
    for x, y in itertools.product((-1, 0, 1), repeat=2):
        run("GetDir", 0, 0, x, y)
    for args in ((1, 3, -1, 4), (0, 0, -32768, -32768), (-32768, 0, 32767, 1)):
        run("GetDis", *args)
    for x, y in ((0, 0), (0, 1), (63, 63), (64, 1), (-1, 1), (1, 64)):
        run("InNestBounds", x, y)
    for tick, song in ((7199, 1), (7200, 1), (7201, 2), (0xffffffff, 2)):
        run("TryAntTheme", ticks=(tick, tick + 9), LastThemeTime=0, LastThemeSong=song)
    for tick in (0, 0x3751, 0x1234ffff):
        run("SeedSRand", ticks=(tick, 0))
        run("SeedRRand", ticks=(tick, tick + 65539))


def scents(run):
    pattern = bytes(range(256))*8
    for side in "BR":
        run("FillHoles" + side + "N", MapA={200: 0x51, 265: 0x50},
            **{"HoleMap" + side: {8: 3, 9: 4}, "PherMap" + side + "N": pattern})
        for layer in "NT":
            suffix = side + layer
            changes = {"PherMap" + suffix: pattern}
            run("ColonySmell" + suffix, **changes)
            for level in (1, 255):
                run("JamScent" + suffix, 5, 7, level, **changes)
        for value in (0, 1):
            run("DecTSmell", 6, 5, int(side == "R"), **{"PherMap" + side + "T": {98: value}})
    for x, y, direction, red in ((0, 1, 6, 0), (63, 1, 2, 0), (0, 0, 0, 0),
                                  (0, 31, 4, 0), (2, 2, 4, 1), (3, 2, 7, 0)):
        run("GetSmellT", x, y, direction, red, PherMapBT=pattern, PherMapRT=pattern[::-1])
    run("SmoothAlarm", PherMapA=pattern)
    for level in (-300, 10, 200, 255):
        for fn in ("AlarmHere", "AlarmHere2"):
            run(fn, 5, 9, level, PherMapA=pattern)



def tiles(run):
    for value in (0, 1, 7, 8, 131, 255):
        run("IsThisEgg", value)
    for plane in range(3):
        for value in (0, 0x30, 0x31, 0x51, 0x54):
            run("IsThisPebble", plane, value)
    for value in (0, 16, 19, 20):
        run("IsItNFood", value)
    for fn in ("IsNotBarrier", "IsLessThanHole"):
        for terrain, tile in itertools.product((0, 1), (78, 80, 89, 96)):
            run(fn, tile, TERRAINset=terrain)
    for plane in (0, 1, 2, 3):
        run("IsSamePlane", plane, MePlane=1)
        letter = "AABR"[plane]
        for mode, x, px in ((0, 1, 24), (1, 1, 24), (1, 8, 24)):
            run("IsItYellow", plane, x, 3, MePlane=max(1, plane), MeMode=mode,
                SpidX=px, SpidY=56, **{"Life" + letter: {67: 255}})
    run("IsItYellow", 2, 1, 3, MePlane=3)
    run("IsNotObstacle", 2, -1, 0)
    for house in (0, 1):
        for tile in (0x53, 0x54, 0x90, 0x91):
            run("IsNotObstacle", 1, 1, 1, TERRAINset=house, MapA={65: tile})
            run("TileCanBeMovedOn", 1, 1, 1, 1, 0, 0, 0, TERRAINset=house, MapA={65: tile})
    for plane in (1, 2):
        for x, y in ((-1, 1), (128, 1), (1, -1), (1, 64)):
            run("TileCanBeMovedOn", plane, x, y, 1, 0, 0, 1)
    for tile in (0, 0x19, 0x1c, 0x20, 0x2f, 0x31, 0x32):
        run("IsNotObstacle", 2, 1, 3, MapB={67: tile})
        for dig in (0, 1):
            run("TileCanBeMovedOn", 2, 1, 3, 1, 2, 2, dig, MapB={67: tile})
    for y, dig, x0, y0 in itertools.product((0, 1), repeat=4):
        for tile in (0x18, 0x20):
            run("TileCanBeMovedOn", 2, 1, y, 2, x0, y0, dig, MapB={64+y: tile, 65+y: 0x20})
    for below in (0, 0x30):
        run("TileCanBeMovedOn", 3, 1, 0, 3, 1, 1, 1, MapR={64: 0x1c, 65: below})
    run("TileCanBeMovedOn", 2, 1, 0, 1, 5, 5, 0, MapB={64: 0x18})


def objects(run):
    for x, t in ((-1, 0), (1, 16), (1, 255)):
        run("ClearLife", 1, x, 1, 255, LifeA={65: t})
    for t in (16, 96):
        run("ClearMyLife", 1, 1, 1, t, 0, LifeA={65: 255, 66: 254})
        for plane in (0, 2):
            run("MoveMyLife", plane, 7, 8, t, 2, MeType=t)
    for fn in ("FindLifeAt", "FindEggAt"):
        for life in (0, 16, 3, 255):
            run(fn, 1, 7, 9, LifeA={457: life}, **slots("A"))
        run(fn, 1, 3, 5, LifeA={197: 0}, ListIndexA=0)
        run(fn, 1, 3, 5, LifeA={197: 0x86}, ListIndexA=0)
    for t, health, px, py in ((16, 30, 7, 9), (16, 99, 7, 8), (48, 9, 6, 8), (48, 10, 7, 9)):
        run("PickupMyEgg", 1, 7, 9, MeType=t, MeHealth=health, MeLocX=px, MeLocY=py,
            LifeA={457: 3}, **slots("A"))
    run("PickupMyEgg", 1, 3, 5, LifeA={197: 0}, MeType=16, ListIndexA=0)
    for t, tile, x, hole, house in ((8, 81, 5, 0, 0), (16, 0, 5, 0, 0), (16, 81, 5, 0, 0),
                                   (48, 83, 5, 5, 1), (16, 81, 77, 77, 0), (16, 82, 77, 0, 1)):
        run("PickupMyRock", 1, x, 5, MeType=t, MapA={x*64+5: tile}, TERRAINset=house,
            HoleMapB={5: hole}, HoleMapR={5: hole})
    for plane, tile in itertools.product((2, 3), (0, 0x30, 0x31)):
        run("PickupMyRock", plane, 6, 2, MeType=16, MapB={386: tile}, MapR={386: tile})
    for key in (0, 1, 9):
        run("DropMyEgg", 1, 0, 0, 0, 0, keys=key, MeDir=0, MeType=8, MeEggCarried=4,
            LifeA=bytes(8192), MapA=bytes(8192))
    run("DropMyEgg", 1, 5, 5, 7, 7, MeType=16)
    run("DropMyEgg", 1, -3, -3, 7, 7, MeType=8)
    for tile in (0, 0x38, 0x51):
        field = bytearray([0x51])*8192
        field[325] = tile
        run("DropMyEgg", 1, 5, 5, 7, 7, MeType=8, LifeA={390: 16, 325: 255}, MapA=bytes(field))
    run("DropMyEgg", 1, 5, 5, 7, 7, MeType=8, LifeA=bytes(8192), MapA=bytes([0x38])*8192,
        ListIndexA=1000)


def exchange(run):
    for fn, tool in (("TargetAnt", 11), ("StartLifeTransfer", 10)):
        for paused in (0, 1):
            run(fn, CurGameTool=-1, GamePaused=paused)
            run(fn, CurGameTool=tool, SaveGamePaused=paused)
            run("EndTargetMode" if tool == 11 else "EndLifeTransferMode",
                CurGameTool=tool, SaveGamePaused=paused)
    run("DoEditAndMapUpdateDraw")
    for kind in (0, 1, 2, 3, 4):
        for health, adults in ((0, 0), (9, 1), (60, 2), (30, 100)):
            run("EatMyFood", kind, MeHealth=health, BpopT=adults, HealthB=60,
                PictureDialogsEnabled=bytes(2), ticks=(123456, 123459))
    run("EatMyFood", 2, AdviceFeedbackEnabled=0)
    run("EatMyFood", 2, editMessage=5)
    body = dict(MePlane=1, MeLocX=8, MeLocY=8, MeDir=0, MeType=16, MeMode=0,
                SpidX=120, SpidY=152, LifeA={457: 0, 520: 255, 521: 254})
    run("ExchangeLives", 2, 0, 0, LifeB={0: 0})
    run("DoLifeExchange", 2, 0, 0, LifeB={0: 0})
    run("DoLifeExchange", 1, 7, 9, **(body | {"SpidY": 280}))
    for t, count in ((16, 0), (8, 0), (40, 1000), (72, 0), (96, 999), (96, 0), (24, 0)):
        run("DoLifeExchange", 1, 7, 9, **(body | dict(MeType=t, ListIndexA=count)))
    for mode in (0, 1):
        for t, keys, gate in ((0x90, 0, 0), (0x90, 8, 0), (0x90, 9, 0), (3, 0, 1),
                              (3, 8, 1), (3, 9, 0), (3, 9, 1), (0x50, 9, 1),
                              (0x58, 9, 1), (0x70, 9, 1), (0x28, 0, 0), (0x48, 0, 0),
                              (8, 0, 0), (16, 0, 0), (96, 0, 0), (104, 0, 0)):
            y = 10 if t == 104 else 9
            head = 96 if y == 10 else t
            entries = slots("A", (head, 104))
            entries.update(AlistY={0: 9, 1: 10}, AlistX={0: 7, 1: 7})
            state = body | entries | dict(MeMode=mode, SpidY=320, LifeA={457: head, 458: 104},
                                           fd_3D57_0798={0: gate})
            run("DoLifeExchange", 1, 7, y, keys=keys, **state)
            if t in (16, 96):
                run("ExchangeLives", 1, 7, y, keys=keys, **state)
    for t, count in ((8, 1), (40, 1), (72, 1), (24, 1), (96, 2), (96, 999), (16, 1000)):
        run("DoLifeExchange", 1, 7, 9, **(body | slots("A") | dict(MeType=t, ListIndexA=count,
            LifeA={457: 16}, AlistT=bytes([16]) + bytes(1000))))
    for life in (255, 16):
        run("DoLifeExchange", 1, 7, 9, **(body | dict(LifeA={457: life}, ListIndexA=0)))
    run("DoLifeExchange", 1, 7, 9, **(body | dict(MePlane=2, LifeA={457: 254})))


def nest_actions(run):
    # IsItFood and IsItHole only classify surface terrain. Exercise the
    # independent underground branches and the early exits before those calls.
    for tile in (0, 0x10, 0x13, 0x14):
        run("IsThisFood", 2, tile)
    run("IsItFoodAt", 1, -1, 0)
    for plane, letter in ((2, "B"), (3, "R")):
        for tile in (0, 0x18, 0x31):
            change = {"Map" + letter: {448: tile}, "HoleMap" + letter: {7: 23}}
            run("IsItAHole", plane, 7, 0, **change)
            run("DropPebble", plane, 7, 0, **change)
        run("IsItAHole", plane, 7, 1)
        for tile in (0, 0x10, 0x11, 0x30):
            change = {"Map" + letter: {457: tile}, "Life" + letter: {457: 0},
                      "ListIndex" + letter: 0}
            run("IsItFoodAt", plane, 7, 9, **change)
            run("IsLiftable", plane, 7, 9, **change)
            for caste, eat in ((16, 0), (48, 0), (8, 0), (8, 1)):
                change["Food" + letter] = eat
                run("PickupMyFood", plane, 7, 9, MeWantFood=eat, MeType=caste, **change)
                run("PickupMyObject", plane, 7, 9, MeWantFood=eat, MeType=caste, **change)
        run("IsLiftable", plane, 7, 9, **{"Map" + letter: {457: 0}, "Life" + letter: {457: 6}})
        run("PickupMyObject", plane, 7, 9, MeType=16, MeHealth=50, **{"Life" + letter: {457: 6}})
        for caste in (8, 16, 24, 40, 56, 72):
            run("DropMyObject", plane, 7, 9, 8, 9, MeType=caste, MeEggCarried=3,
                **{"Map" + letter: bytes(4096), "Life" + letter: bytes(4096)})
    for fn, caste in (("DropMyFood", 24), ("DropMyRock", 40)):
        run(fn, 1, 2, 2, 3, 3, MeType=16)
        run(fn, 2, -3, -3, 2, 2, MeType=caste)
        for keys in (0, 1, 9):
            run(fn, 3, 0, 0, 0, 0, MeType=caste + 32, MeDir=0, keys=keys,
                MapR=bytes(4096), LifeR=bytes(4096))
        for tile in (0, 0x10, 0x13, 0x18, 0x30, 0x38, 0x51):
            for fallback in (False, True):
                terrain = bytearray([0x51])*4096
                terrain[448 if fallback else 512] = tile
                run(fn, 2, 7, 0, 8, 0, MeType=caste, MapB=bytes(terrain),
                    LifeB={448: 255, 512: 0, 513: 16}, HoleMapB={7: 11, 8: 13})
    for t, want, tile in ((16, 1, 16), (16, 0, 17), (48, 0, 48),
                          (16, 0, 0), (8, 0, 0), (24, 0, 81), (64, 0, 0)):
        run("TryMyDropOrLift", 2, 7, 9, MeType=t, MeWantFood=want, MeFoodInType=-1,
            MePlane=2, MeLocX=7, MeLocY=8, MeEggCarried=3, ListIndexB=0,
            MapB={457: tile, 456: 0}, LifeB={457: 0, 456: 255})
    run("TryMyDropOrLift", 2, 7, 9, MeType=8, ListIndexB=500, MapB=bytes([0x51])*4096)
    run("TryMyDropOrLift", 1, 7, 9, MeType=16, MeHealth=5, MePlane=1, MeLocX=7, MeLocY=9,
        LifeA={457: 3}, MeFoodInType=-1)
    for x, y in ((0, 0), (1, 0), (0, 1)):
        run("TryMyDropOrLift", 1, -1, 0, MeType=64, MeNestStarted=0, MePlane=1,
            MeLocX=x-1, MeLocY=y)


def redraw(run):
    kwargs = dict(opened=True, MapPlane=1, MapPnt=b.words(0, 0), edit_view_columns_tiles=8,
                  edit_view_rows_tiles=6, SpidOn=0, editMessage=5, edit_message_deadline=999)
    fn = "DoEditAndMapUpdateDraw"
    run(fn, **kwargs)
    run(fn, **(kwargs | dict(edit_message_deadline=1000)))
    for mode in (0, 2, 5):
        run(fn, **(kwargs | dict(SpidOn=1, SpidX=64, SpidY=76, SMode=mode, SpidDir=2)))
    kwargs.update(SillySoundsOptionStorage=b.words(1, 0), ELayerMode=-1,
                  SpidOn=1, SpidDir=2, SpidX=64, SpidY=76, SMode=2, LastSMode=2)
    for name in ("Fight", "Egg", "Queen", "Rest"):
        kwargs["Last" + name + "Pnt"] = b.words(2, 4)
        kwargs["Last" + name + "Plane"] = 1
    for seed in (0, 1, 0xffff, 0x453c):
        run(fn, simulation_lfsr_state=seed, **kwargs)
    for changes in (dict(SMode=4), dict(SMode=5), dict(GamePaused=1, WantBFightBalloon=1),
                    dict(GamePaused=1, LastSMode=0), dict(ELayerMode=0), dict(SpidX=129),
                    dict(SpidX=128, gfx_display_mode=2, tileWidth=12, tileHeight=12),
                    dict(simulation_lfsr_state=0, BFightBalloonIndex=7, RFightBalloonIndex=7,
                         egg_message_index=14, QueenBalloonIndex=7, RestBalloonIndex=7,
                         spider_message_variant=4)):
        run(fn, **(kwargs | changes))
    for plane, target, game in ((1, 1, 3), (2, 2, 1), (1, 2, 1), (2, 3, 1)):
        run("GotoMyAnt", CurGameType=game, MePlane=target, MapPlane=plane, MeLocX=5, MeLocY=4,
            map_background_redraw_phase=1, edit_view_columns_tiles=8, edit_view_rows_tiles=6)
    run("GotoMyAnt", MePlane=2, MeLocX=5, MeLocY=4, **kwargs)
    run("ExchangeLives", 1, 7, 9, MeType=16, MePlane=1, MeMode=0, MeLocX=3, MeLocY=3,
        LifeA={457: 96, 458: 104}, ListIndexA=2, AlistT={0: 96, 1: 104},
        AlistX={0: 7, 1: 7}, AlistY={0: 9, 1: 10}, **kwargs)


def nests(run):
    for name in sorted(reporters):
        prefix = name.removesuffix("Balloons")
        view = dict(MapPlane=2, MapPnt=b.words(2, 1),
                    edit_view_columns_tiles=8, edit_view_rows_tiles=12)
        for x, y, plane in ((7, 9, 3), (1, 9, 2), (10, 9, 2), (7, 3, 2), (7, 13, 2),
                            (2, 4, 2), (9, 12, 2)):
            run(name, x, y, plane, **view)
        for count, x, y, plane in ((1, 7, 9, 2), (0, 7, 9, 2), (0, 7, 8, 2), (0, 7, 9, 3)):
            run(name, 7, 9, 2, **view, **{"Cur" + prefix + "Pnt": b.words(x, y),
                                         "Cur" + prefix + "Plane": plane,
                                         prefix + "BalloonCnt": count})

    for plane, side, color in ((2, "B", 0), (3, "R", 128)):
        worker, carrier = color + 18, color + 26
        head, tail, egg = color + 98, color + 106, color + 5
        enemy = worker ^ 128
        queens = "BlkQueens" if side == "B" else "RedQueens"

        # Default to a clear chamber, one inactive slot under the current
        # ant and no gradients. All coordinates use [x][y] storage order.
        def case(fn, *args, x=7, y=9, ant=worker, mode=1, status=0, cell=None,
                 other=0, ox=None, oy=None, floor=0, walls=0, terrain=None, life=None,
                 exits=None, seed=1, health=100, adults=2, silly=0, **changes):
            i = x * 64 + y
            ground = bytearray([walls]) * 4096
            ground[i] = floor
            for index, value in (terrain or {}).items():
                ground[index] = value
            occupants = bytearray(4096)
            occupants[i] = ant if cell is None else cell
            for index, value in (life or {}).items():
                occupants[index] = value
            potential = bytearray(4096)
            for index, value in (exits or {}).items():
                potential[index] = value
            data = {
                "Tindex": 1, "ListIndex" + side: 2,
                side + "listX": {0: x if ox is None else ox, 1: x},
                side + "listY": {0: y if oy is None else oy, 1: y},
                side + "listT": {0: other, 1: ant},
                side + "listM": {0: 8, 1: mode}, side + "listS": {0: 0, 1: status},
                "Map" + side: bytes(ground), "Life" + side: bytes(occupants),
                "ExitMap" + side: bytes(potential), "Health" + side: health,
                side + "popT": adults, "simulation_lfsr_state": seed,
                "SillySoundsOptionStorage": b.words(silly, 0),
                "MapPlane": plane, "MapPnt": b.words(0, 0),
                "edit_view_columns_tiles": 16, "edit_view_rows_tiles": 16,
                "MeWantFood": 0, "MeColor": 0, "Cycle": 1,
            }
            name = fn if fn in ("GetBestDir", "StayInR", "DoRecruitN", "LeaveNestB") else fn + side
            run(name, *args, **(data | changes))

        # Unmodified generated and original-advanced worlds, then tombstones,
        # mixed lists and a tail appending a new egg during the reverse pass.
        run("DoAntSim" + side)
        run("DoAntSim" + side)
        case("DoAntSim", **{"ListIndex" + side: 0})
        case("DoAntSim", ant=tail, mode=9, Cycle=0, **{queens: 0})
        case("DoAntSim", ant=enemy, mode=7, other=egg, cell=egg)
        case("DoAntSim", ant=worker, other=egg, cell=egg)
        for mode in range(20):
            ant = {3: carrier, 8: egg, 9: head, 10: color + 112, 14: color + 32}.get(mode, worker)
            case("DoNestAnt", 7, 9, ant, ant=ant, mode=mode, **{"FlyAway" + side: 100})
        for mode in (0, 9, 14):
            ant = head if mode == 9 else worker
            case("DoNestAnt", 7, 9, ant, ant=ant, mode=mode, seed=0x4000, health=1)
        case("DoNestAnt", 7, 9, worker, mode=14, **{"FlyAway" + side: 101})
        case("DoNestAnt", 7, 9, worker, seed=128)
        for ant in (enemy, 0xf0 ^ color, egg ^ 128):
            case("DoNestAnt", 7, 9, ant, ant=ant, mode=7)
        for cell, other in ((0, 0), (egg, egg), (head, head), (worker, worker),
                            (worker, 0), (tail, 0), (255, 0)):
            case("DoNestAnt", 7, 9, enemy, ant=enemy, cell=cell, other=other)
        for player in (2, 3):
            case("DoNestAnt", 7, 9, enemy, ant=enemy, mode=6, MePlane=player, cell=255, MeColor=1)

        for fn in ["RaidIn"] + (["StayInR"] if side == "R" else []):
            for floor in (0x10, 0x13, 0x14, 0):
                case(fn, 7, 9, enemy, ant=enemy, floor=floor)
            case(fn, 7, 9, enemy, ant=enemy, walls=0x30)
            case(fn, 7, 9, enemy, ant=enemy, walls=0x30, terrain={458: 0}, exits={457: 2, 458: 1})
        for walls, exits in ((0, {}), (0x30, {}), (0, {458: 4}), (0x30, {458: 4})):
            case("RaidOut", 7, 9, enemy, ant=enemy, walls=walls, exits=exits)
        case("RaidOut", 7, 9, enemy, ant=enemy, terrain={458: 0x30}, exits={458: 5})

        for cell, other, player in ((0, 0, 0), (enemy, 0, 0), (enemy, enemy, 0), (255, 0, 0),
                                    (254, 0, 1), (0xe8, 0, 0), (5, 0, 0)):
            case("CheckNestFight", 7, 9, worker, cell=cell, other=other, MeColor=player)
        for seed, silly in ((1, 0), (1, 1), (1, 2), (10, 0)):
            case("DoRest", 7, 9, worker, seed=seed, silly=silly)
            case("DoNestFight", 7, 9, ant=color + 112, status=worker, seed=seed, silly=silly)
        for winner in (head, worker, enemy, head ^ 128):
            case("DoNestFight", 7, 9, ant=color + 112, status=winner, seed=4)
        for ant, terrain, seed in ((worker, 0x13, 1), (worker, 0x14, 1), (worker, 0x14, 25),
                                   (enemy, 0x14, 25)):
            case("DoDrown", 7, 9, ant, ant=ant, floor=terrain, seed=seed)
        for fn in ["DoRest", "DoRand"] + (["DoRecruitN"] if side == "B" else []):
            args = (7, 9, worker, 2) if fn == "DoRand" else (7, 9, worker)
            case(fn, *args, cell=enemy, other=enemy, MePlane=2)
            if fn != "DoRest":
                case(fn, *args, MePlane=2)
                case(fn, *args, MePlane=2, walls=0x30, seed=16)
        if side == "B":
            case("DoRecruitN", 7, 9, worker, MePlane=1)

        for floor, ant in ((0, carrier), (16, carrier), (18, worker), (19, carrier), (48, worker)):
            case("DropFood", 7, 9, floor=floor, ant=ant)
        for fn in ("TryEatFood", "EatFood", "StealFood"):
            for tile, count, adults, health in ((15, 0, 2, 0), (16, 1, 1, 99), (17, 0, 2, 100),
                                                (19, 3, 160, 50), (20, 1, 1, 100)):
                case(fn, 7, 9, floor=tile, adults=adults, health=health,
                     **{"Food" + side: count, "EatCount" + side: 1})
        for budget, health, always in ((1, 50, 0), (0, 0, 0), (0, 10, 1), (0, 20, 0)):
            case("DecEat", adults=65, health=health, AlwaysHealthy=always,
                 **{"EatCount" + side: budget})

        for adults, cycle, age in ((1, 32, 4), (2, 32, 7), (3, 32, 5), (3, 128, 7), (1, 1, 7)):
            case("SimEgg", 7, 9, ant=color + age, status=31, adults=adults, Cycle=cycle, silly=1)
        if side == "B":
            for automatic, level, caste in ((0, 0, 2), (0, 65535, 2), (1, 0, 6), (0, 256, 6)):
                case("SimEgg", 7, 9, ant=7, Cycle=0, ModeAuto=automatic, modeLevels={2: level},
                     MakeMe=caste)
        else:
            for row in range(6):
                case("SimEgg", 7, 9, ant=135, Cycle=0, StrategicModeR=row, seed=row * 9 + 1)

        case("MakeNewTail", 1, ant=head)
        case("MakeNewTail", 1, ant=head, **{"ListIndex" + side: 500})
        case("KillTail", 1, ant=tail)
        for fn, ant, partner, col in (("LostHead", tail, head, 8), ("LostTail", head, tail, 6)):
            for cell, other in ((partner, 0), (0, partner), (0, 0)):
                case(fn, 7, 9, ant, ant=ant, life={col * 64 + 9: cell}, other=other, ox=col)
        for target, y, walls, other in (((7, 9), 9, 0, 0), ((9, 9), 9, 0, tail),
                                         ((9, 9), 9, 0, 0), ((9, 9), 9, 0x30, tail),
                                         ((5, 2), 2, 0, tail), ((7, 1), 2, 0, tail),
                                         ((7, 5), 2, 0, tail)):
            case("QueenMove", 7, y, head, ant=head, other=other, ox=6, y=y, walls=walls,
                 **{"TileMassX" + side: target[0], "TileMassY" + side: target[1]})
        for seed, health, partner, silly in ((32, 0, tail, 0), (32, 10, tail, 0),
                                             (1, 10, 0, 1), (1, 10, tail, 1)):
            case("SimQueen", 7, 9, 12, head, ant=head, life={393: partner}, seed=seed,
                 health=health, silly=silly, **{"TileMassX" + side: 10, "TileMassY" + side: 9})
        case("SimQueen", 7, 9, 12, head, ant=head, seed=32,
             **{"TileMassX" + side: 7, "TileMassY" + side: 9})
        for count, partner, cycle, health in ((0, 0, 0, 100), (1, 0, 1, 0), (1, head, 1, 0),
                                              (1, head, 16, 0), (1, head, 16, 2)):
            case("SimQueen", 7, 9, 13, tail, ant=tail, life={521: partner}, Cycle=cycle,
                 health=health, **{queens: count})
        case("SimQueen", 0, 9, 13, tail, x=0, ant=tail, **{queens: 0})
        case("SimQueen", 7, 9, 2, worker)
        if side == "B":
            for target, walls, cell in (((7, 9), 0, 0), ((8, 9), 0, 0), ((8, 9), 0, 16),
                                         ((8, 9), 0x10, 0), ((8, 9), 0x30, 0),
                                         ((8, 9), 0x40, 0), ((208, 9), 0, 0)):
                case("GetBestDir", plane, 7, 9, *target, walls=walls, life={521: cell})

        for x, y, d in ((7, 9, -1), (63, 9, 2), (0, 9, 6), (7, 63, 4), (7, 9, 3)):
            case("TryMoveDir", x, y, d, x=x, y=y)
        case("TryMoveDir", 7, 9, 2, terrain={521: 0x1c})
        case("TryMoveDir", 7, 1, 0, y=1, terrain={448: 24}, MapA=bytes(8192))
        if side == "B":
            for wants, stored_x in ((0, 7), (1, 7), (1, 128)):
                case("TryMoveDir", 7, 9, 2, life={521: 255}, MeWantFood=wants, BlistX={1: stored_x})

        # A decreasing potential to the east and an increasing one south.
        inward, outward = {457: 2, 521: 1}, {457: 2, 458: 4}
        nurse = color + 10
        for seed, floor, status, cell, exits in (
                (2, 0, 13, 0, {}), (2, 18, 12, egg, outward), (1, 0, 5, nurse, {}),
                (0x4001, 0, 5, nurse, inward), (1, 0, 12, nurse, outward)):
            case("DoNesting", 7, 9, nurse, 1, ant=nurse, floor=floor, seed=seed, status=status,
                 cell=cell, exits=exits)
        for seed, status, cell, other, health, walls, exits in (
                (2, 0, egg, egg, 100, 0, {}), (2, 0, egg, 0, 100, 0, {}),
                (2, 0, 0, 0, 0, 0, {}), (4, 0, worker, 0, 100, 0, {}),
                (1, 0, worker, 0, 100, 48, {}), (4, 8, 0, 0, 100, 0, outward),
                (1, 8, 0, 0, 100, 0, {}), (0x4000, 0, 0, 0, 100, 0, {})):
            case("DoNesting", 7, 9, worker, 2, seed=seed, status=status, cell=cell, other=other,
                 health=health, walls=walls, exits=exits, floor=17)
        for seed, health in ((1, 0), (2, 100)):
            case("DoNesting", 7, 9, color + 50, 6, ant=color + 50, seed=seed, health=health)

        for fn, ant in (("DoFoodIn", carrier), ("DoDigIn", worker), ("DoDigOut", worker)):
            extra = (2,) if fn == "DoDigIn" else ()
            gradient = {521: 4} if fn == "DoDigOut" else inward
            for tile, seed, health in ((0, 1, 100), (16, 1, 0), (0x30, 2, 100),
                                       (0x20, 1, 0), (0, 8, 100)):
                case(fn, 7, 9, ant, *extra, ant=ant, terrain={521: tile}, exits=gradient,
                     seed=seed, health=health, floor=17)
            for cell, other, player in ((enemy, enemy, 0), (enemy, 0, 0), (255, 0, 0), (255, 0, 1)):
                case(fn, 7, 9, ant, *extra, ant=ant, life={521: cell}, other=other, ox=8,
                     MeColor=player, exits=gradient)
            case(fn, 7, 1, ant, *extra, ant=ant, y=1, terrain={448: 24}, exits={449: 2, 448: 1},
                 MapA=bytes(8192))
            case(fn, 7, 9, ant, *extra, ant=ant, health=0)

        for caste in (1, 2, 6):
            ant = color + 8 * caste + 2
            case("DoDigIn", 7, 9, ant, caste, ant=ant, exits=inward, walls=0x20)
            case("DoDigIn", 7, 9, ant, caste, ant=ant, exits=inward, terrain={521: 0x14})
            case("DoDigIn", 7, 63, ant, caste, ant=ant, y=63)
        for x, seed in ((63, 1), (0, 3)):
            case("DoDigIn", x, 9, worker, 2, x=x, seed=seed)
        for caste in (2, 5, 6, 9, 10):
            ant = color + 8 * caste + 2
            case("DoDigOut", 7, 9, ant, ant=ant, exits={457: 3, 521: 4}, walls=0x30)
        for x, y, d in ((0, 9, 6), (63, 9, 2), (7, 63, 4)):
            ant = color + 16 + d
            case("DoDigOut", x, y, ant, ant=ant, x=x, y=y)

        for hole, surface in ((0, 0), (25, 0), (25, 0x51)):
            settings = {"HoleMap" + side: {7: hole}, "MapA": bytes([surface]) * 8192}
            case("GetOut", 7, y=1, terrain={448: 24}, mode=6, status=55, **settings)
            if side == "B":
                case("LeaveNestB", 7, 9, mode=3, **settings)
        case("GetOut", 7, y=1, seed=0, terrain={448: 24}, MapA=bytes(8192),
             **{"HoleMap" + side: {7: 45}})
        # Seed 2 retries north several times before finding a lateral step.
        for x, seed, walls in ((0, 0x8001, 0), (63, 1, 0), (7, 1, 0x20),
                               (7, 0x8001, 0x20), (7, 1, 0), (7, 0x8001, 0), (7, 2, 0)):
            case("GetOut", x, x=x, y=1, seed=seed, walls=walls, exits={64 * x: walls})


def compare(executable, only):
    with subprocess.Popen([Path(executable).resolve()], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True) as process:
        c = Compare(process, only)
        lists(c.run)
        digging(c.run)
        water_food(c.run, c.advanced)
        scents(c.run)
        tiles(c.run)
        objects(c.run)
        exchange(c.run)
        nest_actions(c.run)
        redraw(c.run)
        nests(c.run)
        c.report()
        process.stdin.close()
        if process.wait():
            raise RuntimeError("native driver failed")


def main(library, *only):
    # Test the unmodified CMake archive. Three unresolved calls share an
    # archive member with independently executable nest paths. Redirect them
    # to fatal guards only in this test link. Never run cases needing a guard.
    symbols = subprocess.check_output(["nm", "-u", library], text=True).split()
    defined = set(subprocess.check_output(["nm", "--defined-only", library], text=True).split())
    flags = []
    for name in ("is_surface_food", "is_surface_hole", "enter_nest"):
        symbol, = {s for s in symbols if name in s}
        if symbol in defined:
            continue
        flags.extend([f"-DGUARD_{name.upper()}=__wrap_{symbol}", f"-Wl,--wrap={symbol}"])
    with tempfile.TemporaryDirectory(dir=Path(library).parent) as tmp:
        exe = Path(tmp) / "sim_compare.exe"
        subprocess.run(["g++", "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror",
                        "-Icore/include", *flags, Path(__file__).with_suffix(".cpp"),
                        library, "-o", exe], check=True)
        compare(exe, only)


if __name__ == "__main__":
    main(*sys.argv[1:])
