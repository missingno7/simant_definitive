"""Run from the root with python -B tests/oracle/persistence_compare.py build/check/core/libsimant_core.a.

Run the locked original SaveGame and LoadGame with in-memory CRT file services.
The sound-off, Edit/Map-open session uses the original window change, Edit draw,
terrain selection, pause, feedback and RNG routines. No disk writes in recon.
"""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import types

from sim_compare import Original, messages
from worldgen_compare import address, b, decode, formats, r, read, sine, terrain_services


def resources():
    graphics = {(a.kind, a.id): a.payload for a in formats.database(
        (r / "assets/HCEGANT.NDX").read_bytes(), (r / "assets/HCEGANT.DAT").read_bytes())}
    rect = formats.window(graphics[0, 0])["objects"][4]["bounds"]
    knob = formats.picture(graphics[2, 1400])
    lists = [n for seg, count in messages.values() for n in (seg << 16, count)]
    return [*sine, *rect, knob["width"], knob["height"], *lists]


def native(exe, game=1, steps=0, full=False, data=None, mutate=False):
    numbers = resources() + ([-1] if data is None else [len(data), *data])
    output = subprocess.check_output([exe, str(game), str(steps), str(int(full)), str(int(mutate))],
                                     input=" ".join(map(str, numbers)), text=True)
    tick, output = output.split("\n", 1)
    before, middle, last = output.split("-\n")
    saved, after = middle.split("\n", 1)
    again, draws = last.splitlines()
    return (decode(before), bytes(map(int, saved.split())), decode(after),
            bytes(map(int, again.split())), draws, before, int(tick))


class Machine(b.Machine):
    def __init__(self, function, state, data, tick=0, startup=False):
        super().__init__(types.SimpleNamespace(function=b.functions.get(function),
                         vectors={b.exe.MANAGER_SEG * 16 + v.offset: v for v in b.exe.load().vectors}))
        self.first = address(function)
        self.last = self.first + b.functions.get(function)["size"]
        self.ranges = set()
        self.data = data
        self.pos = 0
        self.parts = []
        self.draws = []
        self.rng = {address("SRand" + str(1 << i)): f"Sm{(1 << i) - 1}" for i in range(1, 9)}
        self.srand1 = address("SRand1")
        self.rng[address("rand")] = "R"
        self.windows = []
        # Check both the table initializer and D02611's extra slot against
        # the initial image, before installing any state for the call.
        if startup:
            assert self.read(address("HistGraphColors"), 72) == state["HistGraphColors"]
            for name in ("AlistX", "AlistY", "AlistT"):
                assert self.read(address(name) + 1000, 1) == state[name][1000:]

        # FileSelect, file descriptor and user replies. All sizes, pointers,
        # record order and decisions remain in SIMANT.EXE.
        callbacks = {name: b.Callback(0, lambda *_: 0) for name in (
            "close sprintf WinPrintf ui_message_transient ui_choice_prompt ui_prompt_save_discard_cancel "
            "ui_message_acknowledge SetMenuEntries SetEditWinTitle win_ModeControlChanged "
            "win_CasteControlChanged ZapEuMapAt myBeginSound myBeginSong StopSong "
            "clip_SetWin clip_Off win_SetObjSelectedState edit_invalidate_life_cache EraseMapCursor "
            "gr_BitMapSize win_SetColorFromObjNum win_DrawBitMapAtObjNum").split()}
        callbacks.update(terrain_services())
        Original.payoff(self, callbacks, True)
        Original.transfer_map(self, callbacks)
        Original.graphics(self, callbacks)
        callbacks["win_GetObjRect"] = b.Callback(0, lambda *_: 0, pop=4)
        self.opened = set() if startup else {0, 0x100, 0x1200, 0x1300}
        callbacks["win_IsWinOpen"] = b.Callback(
            0, lambda vm, _: int(vm.reg("ax") in vm.opened))
        callbacks["win_Swap"] = b.Callback(2, self.swap)
        callbacks["win_Open"] = b.Callback(1, self.open_window)
        callbacks["PictStrnDialog"] = b.Callback(0, self.picture)
        callbacks["TickCount"] = b.Callback(0, lambda *_: (tick & 65535, tick >> 16))
        callbacks["FileSelect"] = b.Callback(2, self.select)
        callbacks["open"] = b.Callback(0, lambda *_: 4)
        callbacks["write"] = b.Callback(4, self.write_record)
        callbacks["read"] = b.Callback(4, self.read_record)
        entries = [(address(n), v) for n, v in state.items()]
        entries.append((b.symbol_address("sine_quadrant_resource"), b.words(0, 0x9000)))
        for seg, count in messages.values():
            tokens = [seg * 65536 + i for i in range(count)]
            entries.append((seg * 16, struct.pack(f"<{count+1}I", *tokens, 0)))
        entries.append((address("clip_window_z_order"), b.words(*sorted(self.opened), -32768)))
        # edit_load_terrain_tiles cache at DS:1A2E, initialized to the resident terrain.
        entries.append((b.match.DGROUP_SEG * 16 + 0x1a2e, state["TERRAINset"]))
        case = b.Case(function, args=[0] if function == "SaveGame" else [], writes=entries,
                      callbacks=callbacks, max_instructions=10000000, max_blocks=1500000)
        result = self.run(case)
        assert result["return"] == int(data is None or len(data) >= 48386), result["return"]

    def _on_block(self, cpu, pc, size, userdata):
        if self.first <= pc < self.last:
            self.ranges.add((pc, size))
        if pc == self.srand1:
            stack = self.reg("ss") * 16 + self.reg("sp") + 4
            self.draws.append("Sr" + str(int.from_bytes(self.read(stack, 2), "little")))
        elif pc in self.rng:
            self.draws.append(self.rng[pc])
        # Do not log a copy of every changed byte at every CRT and pixel call.
        if pc in self.callback_addresses:
            name, cb = self.callback_addresses[pc]
            unit = b.symbol(name).get("unit", "root")
            if pc != address(name) or unit in ("root", "S00") or unit in self.loaded_units:
                stack = self.reg("ss") * 16 + self.reg("sp") + 4
                args = struct.unpack("<" + "H" * cb.stack_words, self.read(stack, 2 * cb.stack_words))
                value = cb.handler(self, args)
                if name in ("win_Open", "win_Swap", "PictStrnDialog"):
                    return
                if isinstance(value, tuple):
                    self.set_reg("ax", value[0])
                    self.set_reg("dx", value[1])
                elif value is not None:
                    self.set_reg("ax", value)
                return self._return_far(cb.pop)
            hit = self.callback_addresses.pop(pc)
            try:
                return super()._on_block(cpu, pc, size, userdata)
            finally:
                self.callback_addresses[pc] = hit
        super()._on_block(cpu, pc, size, userdata)

    def picture(self, vm, args):
        # Immediate dismissal. win_Close exposes Edit, including the content
        # hook when clipped. Use the existing cdecl frame to pass the flags.
        if 0 not in self.opened:
            return self._return_far()
        stack = self.reg("ss") * 16 + self.reg("sp")
        self.cpu.mem_write(stack + 4, b.words(2))
        draw = b.symbol("win_DrawEditWindow")
        self._jump(draw["seg"], draw["off"])

    def swap(self, vm, args):
        # win_Swap dispatches the target's content hook synchronously.
        old, new = args
        assert {old, new} == {0x100, 0x1900}
        self.opened.discard(old)
        self.opened.add(new)
        draw = b.symbol("win_DrawMapWindow" if new == 0x100 else "win_DrawYardWindow")
        vector = b.match.vector_for(draw["unit"], draw["seg"], draw["off"])
        stack = self.reg("ss") * 16 + self.reg("sp")
        self.cpu.mem_write(stack + 4, b.words(3))
        self._jump(b.exe.MANAGER_SEG, vector.offset)

    def open_window(self, vm, args):
        # The default controls have no logical draw. For Edit, chain the real
        # draw hook after the real change hook (cdecl, one word in each case).
        win, = args
        self.windows.append(win)
        self.opened.add(win)
        if win in (0, 0x100):
            draw = b.symbol("win_DrawEditWindow" if win == 0 else "win_DrawMapWindow")
            vector = b.match.vector_for(draw["unit"], draw["seg"], draw["off"])
            target = (vector.offset, b.exe.MANAGER_SEG) if win else (draw["off"], draw["seg"])
            sp = self.reg("sp")
            stack = self.reg("ss") * 16 + sp
            self.cpu.mem_write(stack + 4, b.words(3))
            self.cpu.mem_write(stack - 4, b.words(*target))
            self.set_reg("sp", sp - 4)
        change = b.symbol("app_window_state_changed")
        self._jump(change["seg"], change["off"])

    def select(self, vm, args):
        off, seg = args
        self.cpu.mem_write(seg * 16 + off, b"A.ANT\0")
        return 1

    def write_record(self, vm, args):
        fd, off, seg, size = args
        assert fd == 4
        self.parts.append(self.read(seg * 16 + off, size))
        return size

    def read_record(self, vm, args):
        fd, off, seg, size = args
        assert fd == 4
        buf = self.data[self.pos:self.pos + size]
        if buf:
            self.cpu.mem_write(seg * 16 + off, buf)
        self.pos += len(buf)
        self.parts.append(buf)
        return len(buf)


def compare(exe, game=1, steps=0, full=False, data=None):
    pre, saved, post, again, draws, before, tick = native(exe, game, steps, full, data)
    writer = Machine("SaveGame", pre, None)
    check_stream(writer.parts, saved)
    data = saved if data is None else data
    reader = Machine("LoadGame", pre, data, tick, startup=game < 0)
    assert reader.pos == min(len(data), 48386)
    if len(data) >= 48386:
        assert reader.windows == ([4864, 4608, 256, 0] if game < 0 else [4864, 4608, 0])
        assert reader.parts == [v["raw"] for v in formats.save(data, allow_tail=True).values()]
    diff = []
    for key, value in post.items():
        dos = reader.read(address(key), len(value))
        if dos != value:
            changes = [(i, a, b) for i, (a, b) in enumerate(zip(dos, value)) if a != b]
            diff.append((key, len(changes), changes[:3]))
    assert not diff, diff[:15]
    assert draws == "".join(reader.draws)
    if len(data) >= 48386:
        # Re-save the DOS post-load state through the original file routine.
        dos_post = {k: reader.read(address(k), len(v)) for k, v in pre.items()}
        check_stream(Machine("SaveGame", dos_post, None).parts, again)
    print(f"type={game} steps={steps} full_list={full} bytes={len(data)}: "
          f"{len(pre)} bindings, {len(reader.draws)} draws matched", flush=True)
    return before, again


def check_stream(parts, saved):
    assert len(parts) == 307
    for part, (name, record) in zip(parts, formats.save(saved).items()):
        if part != record["raw"]:
            raise AssertionError(name)


def check_capture(data, again, changes):
    before, after = formats.save(data), formats.save(again)
    # Exact set for each capture. All post-load values are also checked
    # independently by the original LoadGame comparison above.
    different = {name for name in before if before[name] != after[name]}
    if different != changes:
        raise AssertionError(sorted(different ^ changes))
    assert after["GamePaused"]["values"] == [1]


def mutation(check, *args):
    try:
        check(*args)
    except AssertionError as error:
        if "YMapSeeds" not in str(error):
            raise
        print(check.__name__, "detected +1 byte offset in YMapSeeds")
        return
    raise AssertionError("missed offset mutation")


def captures(exe):
    base = r / "build/reference/sound-off-identity"
    known = {
        ("new-game-save", "A"): "GamePaused",
        ("load-from-save", "A"): "GamePaused MapPnt CastePopB",
        ("quick-game", "A"): "GamePaused MapPnt CastePopR RpopT",
        ("quick-game", "B"): "GamePaused MapPnt CastePopB BpopT CastePopR RpopT",
    }
    tested = 0
    for (scenario, file), names in known.items():
        path = base / scenario / "original/capture" / (file + ".ANT")
        if not path.exists():
            print("capture absent:", path)
            continue
        data = path.read_bytes()
        changes = set(names.split())
        _, again = compare(exe, data=data)
        check_capture(data, again, changes)
        if not tested:
            _, _, _, bad, *_ = native(exe, data=data, mutate=True)
            mutation(check_capture, data, bad, changes)
        print(path.name, scenario, "changed:", names)
        tested += 1
    return tested


def coverage(before):
    # Intersect decoded file records with the non-overlapping binding owners,
    # including short prefixes and the two cross-owner transfers.
    layout = formats.save_layout()
    spans = []
    for _, _, size, count, name in layout:
        start = address(name) if name != "(HistGraphColors + 20)" else address("HistGraphColors") + 20
        spans.append((start, start + size * count))
    total = 0
    fields = []
    for line in before.splitlines():
        name, kind, *items = line.split()
        width = struct.calcsize("<" + "bBhHiI"[int(kind)])
        base = address(name)
        for start, stop in spans:
            lo, hi = max(start - base, 0), min(stop - base, len(items) * width)
            if lo < hi:
                assert lo % width == hi % width == 0
                total += hi - lo
                fields.extend((name, lo // width, hi // width))
    assert total == 48386, total
    return fields


def continuation(exe, before):
    scenario = read(r / "build/current/handoff/scenarios-v2/quick-normal/scenario.json")
    assert scenario["commands"] == [{"command": "new_game", "game": "quick"},
                                    {"command": "speed", "speed": "normal", "after_step": 0}]
    seeds = scenario["seeds"]
    fields = coverage(before)
    numbers = [*resources(), scenario["steps"], seeds["S"], seeds["R"], *seeds["startup_ticks"], *fields]
    for mode in ("continue", "mutate", "later"):
        result = subprocess.check_output([exe, mode], input=" ".join(map(str, numbers)), text=True)
        if mode == "continue":
            assert result == "equal\n", result
        elif mode == "mutate":
            assert result.startswith("1 YMapSeeds "), result
        print("quick-normal", mode, result.strip(), flush=True)


def suite(exe):
    for game in range(4):
        before, _ = compare(exe, game)
        compare(exe, game, 37)
    compare(exe, 0, 7)  # load reaches RunTutor's eighth count and displays a lesson
    compare(exe, 3, 0, True)
    pre, bad, *_ = native(exe, mutate=True)
    mutation(check_stream, Machine("SaveGame", pre, None).parts, bad)
    _, saved, *_ = native(exe)
    compare(exe, -1, data=saved)
    for length in (0, 45741, 47967, 48385):
        compare(exe, data=bytes((17 * i + 55) % 256 for i in range(length)))
    compare(exe, data=saved + b"tail")
    # Terrain cache miss, paused spider palp draw and scent -> normal view.
    offsets = {n: pos for _, pos, _, _, n in formats.save_layout()}

    # DoAntSimA.queen-live-slot. Moved X and Y bytes are no longer
    # necessarily queen codes. Include the first AlistX alias of LifeA.
    for x, y in ((128, 0), (0, 64), (225, 29), (22, 255), (255, 65)):
        data = bytearray(saved)
        for key, value in (("AlistX", x), ("AlistY", y), ("AlistT", 17)):
            data[offsets[key]] = value
        compare(exe, data=bytes(data))

    def directed(game=1, **changes):
        data = bytearray(saved)
        for name, value in changes.items():
            struct.pack_into("<h", data, offsets[name], value)
        compare(exe, game, data=bytes(data))

    directed(TERRAINset=1, MapPlane=1, MapMode=7, MePlane=1, MeLocX=32,
             MeLocY=20, SpidOn=1, SpidX=512, SpidY=320, SMode=2, SpidDir=4)
    # A red queen death emits a picture. The visible spider on dismissal
    # draws S(4) before CountAnts draws S(6) to restart the colony.
    directed(ListIndexR=0, CurGameType=2, ColonyTotalRed=1, MapPlane=1, MePlane=1,
             MeLocX=32, MeLocY=20, SpidOn=1, SpidX=512, SpidY=192, SMode=2, SpidDir=4)
    directed(game=-1, MapPlane=0, MapMode=0, RainOn=1, QueenStorageB=2, SwarmCntB=2)
    for mode in range(4):
        directed(MapPlane=0, MapMode=0, YardMode=mode, RainOn=1, QueenStorageB=2, SwarmCntB=2)
    # These are accepted, including the negative list bound and cache hit.
    directed(TERRAINset=7, ListIndexA=-1, GameSpeed=6, MePlane=4, MapMode=20, YardMode=-2)
    continuation(exe, before)
    print(captures(exe), "original session captures")


if __name__ == "__main__":
    library = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(dir=library.parent) as tmp:
        exe = Path(tmp) / "persistence_compare.exe"
        subprocess.run(["g++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-Icore/include", "-Ireference/include",
                        Path(__file__).with_suffix(".cpp"), Path(library).parent.parent / "reference/libsimant_reference.a", library, "-o", exe], check=True)
        suite(exe)
