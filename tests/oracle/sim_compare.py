"""Differential simulation tests. Run from the repository root after tools/check.py.

python tests/oracle/sim_compare.py build/check/core/libsimant_core.a [function ...]

Use the locked DOS image under recon's behavior.Machine. Generate two worlds,
then advance one with original routines before taking the input snapshot.
Compare all bindings, returns, pointer outputs and TickCount call counts.
Directed mutations are inputs to both sides. No return, effect or draw from
the measured DOS invocation is available to the native implementation.
"""
import collections
from functools import partial
import itertools
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import types

from capstone import Cs, CS_ARCH_X86, CS_MODE_16

from worldgen_compare import (address, b, formats, function_name, functions, g as globals_by_name,
                              private, r, read, sine, terrain_services)
from startup_compare import session_handlers, startup


def message_lists():
    # LoadStringAnt reads the low byte of the kind 4 count. Test identities are also valid
    # far pointers in scratch memory. The native side never sees DOS addresses
    # as anything other than opaque token values.
    records = formats.database((r / "assets/SHARED.NDX").read_bytes(),
                               (r / "assets/SHARED.DAT").read_bytes())
    counts = {a.id: a.payload[1] for a in records if a.kind == 4}  # LoadStringAnt
    names = "WindPromptStrs SpiderMsgs BFightMsgs RFightMsgs EggMsgs QueenMsgs RestMsgs AdviceStrs"
    ids = (1010, 1210, 1220, 1230, 1240, 1250, 1260, 1020)
    return {name: (0x9300 + i * 0x10, counts[ids[i]]) for i, name in enumerate(names.split())}


messages = message_lists()


vectors = Path(os.environ.get("SIMANT_VECTORS", r / "build/current/handoff/vectors"))
coverage = read(vectors / "coverage.json")["functions"]
reporters = {"EggBalloons", "FightBalloons", "QueenBalloons", "RestBalloons"}
hooks = reporters | {"GotoMyAnt", "HistUpdate", "DoTroph", "EndGameDialog", "XferPatch",
         "processEdit", "processSpider", "YellowCommand", "YellowCommandKey", "CenterAnt",
         "AntMenu", "MapAreaEvent", "DoHealthSetY", "DoWarnSetB", "ResetYellowVars",
         "InitYelloAnt", "RandWorld",
         "SpecialXfer", "PlaceQueenInYard", "ProcYardEvent", "YardArea",
         "DoExpMenu", "SetExpTool", "EditToolsMenu", "MapToolsMenu", "MagnifyMenu",
         "processExp", "DoTool", "ReDrawMapEdit", "DropWall", "ConnectAll", "ConnectWall",
         "ExpDig", "ClearLifeB", "ClearLifeR", "FillDirtB", "FillDirtR", "ExpAddAnt",
         "ExpAddFood", "IncFoodHere", "ExpIncSmell", "SmoothMany", "SmoothACell",
         "GetSM", "SetSM", "ExpKillAnts",
         "ProcModeEvent", "ProcCasteEvent", "ProcMenu",
         "GotoSpider", "GotoBQueen", "GotoRQueen", "GotoMapPoint", "edit_scroll_and_redraw",
         "ProcMapEvent", "EditScentMenu", "CalcScore",
         "CheatKeys", "MysteryButton", "MapToYellowAnt",
         "ToggleHistButton", "ProcInfoEvent", "ui_choice_prompt",
         "AddBlackAnts", "AddRedAnts", "GrabMap", "GenerateTutorial",
         "YellowBirth", "YellowDeath", "SpiderDialog", "DoLaserFire",
         "win_EditChanged", "SetAlarmDropState", "MacTickCount", "ABS"}


def inventory():
    files = "ant_lists digging life_tiles maps_lists food_water_counts pheromones random".split()
    files += "black_nest red_nest surface_ants red_initiator yard strategy".split()
    files += "yellow_ant tutorial spider yard_creatures".split()
    paths = {f"src/simulation/{name}.c" for name in files}
    actions = {"reimplement_behaviour", "preserve_algorithm", "extract_side_effects"}
    for f in functions.values():
        decl = f["signature"].get("declaration", {})
        if ((decl.get("path") in paths and f["disposition"] in actions)
                or f["name"] in hooks):
            yield f["name"], f["signature"]


def leaders(name):
    """Static DOS basic blocks within this function only, split also at calls.

    Use the code from the owning overlay and skip embedded jump tables. Count a fall-through
    into a branch target even if Unicorn merged it into a larger translation.
    """
    f = b.functions.get(name)
    base, start = f["seg"] * 16, f["off"]
    if name in coverage:
        row = coverage[name]
        assert len(row["starts"]) == row["blocks_total"]
        return {base + int(pc.split(":")[-1], 16) for pc in row["starts"]}
    pos = base + start
    exe = b.exe.load()
    origin, data = (0, exe.image) if f["unit"] == "root" else exe.unit_bytes(f["unit"])
    result = {start}
    dis = Cs(CS_ARCH_X86, CS_MODE_16)
    instructions = []
    cursor = pos
    for table in sorted(f.get("jump_tables", []), key=lambda x: x["table"]):
        at, count = table["table"], table["count"]
        instructions.extend(dis.disasm(data[cursor-origin:at-origin], cursor-base))
        result.update(struct.unpack_from(f"<{count}H", data, at-origin))
        cursor = at + count * 2
    instructions.extend(dis.disasm(data[cursor-origin:pos+f["size"]-origin], cursor-base))
    assert instructions[-1].address + instructions[-1].size == start + f["size"], name
    for ins in instructions:
        op = ins.mnemonic
        branch = op.startswith(("j", "loop"))
        if branch and ins.op_str[0].isdigit():
            result.add(int(ins.op_str, 0))
        elif branch:
            assert base + ins.address in {t["site"] for t in f["jump_tables"]}, name
        if (branch and op != "jmp") or op in ("lcall", "call"):
            result.add(ins.address + ins.size)
    assert result <= {i.address for i in instructions}, name
    return {base + off for off in result}


class Original(b.Machine):
    draws = None
    masked = {address("SRand" + str(1 << i)): f"Sm{(1 << i) - 1}" for i in range(1, 9)}
    masked[address("rand")] = "R"
    ranged = address("SRand1")

    command_pages = None

    def _on_block(self, cpu, pc, size, userdata):
        if self.draws is not None:
            if pc == self.ranged:
                stack = self.reg("ss") * 16 + self.reg("sp") + 4
                self.draws.append("Sr" + str(self.word(stack)))
            elif pc in self.masked:
                self.draws.append(self.masked[pc])
        if self.first <= pc < self.last and (self.unit == "root" or self.unit in self.loaded_units):
            self.ranges.add((pc, size))
        if pc in self.callback_addresses:
            name, _ = self.callback_addresses[pc]
            unit = b.symbol(name).get("unit", "root")
            # A different overlay may occupy the same physical address.
            if pc == address(name) and unit != "root" and unit not in self.loaded_units:
                entry = self.callback_addresses.pop(pc)
                try:
                    return super()._on_block(cpu, pc, size, userdata)
                finally:
                    self.callback_addresses[pc] = entry
        elif self.command_pages:
            for unit, start, stop, name in self.command_pages.get(pc >> 10, ()):
                if start <= pc < stop and (unit == "root" or unit in self.loaded_units):
                    self.callees[name].add((pc, size))
        super()._on_block(cpu, pc, size, userdata)

    def invoke(self, name, args, state, keys=0, ticks=(1000, 1001), opened=False, repeat=1,
               front=0, complete=0, map_open=False, end=(0, -1), dismiss=0):
        f = b.functions.get(name)
        self.unit = f["unit"]
        self.first = address(name)
        self.last = self.first + f["size"]
        self.ranges = set()
        self.pending_selections = 0
        self.callees = collections.defaultdict(set)
        self.command_pages = collections.defaultdict(list)
        for callee in command_helpers.get(name, ()):
            entry = b.functions.get(callee)
            start = address(callee)
            stop = start + entry["size"]
            for page in range(start >> 10, (stop >> 10) + 1):
                self.command_pages[page].append((entry["unit"], start, stop, callee))
        # Install the full snapshot outside the undo log after undoing the
        # previous call. No unbound bytes from that call survive the reset.
        self._reset()
        if self.unit != "root" and self.unit not in self.loaded_units:
            self.loaded_units.clear()
            self._load_overlay(self.unit)
        self.cpu.mem_write(address("clip_window_z_order"), b.words((-1, 0, 256, 4608, 4864, 0x1500, 0x1900)[front]))
        for key, data in state.items():
            self.cpu.mem_write(address(key), data)
        self.cpu.mem_write(b.symbol_address("sine_quadrant_resource"), b.words(0, 0x9000))
        # Opaque, distinct non-null identities. No string content required.
        for seg, count in messages.values():
            tokens = [seg * 65536 + i for i in range(count)]
            self.cpu.mem_write(seg * 16, struct.pack(f"<{count+1}I", *tokens, 0))
        self.cpu.mem_write(0x417, bytes([keys]))
        tick_stream = itertools.chain(ticks, range(ticks[0] + len(ticks), ticks[0] + 1024))

        self.tick_count = 0

        def clock(vm, argv):
            self.tick_count += 1
            tick = next(tick_stream)
            return tick & 65535, tick >> 16

        # Hardware and window observations only. DOS runs the simulation callees.
        callbacks = {key: b.Callback(0, lambda *_: 0) for key in (
            "ZapEuMapAt myBeginSound myBeginSong clip_SetWin clip_Off "
            "win_SetObjSelectedState SetMenuEntries edit_invalidate_life_cache"
        ).split()}
        callbacks["win_IsWinOpen"] = b.Callback(0, lambda *_: int(opened))
        if repeat == 1:
            self.graphics(callbacks)
            # Empty modal redraw/event schedule. Keep the actual clock checks,
            # fight/death algorithms, direction and sound-variant draws.
            for key in ("PictureDialog SetSimCursor win_redraw_current_clip "
                        "myDelay win_Events win_FlushEvents kbd_poll_bios_key win_PrintfAtObj "
                        "win_LockWin win_UnlockWin win_Open win_Close win_SetObjBitmap "
                        "DialogWaitInit clip_SubInclude free db_PurgeObject").split():
                callbacks[key] = b.Callback(0, lambda *_: 0)
            # PictStrnDialog counts a synthetic one-line list before calling
            # the picture window. No text or pixels enter the simulation.
            self.cpu.mem_write(0x98000, b.words(8, 0x9800, 0, 0, 0))
            callbacks["LoadStringAnt"] = b.Callback(0, lambda *_: (0, 0x9800))
            callbacks["win_GetObjRect"] = b.Callback(0, lambda *_: 0, pop=4)
            callbacks["win_DrawBitMap"] = b.Callback(0, lambda *_: 0)
            abort_polls = itertools.count()
            callbacks["DialogAbortOrCont"] = b.Callback(
                0, lambda *_: int(next(abort_polls) >= dismiss))
            if name == "SpiderDialog" and front:
                callbacks["win_Events"] = b.Callback(0, lambda *_: 1)
            polls = itertools.count()
            callbacks["mySongIsDone"] = b.Callback(0, lambda *_: int(next(polls) >= complete))
            callbacks["win_IsWinOpen"] = b.Callback(
                0, lambda vm, _: int(map_open if vm.reg("ax") == 256 else opened))
            self.cpu.mem_write(address("clip_active_list_offset"), b.words(0, 0x9700))
            self.cpu.mem_write(0x97000, b.words(0, 0 if front else 0x8000, 100, 100))
        callbacks["TickCount"] = b.Callback(0, clock)
        callbacks["win_DrawHistoryWindow"] = b.Callback(0, lambda *_: 0)
        if end[1] >= 0:
            self.outcome(callbacks, *end)
            callbacks.update(terrain_services())
        if name in ("XferPatch", "GenerateTutorial", "RandWorld"):
            if name == "XferPatch" and map_open:
                self.transfer_map(callbacks)
            callbacks.update(terrain_services())
            callbacks["gr_BitMapSize"] = b.Callback(0, lambda *_: 0)
        if name == "GenerateTutorial":
            for key in ("win_ModeControlChanged", "win_CasteControlChanged", "UpdateEdit"):
                callbacks[key] = b.Callback(0, lambda *_: 0)
        if name in ("SimColonies", "DoSimYard") and struct.unpack("<h", state["CurGameType"])[0] == 2:
            self.payoff(callbacks, map_open)
        argv = list(args)
        if name == "EatMyFood" and len(args) > 1:
            self.eating(callbacks, args[1], front)
            argv = [args[0]]
        if name == "AntMenu":
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 10, 10, 0, 0))
            callbacks["win_DoProxMenu"] = b.Callback(0, lambda *_: args[0])
            argv = [0, 0x9200]
        if name == "MapAreaEvent" and len(args) == 3:  # forwarded selection
            x, y, action = args
            self.cpu.mem_write(address("map_viewport_rect"), b.words(2, 4, 514, 260))
            self.cpu.mem_write(address("mapXsize"), b.words(4))
            self.cpu.mem_write(address("mapYsize"), b.words(4))
            flags = 0x4000 if action else 0x800
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, flags, 2 + x*4, 4 + y*4, 0, 0))
            callbacks["myButton"] = b.Callback(0, lambda *_: 0)
            argv = [0, 0x9200]
        if name == "processEdit":
            x, y, action = args[:3]
            left, top, _, _ = struct.unpack("<4h", state["editTileRect"])
            ox, oy = struct.unpack("<2h", state["MapPnt"])
            h = left + (x - ox) * struct.unpack("<h", state["tileWidth"])[0]
            v = top + (y - oy) * struct.unpack("<h", state["tileHeight"])[0]
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, action * 0x2000, h, v, 0, 0))
            argv = [0, 0x9200]
            held = len(args) > 3 and args[3]
            if held:
                self.experiment_events(callbacks, "MagnifyMenu", (), state, front, opened, map_open)
            callbacks["myButton"] = b.Callback(0, lambda *_: int(held))
            callbacks["win_GetEvent"] = b.Callback(0, lambda *_: 0, pop=4)
        if name in ("YardArea", "ProcYardEvent", "PlaceQueenInYard", "SpecialXfer"):
            argv = self.yard_events(callbacks, name, args, map_open)
        if name == "YellowDeath" and len(args) > 1:
            self.yard_events(callbacks, "SpecialXfer", args[1:], map_open)
            argv = [args[0]]
        if name == "DoAntSim" and args:
            self.yard_events(callbacks, "SpecialXfer", args, map_open)
            argv = []
        if name in ("DoExpMenu", "EditToolsMenu", "MapToolsMenu", "MagnifyMenu",
                    "processExp", "DoTool", "ReDrawMapEdit"):
            argv = self.experiment_events(callbacks, name, args, state, front, opened, map_open)
        if name in ("DoHealthSetY", "DoWarnSetB"):
            # A gauge exactly 100 pixels tall makes the semantic input invertible.
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 100 - args[0], 0, 0))
            argv = [0, 0x9200]
            def gauge(vm, ptr):
                vm.write(ptr[1] * 16 + ptr[0], b.words(0, 0, 12, 100))
                return 0
            callbacks["win_GetObjRect"] = b.Callback(2, gauge, pop=4)
        if name == "ToggleHistButton":
            callbacks["win_MakeObjUnselected"] = b.Callback(0, lambda *_: 0)
            argv = [0x1503 + args[0]]
        if name == "ui_choice_prompt":
            def choose(vm, argv):
                vm.write(argv[0] + argv[1]*16 + 12, b.words(0x900 + args[1]))
            callbacks["input_pop_event"] = b.Callback(2, choose)
            callbacks["input_event_count"] = b.Callback(0, lambda *_: 1)
            callbacks["gfx_center_cell_rect"] = b.Callback(0, lambda *_: 0)
            callbacks["gfx_cell_rect_to_pixels"] = b.Callback(0, lambda *_: (16, 0x9200))
            for key in ("kbd_drain_bios_chars kbd_poll_bios_key GSaveRect GRectFill GRectOutline "
                        "ui_draw_centered_message_lines ui_draw_horizontal_button input_capture_screen "
                        "input_remove_object_rect input_release_screen_capture gfx_restore_and_free_rect").split():
                callbacks[key] = b.Callback(0, lambda *_: 0)
            self.cpu.mem_write(0x92000, b"Choose\0")
            argv = [0, 0x9200, args[0]]
        if name == "ProcInfoEvent":
            callbacks["PointInRect"] = b.Callback(0, lambda *_: 1)
            callbacks["win_DrawWindow"] = b.Callback(0, lambda *_: 0)
            callbacks["PopUpInfoWindow"] = b.Callback(0, lambda *_: 0)
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 1, 1, 0x502, 0))
            # One content hit in the caller's decoded card (struct HotSpot).
            self.cpu.mem_write(b.match.DGROUP_SEG*16 + 0x8c22, b.words(1, 0))
            self.cpu.mem_write(0x4ee5*16 + 0x280, b.words(0, 0, 4, 4, args[0]))
            argv = [0, 0x9200]
        if name == "CheatKeys":
            # Last key of each recognized sequence, read from the locked code table.
            code = self.read(address("cheat_code_table") + args[0]*4, 4)
            self.cpu.mem_write(address("cheat_key_prefix"), code[:3] + bytes(1))
            self.cpu.mem_write(address("cheat_key_count"), b.words(3))
            argv = [code[3] ^ 255]
            if args[0] == 20:
                self.payoff(callbacks, map_open)
        if name == "MysteryButton":
            callbacks["myBeginSoundReverse"] = b.Callback(0, lambda *_: 0)
        if name == "MapToYellowAnt":
            def button(vm, argv):
                vm.write(argv[0] + argv[1]*16, b.words(0, 0, 20, 20))
            callbacks["win_GetObjRect"] = b.Callback(2, button, pop=4)
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 9 if args[0] else 10, 0, 0, 0))
            argv = [0, 0x9200]
        if name == "EditScentMenu":
            callbacks["win_DoProxMenu"] = b.Callback(0, lambda *_: args[0])
            argv = []
        if name == "MapAreaEvent" and len(args) == 2:  # centre the Edit view
            for key in ("EraseMapCursor", "DrawMapCursor", "GetMousePos", "myButton"):
                callbacks[key] = b.Callback(0, lambda *_: 0)
            callbacks["PointInRect"] = b.Callback(0, lambda *_: 1)
            width = 128 if state["MapPlane"] == b.words(1) else 64
            for key, value in (("multiplier", width), ("mapXsize", 2), ("mapYsize", 2)):
                self.cpu.mem_write(address(key), b.words(value))
            self.cpu.mem_write(address("map_viewport_rect"), b.words(0, 0, 256, 128))
            x = args[0] + (32 if width == 64 else 0)
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 2*x, 2*args[1], 0, 0))
            argv = [0, 0x9200]
        if name in ("ProcMenu", "ProcModeEvent", "ProcCasteEvent", "ProcMapEvent"):
            code = args[0]
            if name == "ProcMapEvent":
                callbacks["win_ToTop"] = b.Callback(0, lambda *_: 0)
            elif name == "ProcMenu":
                if 0x21 <= code <= 0x24:
                    self.payoff(callbacks, False)
                del callbacks["SetMenuEntries"]
                for key in ("SetMenuItemState", "SetMenuOptionText"):
                    callbacks[key] = b.Callback(0, lambda *_: 0)
            else:
                caste = name == "ProcCasteEvent"
                code += 0x1303 if caste else 0x1203
                for key in ("win_MakeGroupInvisible win_MakeGroupVisible win_DrawCasteWindow "
                            "win_DrawModeWindow GetMousePos StillDown BoundPointToTri").split():
                    callbacks[key] = b.Callback(0, lambda *_: 0)
                callbacks["IsPointInIsoTri"] = b.Callback(0, lambda *_: 1)

                def weights(vm, argv):
                    # The accepted point's logical coordinates are caller inputs.
                    vm.write(argv[0] + argv[1]*16, b.words(*args[1:]))
                callbacks["GetTriLatDist"] = b.Callback(2, weights)
            self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 0, code, 0))
            argv = [0, 0x9200]
        outputs = 5 if name == "GetAntIndex" else 1 if name in ("FindLifeAt", "FindEggAt") else 0
        if name == "CalcScore":
            argv = [0, 0x9200]
        if name == "CheckMyBestDirs":
            outputs = 1
        if name in ("GetMyRandDirs", "GetMyInitialRandDir"):
            outputs = 2
            initial, argv = argv[:2], argv[2:]
        else:
            initial = range(-123, -123 - outputs, -1)
        if outputs:
            self.cpu.mem_write(0x92000, b.words(*initial))
            pointers = [v for i in range(outputs) for v in (2 * i, 0x9200)]
            argv = argv + pointers if outputs == 5 else pointers + argv
        kind = {"void": "void", "signed int": "s16", "signed long": "s32",
                "signed long int": "s32"}[signatures[name]["type"]["returns"]["name"]]
        case = b.Case(f"{name}{args}", args=argv, callbacks=callbacks, return_kind=kind,
                      max_instructions=3000000, max_blocks=500000)
        result = self.run(case, original_entry=f)
        if self.pending_selections:
            raise AssertionError(f"{name}: {self.pending_selections} unconsumed SpecialXfer events")
        for _ in range(1, repeat):
            result = self.run(case, original_entry=f, preserve=True)
        values = [] if kind == "void" else [result["return"]]
        if name in ("DoExpMenu", "EditToolsMenu", "MapToolsMenu"):
            values.append(self.button_polls)
        if name == "EatMyFood" and len(args) > 1:
            assert self.sounds[:2] == [42, 45]
            assert self.overlays in ([], [0x2397])
            values = [int(bool(self.overlays)), *struct.unpack("<ih", self.read(
                b.match.DGROUP_SEG * 16 + 0x8ba8, 6))]
        if name == "CalcScore":
            values.extend(struct.unpack("<8h", self.read(0x92000, 16)))
        values.extend(struct.unpack(f"<{outputs}h", self.read(0x92000, 2 * outputs)) if outputs else ())
        post = {key: self.read(address(key), len(data)) for key, data in state.items()}
        return values, post

    def eating(self, callbacks, route, front):
        # logical-ops/verify.py::eating_dialog. Run real delays, event
        # translation, close, exposure and content hooks with an empty clip.
        payload = next(a.payload for a in formats.database(
            (r / "assets/HCEGANT.NDX").read_bytes(), (r / "assets/HCEGANT.DAT").read_bytes())
            if a.kind == 0 and a.id == 26)
        obj = formats.window(payload)["objects"][0]
        seg = 0x8100
        base = 16 * seg
        dg = b.match.DGROUP_SEG * 16
        queue = {1: [0xfa06], 2: [0xf083], 4: [0xff00], 5: [0x1a00]}.get(route, [])
        windows = [0x1900, 0] if front == 6 else [0]
        self.sounds = []
        self.overlays = []

        def pop(vm, args):
            vm.write(args[0] + 16*args[1], b.words(0, 0, 0, 0, 8 if route == 5 else 0,
                                                  8, queue.pop(0), 0))

        def rect(vm, args):
            vm.write(args[0] + 16*args[1], b.words(2, 4, 100, 100))

        def remove(vm, _):
            vm.write(address("clip_window_z_order"), b.words(*windows, 0x8000))

        if front == 6:
            self.payoff(callbacks, False)
            hook = b.symbol("win_DrawYardWindow")
            v = b.match.vector_for(hook["unit"], hook["seg"], hook["off"])
            self.cpu.mem_write(address("win_drawHooks") + 25*4, b.words(v.offset, b.exe.MANAGER_SEG))
            for key in ("gr_BitMapSize", "DrawSimColonies"):
                callbacks[key] = b.Callback(0, lambda *_: 0)
        for key in ("win_Events", "win_Close", "DialogWaitInit", "DialogAbortOrCont",
                    "win_FlushEvents", "myDelay"):
            callbacks.pop(key)
        for key in ("snd_service_pending win_deactivate_pointer_regions win_activate_pointer_regions "
                    "clip_set_desktop_region win_redraw_desktop_menu win_LockWinHigh sprintf "
                    "win_SetColorFromObjNum win_DrawBitMapAtObjNum StillDown").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        callbacks.update(
            win_GetObjRect=b.Callback(2, rect, pop=4),
            input_event_count=b.Callback(0, lambda *_: len(queue)),
            input_pop_event=b.Callback(2, pop),
            kbd_poll_bios_key=b.Callback(0, lambda *_: int(route == 3 and len(self.sounds) == 2)),
            kbd_read_key_code=b.Callback(0, lambda *_: 27),
            win_IsWinOpen=b.Callback(0, lambda vm, _: vm.word(base + 28) & 512),
            win_WinAddr=b.Callback(0, lambda *_: (0, seg)),
            win_ObjAddr=b.Callback(0, lambda *_: (obj["offset"], seg)),
            win_locked_resource_ptr=b.Callback(0, lambda *_: (0, seg)),
            clip_KillWin=b.Callback(1, remove),
            clip_restrict_rect=b.Callback(2, lambda *_: 0),
            clip_SubExclude=b.Callback(2, lambda *_: 0),
            win_DrawBitMap=b.Callback(0, lambda vm, _: self.overlays.append(vm.reg("bx"))),
            myBeginSound=b.Callback(3, lambda vm, args: self.sounds.append(args[0])))
        neutral = b.symbol(function_name("snd_yellow_ant_hook_noop"))
        for off in (0x62e4, 0x62e8, 0x62f4, 0x62e0):
            self.cpu.mem_write(dg + off, b.words(neutral["off"], neutral["seg"]))
        hook = b.symbol("win_DrawEditWindow")
        self.cpu.mem_write(address("win_drawHooks"), b.words(hook["off"], hook["seg"]))
        self.cpu.mem_write(address("clip_window_z_order"), b.words(0x1a00, *windows, 0x8000))
        self.cpu.mem_write(address("clip_active_list_offset"), b.words(512, seg))
        self.cpu.mem_write(base, payload)
        self.cpu.mem_write(base + 514, b.words(0x8000))
        self.cpu.mem_write(base + 28, b.words(0x843 | 512))
        self.cpu.mem_write(dg + 0x8ba8, b.words(100, 0, 5400))
        self.cpu.mem_write(address("gfx_screen_width_pixels"), b.words(320))

    def yard_events(self, callbacks, name, args, map_open):
        self.payoff(callbacks, map_open)
        if name == "SpecialXfer":
            def to_top(vm, _):
                vm.write(address("clip_window_z_order"), b.words(0x1900))
                return 0
            callbacks["win_ToTop"] = b.Callback(0, to_top)
        callbacks.update(terrain_services())
        for key in ("gr_BitMapSize InvertPatch DrawSimColonies win_MakeObjUnselected").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        self.cpu.mem_write(address("map_viewport_rect"), b.words(2, 4, 320, 160))
        self.cpu.mem_write(address("gfx_screen_width_pixels"), b.words(640))
        ox, oy = struct.unpack("<2h", self.read(address("yard_screen_origin"), 4))

        def event(x, y, code=0x1902, flags=0):
            return b.words(0, 0, 0, flags, 2 + ox + x * 28 - y * 10, 4 + oy + y * 10, code, 0)

        argv = []
        if name in ("ProcYardEvent", "YardArea"):
            if name == "YardArea":
                ev = event(*args[:2], flags=args[2] * 0x2000)
                args = ()
            else:
                ev = event(0, 0, args[0])
                args = args[1:]
            self.cpu.mem_write(0x92000, ev)
            argv = [0, 0x9200]
        choices = iter(zip(args[::2], args[1::2]))
        if name == "SpecialXfer":
            self.pending_selections = len(args) // 2

        def get_event(vm, ptr):
            vm.write(ptr[1] * 16 + ptr[0], event(*next(choices)))
            if name == "SpecialXfer":
                self.pending_selections -= 1
            return 1

        callbacks["win_GetEvent"] = b.Callback(2, get_event, pop=4)
        return argv

    def experiment_events(self, callbacks, name, args, state, front, opened, map_open):
        if map_open:
            self.transfer_map(callbacks)
        for key in ("ButtonHeldInit ButtonHeldEnd ButtonHeld win_DrawBitMapAtObjNum "
                    "win_SetColorFromObjNum SetEditWinTitle _win_SetProxItem").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        callbacks["win_GetObjSize"] = b.Callback(0, lambda *_: 0, pop=4)
        callbacks["win_IsWinOpen"] = b.Callback(0, lambda vm, _: int(
            {0: opened, 0x100: map_open, 0x900: True, 0x1d00: True}.get(vm.reg("ax"), False)))
        for key in ("CasteStr", "EggStr", "ModeStr", "LoadStr"):
            self.cpu.mem_write(address(key), b.words(0, 0x9800))
        if name == "processExp":
            # One logical tile for each held-button read. Invert only the
            # presentation coordinate conversion in processExp.
            samples = iter(zip(args[2::2], args[3::2]))
            held = iter([1] * (len(args) // 2 - 1) + [0])
            def mouse(vm, ptr):
                x, y = next(samples)
                if front == 2:
                    x = (x + (32 if struct.unpack("<h", state["MapPlane"])[0] > 1 else 0)) * 4
                    y *= 4
                else:
                    ox, oy = struct.unpack("<2h", state["MapPnt"])
                    left, top, _, _ = struct.unpack("<4h", state["editTileRect"])
                    x = (x - ox) * struct.unpack("<h", state["tileWidth"])[0] + left
                    y = (y - oy) * struct.unpack("<h", state["tileHeight"])[0] + top
                vm.write(ptr[1] * 16 + ptr[0], b.words(x, y))
                return 0
            self.cpu.mem_write(address("map_viewport_rect"), b.words(0, 0, 512, 256))
            callbacks["myButton"] = b.Callback(0, lambda *_: next(held))
            callbacks["GetMousePos"] = b.Callback(2, mouse)
            return [*args[:2], 0]
        if name not in ("DoExpMenu", "EditToolsMenu", "MapToolsMenu"):
            return list(args)
        item, subtype = args[:2]
        accept = len(args) > 2
        self.button_polls = 0
        callbacks["win_DoProxMenu"] = b.Callback(0, lambda *_: item)
        callbacks["kbd_poll_bios_key"] = b.Callback(0, lambda *_: int(item == -1))
        callbacks["kbd_read_key_code"] = b.Callback(0, lambda *_: 27)
        callbacks["win_IsWinInFront"] = b.Callback(0, lambda *_: 1)
        self.cpu.mem_write(address("clip_window_z_order"), b.words(0x900))
        # A direct menu click, or a proxy on the parent followed by one
        # on its submenu. DOS decodes and stores the subtype itself.
        if subtype < 0:
            events = iter([0x902 + item])
        else:
            submenu = (-1, 12, 15, 16, 17, 13, 14)[item]
            events = iter([0xfa09, 0xfa00 + submenu, (submenu << 8) + subtype + 2])
            choices = iter([item + 2, subtype + 2])
            # Each proximity event reaches ButtonHeld+7. In logical-v2 the
            # submenu accepts a third event instead of releasing the button.
            def button(vm, argv):
                self.button_polls += 1
                return int(accept or self.button_polls == 1)

            callbacks["win_GetProxEvent"] = b.Callback(0, lambda *_: next(choices))
            callbacks["ButtonHeld"] = b.Callback(0, button)

        def menu_event(vm, ptr):
            if accept and self.button_polls:
                vm.write(address("clip_window_z_order"), b.words(submenu << 8))
            vm.write(ptr[1] * 16 + ptr[0], b.words(0, 0, 0, 0, 0, 0, next(events), 0))
            return 1
        callbacks["win_GetEvent"] = b.Callback(2, menu_event, pop=4)
        return [0, 0] if name == "DoExpMenu" else []

    def transfer_map(self, callbacks):
        # Open Map only. Pixel buffers and graphics hooks have no simulation effects.
        callbacks["win_IsWinOpen"] = b.Callback(0, lambda vm, _: int(vm.reg("ax") == 0x100))
        for key in ("map_generate_surface_colours map_generate_nest_colours map_dispatch_scaled_bitmap "
                    "EraseMapCursor DrawMapCursor DrawMapSpider win_DrawBitMap win_PrintfAtObj "
                    "win_DrawHBar clip_SubInclude").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        target = b.symbol("ed_MoveTo")
        for key in ("gfx_fill_rect_hook", "gfx_put_picture_hook"):
            self.cpu.mem_write(address(key), b.words(target["off"], target["seg"]))
        for key in ("mapXsize", "mapYsize"):
            self.cpu.mem_write(address(key), b.words(4))

    def payoff(self, callbacks, map_open):
        # Execute explicit DrawYard calls, with no extra window-manager
        # draw hooks. The caller schedules payoff dismissal.
        def swap(vm, args):
            nonlocal map_open
            map_open = False
            return 0

        callbacks["win_Swap"] = b.Callback(0, swap)
        callbacks["win_IsWinOpen"] = b.Callback(
            0, lambda vm, _: int(vm.reg("ax") == (0x100 if map_open else 0x1900)))
        callbacks["win_GetObjRect"] = b.Callback(0, lambda *_: 0, pop=4)
        callbacks["hanim_MakeAnimSet"] = b.Callback(0, lambda *_: (1, 0))
        for key in ("win_LockWin win_UnlockWin win_Open win_Close win_SetObjBitmap "
                    "win_MakeObjVisible win_MakeObjInvisible win_DrawObjectNum win_MakeObjSelected "
                    "win_MakeGroupUnselected win_YardClosed SetMapTitle clip_Push clip_Pop WinPrintf "
                    "hanim_AddAnimObject hanim_SetObjectPos hanim_RemoveAnimObject hanim_RenderAnimSet "
                    "win_ObjFormatPrint EraseYardCursor DrawYardCursor win_SetColorNum "
                    "myDelay DialogWaitInit font_SetFont mem_Free font_make_display_bitmap").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)

    def outcome(self, callbacks, completed, scenario):
        # The completed case spans two polls to exercise the one-shot latch.
        # The other dismisses immediately. Both poll on dismissal too.
        # Run the real NewGame with a fresh choice, as in worldgen_compare.
        for key in ("win_Open win_Close font_SetFont win_PrintfAtObj DialogWaitInit "
                    "SetEditWinTitle OpenCasteWindow OpenModeWindow OpenEditWindow "
                    "SetMapTitle WinPrintf win_MakeGroupUnselected "
                    "win_MakeObjSelected UpdateEdit gr_BitMapSize win_ModeControlChanged "
                    "win_CasteControlChanged InvalEuMap").split():
            callbacks[key] = b.Callback(0, lambda *_: 0)
        callbacks["win_GetObjRect"] = b.Callback(0, lambda *_: 0, pop=4)
        checks = iter((1, 1, 0) if completed else (1, 0))
        events = iter((0, 1) if completed else (1,))
        callbacks["win_IsWinOpen"] = b.Callback(0, lambda *_: next(checks, 1))
        callbacks["win_Events"] = b.Callback(0, lambda *_: next(events))
        callbacks["DialogAbortOrCont"] = b.Callback(0, lambda *_: 0)
        callbacks["mySongIsDone"] = b.Callback(0, lambda *_: completed)
        callbacks["DoScenario"] = b.Callback(0, lambda *_: 0x200 + (6, 2, 3, 4)[scenario])
        callbacks["win_is_zoomed"] = b.Callback(0, lambda *_: 1)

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
                    "gfx_mask_to_buffer_hook", "gfx_buffer_intersection_hook",
                    "gfx_draw_line_hook", "gfx_fill_rect_hook"):
            self.cpu.mem_write(address(key), b.words(target["off"], target["seg"]))
        self.cpu.mem_write(address("edit_tile_renderer_kind"), b.words(1))
        # Synthetic 16x16 balloon bitmap and a separate composition buffer.
        self.cpu.mem_write(0x95000, b.words(0, 0, 0, 0, 16, 16))
        callbacks["MakeBalloon"] = b.Callback(0, lambda *_: (1, 0))
        callbacks["mem_Alloc"] = b.Callback(0, lambda *_: (2, 0))
        callbacks["mem_Lock"] = b.Callback(2, lambda _, args: (0, 0x9500 if args[0] == 1 else 0x9600))


command_helpers = {
    "ProcMenu": ("SetMenuEntries", "SetPause", "SetEditMode", "SetMapPlane", "SetYardMode"),
    "MapToYellowAnt": ("AddSomeAnts", "KillSomeAnts", "AddFood", "SubtractFood"),
    "ProcMapEvent": ("SetMapModeAnt",),
    "MapAreaEvent": ("CenterEdit",),
    "ProcCasteEvent": ("cvtLevels2IdealCaste",),
}


def selector(fn, args, keys):
    """Split shared handler coverage by semantic input, independently of DOS outputs."""
    if fn == "ProcMenu":
        item = args[0]
        if item <= 0x24:
            return "yard_mode"
        if item <= 0x28:
            return "plane"
        if item <= 0x36:
            return "options.toggle"
        return "pause_toggle" if item == 0x41 else "speed"
    if fn in ("ProcModeEvent", "ProcCasteEvent"):
        button = args[0]
        if button <= 2:
            return "automatic"
        if button <= 5:
            return "preset"
        return "weights" if button == 10 else "display_toggle"
    if fn == "MapToYellowAnt":
        return ("remove_" if keys & 8 else "add_") + ("ants" if keys & 3 else "food")
    if fn == "ProcMapEvent":
        return "map_traces_toggle" if args[0] == 0x10e else "map_scent"
    if fn == "EditScentMenu":
        return "cancel_popup" if args[0] < 0 else "edit_scent"
    if fn == "ProcInfoEvent":
        return "back" if args[0] == 1 else "follow_link" if args[0] > 1 else "popup"
    if fn == "CheatKeys":
        return f"row {args[0]:02}"
    if fn == "MapAreaEvent":
        return "center_tile"


class Compare:
    def __init__(self, process, only):
        self.process = process
        self.only = only
        self.counts = collections.Counter()
        self.world_index = collections.Counter()
        self.blocks = {}
        self.hit = collections.defaultdict(set)
        self.by_selector = collections.Counter()
        self.selector_hit = collections.defaultdict(set)
        self.vm = Original(types.SimpleNamespace(
            function=b.functions.get("GetDir"),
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
        for key in (*private, "IsCarryCaste", "NextFeed", "CasteTabC", "BxTab", "ByTab",
                    "CasteTabB", "ModeTabB", "CasteModeTabB", "ModeTabWB", "ModeTabSB",
                    "MakeMe", "ModeMe", "ColonyUpdateFlag",
                    "SpX", "SpY", "SeatX", "SeatY", "TurnTab", "Dx9", "Dy9", "OptionStates",
                    "MusicAndEffectsOptions", "TutorCnt", "UnCarryCaste", "absSearchDirs", "food_walk_dx", "food_walk_dy",
                    "fd_3D57_0798", "MeFoodInType", "AdviceFeedbackEnabled", "PictureDialogsEnabled",
                    "SillySoundsOptionStorage", "spider_message_variant", "gfx_display_mode",
                    "YellowEatPnt", "tileWidth", "tileHeight", "edit_message_dirty", "ExpSubStates"):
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

    def run(self, fn, *args, base=None, keys=0, ticks=(1000, 1001), opened=False,
            front=0, complete=0, map_open=False, end=(0, -1), dismiss=0, directed=False, **changes):
        if self.only and fn not in self.only:
            return
        if base is None:
            base = self.advanced if self.world_index[fn] % 2 else self.fresh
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
            frame = (fn, keys, *ticks, int(opened), front, complete, int(map_open),
                     *end, dismiss, int(directed), *args)
            self.send(" ".join(map(str, frame)) + "\n" + b"".join(state.values()).hex())
            native_return = list(map(int, self.line().split()))
            if directed:
                residue, _, trace = self.line().partition(" ")
            native = self.state()
            self.vm.draws = [] if directed else None
            if fn == "LoadGame":
                # Both implementations save their own input independently.
                # Reuse the in-memory CRT and window services of the save suite.
                from persistence_compare import Machine
                writer = Machine("SaveGame", state, None)
                reader = Machine(fn, state, b"".join(writer.parts), ticks[0])
                original = {key: reader.read(address(key), len(data)) for key, data in state.items()}
                expected = []
                self.vm.tick_count = 0  # logical-v2 clock, no external samples
                self.vm.ranges = reader.ranges
                self.vm.draws = reader.draws
            else:
                expected, original = self.vm.invoke(fn, args, state, keys, ticks, opened, front=front,
                                                    complete=complete, map_open=map_open, end=end,
                                                    dismiss=dismiss)
            if directed:
                assert trace == "".join(self.vm.draws), (trace, self.vm.draws)
                if fn == "DoAntSimA":
                    assert int(residue) == self.vm.word(address("SpidX") + 2)
            for key, data in original.items():
                if data != native[key]:
                    i = next(i for i, v in enumerate(data) if v != native[key][i])
                    raise AssertionError(f"{key} byte {i}: DOS {data[i]}, C++ {native[key][i]}")
            consumed = native_return.pop()
            if consumed != self.vm.tick_count:
                raise AssertionError(f"TickCount calls: DOS {self.vm.tick_count}, C++ {consumed}")
            if native_return != expected:
                raise AssertionError(f"return/out: DOS {expected}, C++ {native_return}")
        except Exception:
            print(label, "advanced" if base is self.advanced else "fresh",
                  "changes", {k: v if not isinstance(v, bytes) else f"{len(v)} bytes"
                              for k, v in changes.items()}, file=sys.stderr)
            raise
        self.counts[fn] += 1
        self.world_index[fn] += 1
        if fn not in self.blocks:
            self.blocks[fn] = leaders(fn)
        for pc, length in self.vm.ranges:
            self.hit[fn].update(self.blocks[fn].intersection(range(pc, pc + length)))
        action = selector(fn, args, keys)
        if action:
            for handler, ranges in {fn: self.vm.ranges, **self.vm.callees}.items():
                if handler not in self.blocks:
                    self.blocks[handler] = leaders(handler)
                key = (fn, action, handler)
                self.by_selector[key] += 1
                for pc, length in ranges:
                    self.selector_hit[key].update(self.blocks[handler].intersection(range(pc, pc + length)))

    def report(self):
        if self.only:
            missing = set(self.only) - self.counts.keys()
            if missing:
                raise ValueError(f"No runnable cases for {sorted(missing)}")
        else:
            dispatch = set(re.findall(r'fn == "(\w+)"', Path(__file__).with_suffix(".cpp").read_text()))
            dispatch.update(session_handlers)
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
        if self.by_selector:
            print("\n| Entry | Selector | Handler | Cases | DOS blocks |")
            print("|---|---|---|---:|---:|")
            for key, n in sorted(self.by_selector.items()):
                hit, total = len(self.selector_hit[key]), len(self.blocks[key[2]])
                print(f"| {' | '.join(key)} | {n} | {hit}/{total} |")
        print(f"\n{sum(self.counts.values())} cases on {len(self.counts)} functions, zero differences.")


signatures = dict(inventory())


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
    # Exercise both results using real surface tiles.
    for food in (0, 1):
        tile = 0x48 if food else 0
        state = dict(TERRAINset=0, MapA={457: tile}, LifeA=bytes(8192))
        run("IsThisFood", 1, tile, **state)
        run("IsItFoodAt", 1, 7, 9, **state)
        run("IsLiftable", 1, 7, 9, **state)
        for eat in (0, 1):
            run("PickupMyFood", 1, 7, 9, MeWantFood=eat, MeType=16, **state)
            run("PickupMyObject", 1, 7, 9, MeWantFood=eat, MeType=16, **state)
        run("DropMyFood", 1, 6, 9, 7, 9, MeType=24, **state)
        run("DropMyObject", 1, 6, 9, 7, 9, MeType=24, **state)
    for x, black, red, hole in ((7, 7, 80, 1), (7, 8, 80, 1), (71, 7, 71, 1), (7, 7, 70, 0)):
        state = dict(MapA={x*64+9: 0x50 if hole else 0},
                     HoleMapB={9: black}, HoleMapR={9: red}, LifeA=bytes(8192))
        run("IsItAHole", 1, x, 9, **state)
        run("DropPebble", 1, x, 9, **state)
        run("DropMyRock", 1, x-1, 9, x, 9, MeType=40, **state)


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



def tutorial(run):
    for fn in ("CountUpdate", "FullCount", "Feedback"):
        run(fn, AdviceFeedbackEnabled=0)
        run(fn, MeHealth=9, MeMode=0)
        run(fn, CurGameType=0, TutorCnt=7, TutLesson=14, TutGiven=0, MeMode=0)
        run(fn, CurGameType=0, TutorCnt=1024, TutLesson=49, TutGiven=0)
    for extra in (dict(MeHealth=12), dict(MeWarnHealth=9, MeHealth=9), dict(HealthB=10),
                  dict(MeMode=1, HealthB=10), dict(TilesDugB=0, BpopT=1, MeNestStarted=0),
                  dict(TilesDugB=0, BpopT=1, MeNestStarted=1), dict(TilesDugB=1, BpopT=2),
                  dict(TilesDugB=0, BpopT=1, MeMode=1), dict(GamePaused=1, CurGameTool=-1),
                  dict(editMessage=5, edit_message_deadline=1001), dict(MeHealth=30)):
        run("Feedback", **(dict(MeMode=0, MeHealth=100, HealthB=100, BpopT=0) | extra))
    for lesson in range(58):
        run("GiveLesson", lesson, LessonTemp=0, MeHealth=98, TilesDugB=32767,
            PherMapA=bytes([19])*2048, modeLevels={0: 0xffff, 1: 0x9000})
        for passed in (0, 1):
            window = {10: 2, 12: 1, 32: 2, 39: 3, 42: 2, 47: 4, 49: 1}.get(lesson, 0)
            plane = 2 if lesson in (18, 54) else 1
            caste = {16: 24, 21: 40}.get(lesson, 16)
            run("LessonDone", lesson, front=passed * window, MePlane=plane if passed else 1,
                MeType=caste if passed else 8, MeMoveMe=1-passed, MeHealth=90+passed,
                MeLocX=7, MeLocY=9, MeDropAlarm=passed, MeDis=1-passed, MapA={457: 71+passed},
                MapPnt=b.words(7, 9), ModePopB={5: 41*passed}, TilesDugB=3001, TimeTemp=3000-passed,
                LessonTemp=passed, modeLevels={0: 0, 1: 0}, YardMode=passed, ELayerMode=3,
                MapPlane=passed if lesson == 38 else 1-passed)
    run("LessonDone", 7, MeDis=0, LessonTemp=-1, TimeTemp=70000)
    run("LessonDone", 9, MapPnt=b.words(0, 0), LessonTemp=0, TimeTemp=70000)
    run("GiveLesson", 55, LessonTemp=1)
    run("LessonDone", 54, MePlane=3)
    run("LessonDone", 13, MePlane=2)
    for lesson in (3, 4, 7, 9, 26, 27):
        for marker, time in ((16, 3000), (16, 2999), (0, 3000)):
            run("LessonDone", lesson, TilesDugB=3000, MeMoveMe=0, MeLocX=7, MeLocY=9,
                MeDis=0, MeDropAlarm=0, MapPnt=b.words(7, 9), LessonTemp=marker, TimeTemp=time)
    for counter, given, lesson, age, time in ((0, 0, 1, 0, 0), (7, 0, 7, 9, 0),
            (1023, 1, 56, 20, 0), (1024, 0, 57, 0, 0), (15, 1, 57, 14, 0),
            (15, 1, 57, 15, 2999), (15, 1, 57, 15, 3000), (7, 1, 9, 18, 3001)):
        run("RunTutor", TutorCnt=counter, TutGiven=given, TutLesson=lesson, TutHowLong=age,
            TimeTemp=time, MapPnt=b.words(5, 6), LessonTemp=11)
    for count, end in ((0, 0), (10, 0), (80, 999), (2, 1000)):
        run("AddBlackAnts", count, ListIndexA=end, MapA={16: 80}, LifeA={17: 16})
    run("AddBlackAnts", 4, MapA=bytes([80])*8192)
    for count, end in ((0, 1), (32, 1), (1, 1000), (10, 999), (100, 0)):
        run("AddRedAnts", count, ListIndexA=end)
    # Distinguish both axes and the single-step edge rule from modulo.
    terrain = bytes((17 * i + i // 64) % 256 for i in range(8192))
    for x, y in ((-5, -1), (0, 0), (127, 63), (99, 64), (128, 32), (20, 21), (4096, -100)):
        run("GrabMap", x, y, MapA=terrain)
    for seed in (424242, 1234):
        run("GenerateTutorial", runtime_lcg=seed)
    for x in (11, 92):
        run("TryMyDropOrLift", 1, x, 12, MePlane=1, MeType=64, MeNestStarted=0, MeLocX=x,
            MeLocY=12, TERRAINset=0, LifeA=bytes(8192), MapA=bytes(8192), MeDropAlarm=1)



def yard_creatures(run):
    for terrain in (0, 1):
        run("InitPillar", TERRAINset=terrain, simulation_lfsr_state=0xba61)
    run("InitSow", MapA=bytes(8192), simulation_lfsr_state=0xba61)
    run("InitSow", MapA=bytes([16, 0])*4096, simulation_lfsr_state=0xba61)
    for count in (-1, 1, 11):
        run("InitAntLions", count)
    for tiles in (bytes(8192), bytes([16])*8192, bytes([16, 0])*4096):
        run("AddRandAntLion", MapA=tiles, LifeA=bytes(8192), simulation_lfsr_state=0xba61)
    run("AddAntLion", 7, 9, LionIndex=0, MapA=bytes(8192))
    run("AddAntLion", 7, 9, LionIndex=9, MapA=bytes([16])*8192)
    run("DoSow", MapA=bytes(8192), LifeA=bytes(8192), simulation_lfsr_state=0xffff)
    for seed in (0, 1, 2, 0x8000, 0x8001, 0xdead, 0xbabe, 0xffff, 0x7000):
        run("DoSow", simulation_lfsr_state=seed, SowX=b.words(0, 11, 12), SowY=b.words(0, 10, 10),
            SowDir=b.words(0, 2, 2), LifeA={12*64+10: 16}, MapA={13*64+10: 16})
        run("MakeAPill", simulation_lfsr_state=seed)
    for x, y in ((-1, 1), (12, 9), (0, 0), (127, 63), (15, 64)):
        for direction in (0, 1):
            arg = dict(PillDir=direction, PillarMap=b.words(19, 24, 21, 136, 1, 0))
            run("StorePillarMap", x, y, **arg)
            run("ReplacePillarMap", x, y, **arg)
            run("PillFoodTile", x, y, **arg)
        run("PillGetLife", x, y, LifeA={0: 16})
        run("PlacePillTile", x, y, 0x16b)
    run("MakePillFood", PillDir=4)
    run("DoPillar", TERRAINset=1)
    run("DoPillar", TERRAINset=0, PillarState=0)
    for d, (x, y) in enumerate(((7, -6), (134, 9), (7, 69), (-6, 9))):
        args = dict(PillarState=1, PillDir=d, PillarX=7, PillarY=9, TERRAINset=0,
                    PillarMap=b.words(19, 24, 21, 136, 1, 0))
        run("MakePillFood", **args)
        for seg in (1, 2, 5):
            run("DoPillar", PillarSeg=seg, LifeA=bytes(8192), **args)
        run("DoPillar", PillarState=1, PillDir=d, PillarX=x, PillarY=y, PillarSeg=1)
        for cells in (range(9), range(5), [1, 3, 5, 7]):
            life = {(6+i//3)*64 + 8+i%3: 16 for i in cells}
            run("IsPillDead", LifeA=life, **args)
            run("DoPillar", PillarSeg=4, LifeA=life, **args)
    lions = dict(LionIndex=3, LionListX={0: 7, 1: 20, 2: 7}, LionListY={0: 9, 1: 11, 2: 9},
                 LionListM={0: 0, 1: 1, 2: 2}, LionListT={0: 3, 1: 2, 2: 1},
                 LionListS={0: 1, 1: 2, 2: 3})
    for i, (x, y) in enumerate(((7, 9), (7, 10), (20, 11))):
        run("FindInLionList", x, y, **lions)
        run("SetAntLion", i, **lions)
        run("KillAntLion", i, **lions)
    run("KillAntLion", 0, **(lions | dict(LionIndex=0)))
    for seed, initial in ((0, 1), (1, 1), (0, 0)):
        run("DoAntLions", LionIndex=0, InitialLions=initial, simulation_lfsr_state=seed,
            MapA=bytes(8192), LifeA=bytes(8192))
    def pit(mode, frame=0, hold=0, **extra):
        state = lions | dict(LionIndex=1, MapA={457: 56}, LifeA=bytes(8192), LionListM={0: mode},
                             LionListT={0: frame}, LionListS={0: hold}, PictureDialogsEnabled=bytes(2))
        run("DoAntLions", **(state | extra))
    pit(0)
    pit(3)  # Outside the ordinary producer range, no switch arm.
    pit(0, **(player_state() | dict(MeLocX=7, MeLocY=9, MapA={457: 56}, LifeA={457: 255})))
    for tile, seed in ((81, 0), (81, 1), (72, 0), (72, 1)):
        pit(0, MapA={457: tile}, simulation_lfsr_state=seed)
    pit(0, MapA=bytes([81])*8192, simulation_lfsr_state=0)
    for life, seed in ((16, 0), (144, 0xffff)):
        pit(0, LifeA={457: life}, simulation_lfsr_state=seed, **slots("A", (life,)))
        pit(0, LifeA={457: life}, ListIndexA=0, simulation_lfsr_state=seed)
    for frame, hold in ((1, 50), (4, 3), (6, 2), (5, 0)):
        pit(1, frame, hold)
    pit(1, LifeA=bytes([16])*8192)
    pit(2, 1)
    pit(2, 0, AntsEatenByLions=14, MapA=bytes(8192))
    pit(2, 0, AntsEatenByLions=15)
    pit(2, 0, LionIndex=9, LionListM={i: 2 for i in range(9)})



def steering(run):
    for p1, p2 in itertools.product((1, 2, 3), repeat=2):
        kwargs = dict(LastNewExitB=b.words(11, 0), LastNewExitR=b.words(32, 0),
                      LastNewHoleB=b.words(25, 11), LastNewHoleR=b.words(107, 32),
                      MeCrazyCnt=-2, MeGoalX=20, MeGoalY=8, MeGoalPlane=p2)
        run("GetMyDis", p1, 7, 9, p2, 20, 8, **kwargs)
        run("GetMyDir", p1, 7, 9, p2, 20, 8, **kwargs)
    run("GetMyDis", 1, 0, 0, 1, -32768, 32767)
    clear, blocked = bytes(8192), bytes([0x54])*8192
    for target, terrain, occupied in ((10, clear, 0), (15, clear, 0), (15, clear, 16),
            (15, blocked, 0), (15, {713: 84, 714: 84, 715: 84}, 0),
            (15, {714: 24}, 0), (15, {714: 84}, 0), (127, clear, 0)):
        args = (1, 10, 10, target, 10)
        state = dict(MapA=terrain, LifeA={714: occupied}, TERRAINset=0, MeCrazyDir=2,
                     MeLastX=9, MeLastY=10, MeGoalPlane=1, MeGoalX=target, MeGoalY=10)
        for fn in ("CheckMyBestDirs", "GetMyBestDirs", "GetMyNextRandDirs"):
            run(fn, *args, **state)
        for count in (-2, -1, 4):
            run("GetMyBestDir", *args, MeCrazyCnt=count, **state)
        for rot in (-1, 0, 1):
            run("GetMyRandDirs", rot, 2, *args, **state)
        run("GetMyInitialRandDir", 1, 3, *args, **state)
    for free in (585, 649, 713, 714, 715, 651, 587):
        terrain = bytearray(blocked)
        terrain[free] = 0
        for rot in (-1, 0, 1):
            run("GetMyRandDirs", rot, 2, 1, 10, 10, 15, 10, MapA=bytes(terrain))
    for fn in ("GetMyBestDirs", "GetMyRandDirs"):
        refs = (0, 2) if fn == "GetMyRandDirs" else ()
        run(fn, *refs, 2, 10, 10, 11, 10, MeCmd=2, MapB=bytes([0x20])*4096)
    for x, caste in ((64, 16), (65, 16), (10, 96), (70, 96)):
        run("EnterNest", MePlane=1, MeType=caste, MeDir=0, MeLocX=x, MeLocY=11, MeDropAlarm=x%2,
            MapB=bytes([32])*4096, MapR=bytes([32])*4096, LifeA={x*64+11: 255, x*64+12: 254},
            LastThemeTime=-9000, ELayerMode=3)
    for plane, gx in ((2, 12), (3, 92)):
        for goal, hole, terrain in ((1, 0, clear), (plane, gx, clear), (5-plane, gx, clear),
                                    (5-plane, gx, blocked), (1, gx, clear), (1, gx, blocked)):
            run("ExitNest", MePlane=plane, MeLocX=12, MeLocY=0, MeType=96 if hole else 16,
                MeGoalPlane=goal, MeGoalX=gx, MeGoalY=12, MapA=terrain, MeCrazyCnt=-2,
                HoleMapB={12: hole}, HoleMapR={12: hole})



def player_state():
    return dict(MePlane=1, MeType=16, MeMode=0, MeLocX=20, MeLocY=20, MeDir=2, MeColor=0,
                MapPlane=1, MeHealth=50, MeCmd=0, MeMoveMe=1, MeCrazyCnt=-2,
                MeGoalPlane=1, MeGoalX=21, MeGoalY=20, MeNestStarted=1, MeDropAlarm=0,
                ListIndexB=0, ListIndexR=0, ListIndexA=0, AlistT=bytes(1001),
                BlistT=bytes(501), RlistT=bytes(501), LifeA={1300: 255},
                MapA=bytes(8192), PictureDialogsEnabled=bytes(2), CurGameType=1,
                TERRAINset=0, GamePaused=0, edit_view_columns_tiles=10, edit_view_rows_tiles=8)


def lifecycle(run):
    p = player_state()
    for value in (-32768, -1, 0, 1, 32767):
        run("ABS", value)
    for tick in (0, 0x7fffffff, 0xfffffff0):
        run("MacTickCount", ticks=(tick, tick + 1))
    for front in (0, 1):
        run("SpiderDialog", front=front, dismiss=20)
    for plane, mode, state, quiet in itertools.product((1, 2), (0, 1), (0, 1), (0, 1)):
        run("SetAlarmDropState", state, quiet, MePlane=plane, MeMode=mode, MeDropAlarm=1-state,
            ELayerMode=3)
    rect = b.words(2, 4, 141, 118)
    for plane in (0, 1, 2, 3):
        run("win_EditChanged", editTileRect=rect, MapPlane=plane, MapPnt=b.words(124, 61))
        for opened, map_open, clip in ((0, 0, 0), (1, 0, 0), (1, 1, 1), (0, 1, 0)):
            run("DoLaserFire", 53, 78, 340, 140, opened=opened, map_open=map_open, front=clip,
                MapPlane=plane, editTileRect=rect, MapPnt=b.words(124, 61),
                edit_message_dirty=0, map_yard_redraw_pending=0, gfx_display_mode=2 if opened else -1)
    for kind, front, music, complete in ((0, 0, 0, 0), (1, 0, 1, 0), (2, 0, 0, 0),
                                         (2, 1, 1, 3), (2, 1, 0, 0), (1, 1, 1, 64),
                                         (10, 0, 0, 0), (10, 1, 1, 0)):
        run("AnimYellowFight", 1, 20, 20, 2, 112, kind, front=front, complete=complete,
            MusicAndEffectsOptions=b.words(music, 1), **p)
    for mode in (0, 2):
        run("AnimYellowFight", 1, 20, 20, 2, 112, 0, **(p | dict(opened=True,
            SpidX=320, SpidY=320, SpidOn=1, SMode=mode, MapPnt=b.words(14, 16),
            editMessage=5, edit_message_deadline=1005)))
    # The first wandering goal is blocked, east, the origin, or north.
    for front, seed, tile in ((1, 0, 0x54), (0, 0, 0), (0, 47, 0), (1, 38, 0)):
        run("AnimYellowInsane", 1, 20, 20, 2, 16, front=front, runtime_lcg=seed,
            **(p | dict(MapA=bytes([tile])*8192, MeLocY=40 if front else 20)))
    for plane, mode, old, color in ((1, 0, 16, 0), (2, 0, 96, 0), (2, 1, 64, 0), (3, 1, 64, 128)):
        run("YellowBirth", plane, 18, 20, 16, mode, **(p | dict(MePlane=plane, MeType=old,
            MeColor=color, complete=1, MapB=bytes([32])*4096, MapR=bytes([32])*4096)))
    run("YellowBirth", 2, 18, 20, 16, 1, **(p | dict(MePlane=2, MeType=64, complete=310)))
    run("YellowDeath", 11, **(p | dict(MeMode=1)))
    for cause in range(11):
        run("YellowDeath", cause, **(p | dict(PictureDialogsEnabled=b.words(1))))
        run("YellowDeath", cause, **(p | dict(MeStartedFight=cause%2, MeDropAlarm=1,
            MeType=(16, 24, 40, 8)[cause%4], MeEggCarried=2)))
    for letter, life, index in (("B", 3, 1), ("B", 1, 0), ("B", 19, 2), ("A", 49, 1),
                                ("R", 96, 2), ("B", 0x68, 0), ("R", 0x90, 1)):
        entries = {"ListIndex"+letter: 2, letter+"listX": {index: 7}, letter+"listY": {index: 9},
                   letter+"listT": {index: life}, "Life"+letter: {457: life}}
        run("YellowDeath", 0, **(p | entries | dict(MeType=96, MeStartedFight=1)))
    run("YellowDeath", 5, **(p | dict(MeType=24, MapA=bytes([96])*8192)))
    run("YellowDeath", 4, **(p | dict(CurGameType=2, ColonyTotalBlack=1)))
    visible = p | dict(opened=True, SpidX=320, SpidY=320, SpidOn=1, SMode=2,
                       MapPnt=b.words(14, 16), editMessage=5, edit_message_deadline=1005)
    run("YellowBirth", 1, 18, 20, 16, 0, **visible)
    run("YellowDeath", 1, **(visible | dict(PictureDialogsEnabled=b.words(1))))
    run("AnimYellowInsane", 1, 20, 20, 2, 16, **visible)
    for plane, letter in enumerate("ABR", 1):
        for seed in (1, 0):  # R(10) below and above the worker combat threshold
            state = slots(letter, (144,)) | {"Life"+letter: {457: 144}}
            run("YellowFight", plane, 0, **(p | state | dict(runtime_lcg=seed, Invincible=0, MePlane=plane,
                MeTargLifePlane=plane, MeTargIndex=0, MeCmd=3)))
    for extra in (dict(MeCmd=0), dict(MeTargIndex=1), dict(MeTargLifePlane=2)):
        run("YellowFight", 1, 0, **(p | slots("A", (144,)) |
            dict(MeCmd=3, MeTargLifePlane=1, MeTargIndex=0, runtime_lcg=1) | extra))

    # Keep the animation window open through the full LionDialog timeout.
    run("YellowDeath", 2, **(p | dict(PictureDialogsEnabled=b.words(1), opened=True)))


def player(run):
    p = player_state()

    def move(**extra):
        run("DoAntMoveY", **(p | extra))

    def sim(**extra):
        run("DoAntSimY", **(p | extra))

    sim(MeMode=1)
    sim(Cycle=64)
    sim(Cycle=0, MeType=96)
    sim(Cycle=1, MeHealth=0)
    sim(Cycle=1, MeHealth=0, MeHealthCntDwn=99)
    for plane in (2, 3):
        for tile in (0x4d, 0x4e):
            sim(MePlane=plane, Cycle=0, MeHealth=1, MeHealthCntDwn=99,
                MapB={1300: tile}, MapR={1300: tile})
        for cycle, seed, x in ((16, 0, 20), (17, 0, 20), (0, 63, 20), (16, 1, 1)):
            sim(MePlane=plane, Cycle=cycle, MeType=96, MeColor=128*(plane-2), MeLocX=x,
                simulation_lfsr_state=seed, MapB=bytes(4096), MapR=bytes(4096))
    move(MeMoveMe=0)
    move(MeGoalX=20)
    move(MeGoalX=24, MeSteps=1)
    move(MeGoalY=23, MeGoalX=20)
    move(MapA=bytes([0x54])*8192)
    for t, color, scent in ((24, 0, 200), (56, 128, 10), (16, 0, 1), (64, 0, 0)):
        move(MeType=t, MeColor=color, MeScent=scent, MeDropAlarm=1, MeNestStarted=0)
    for extra in (dict(MeNestStarted=1), dict(HealthB=0), dict(AlwaysHealthy=1)):
        move(**(dict(MeType=64, MeNestStarted=0) | extra))
    for goal, x, y, viewed, track in ((1, 21, 20, 1, 0), (1, 21, 20, 1, 1),
                                     (1, 21, 20, 2, 1), (1, 22, 20, 1, 0),
                                     (1, 22, 21, 1, 0), (2, 7, 9, 1, 1)):
        move(MeGoalX=x, MeGoalY=y, MeGoalPlane=goal, MapPlane=viewed,
             OptionStates=b.words(track), MapA={1364: 0x50, 1365: 0x50}, LastNewHoleB=b.words(21, 20))
    for plane in (2, 3):
        state = dict(MePlane=plane, MeGoalPlane=plane, MapPlane=plane,
                     HoleMapB={20: 27}, HoleMapR={20: 85})
        for tile, cmd, t in ((0, 0, 16), (20, 0, 16), (20, 0, 96), (32, 2, 16)):
            move(**state, MapB={1364: tile}, MapR={1364: tile}, MeCmd=cmd, MeType=t)
        for goal, viewed, track in ((plane, plane, 0), (plane, plane, 1), (plane, 1, 0), (1, plane, 0)):
            move(**(state | dict(MeLocY=1, MeGoalY=0, MeGoalX=20, MeGoalPlane=goal,
                MapPlane=viewed, OptionStates=b.words(track), MapB={1280: 24}, MapR={1280: 24},
                LastNewExitB=b.words(20, 0), LastNewExitR=b.words(20, 0))))
    for tile in (0x76, 0x78, 0x77):
        move(MapA={1364: tile}, TERRAINset=1)
    for tile in (0, 81, 72):
        move(MeCmd=1, MapA={1364: tile}, LifeA={1364: 0})
    move(MeCmd=1, MeGoalX=24)
    move(MeCmd=1, MeGoalX=20, MeType=64, MeNestStarted=0)
    move(MeCmd=1, MeType=8, ListIndexA=1000, MapA=bytes([0x54])*8192)
    move(MeCmd=1, MeGoalPlane=2)
    for x, y in ((0, 0), (127, 63)):
        move(MeCmd=1, MeLocX=x, MeLocY=y, MeGoalX=-1 if not x else 128, MeGoalY=-1 if not y else 64)
    move(MeCmd=3, MeTargLifePlane=1, MeTargIndex=0)
    move(MeCmd=4, MeTargLifePlane=1, MeTargIndex=0, MeTargLife=16, ListIndexA=1,
         AlistT={0: 19}, AlistX={0: 21}, AlistY={0: 20}, PictureDialogsEnabled=b.words(1))
    for cmd, plane, x, y, t in ((3, 1, 21, 20, 144), (3, 1, 21, 20, 16), (3, 1, 24, 20, 144),
                                (3, 1, 20, 23, 144), (3, 2, 22, 20, 144), (4, 1, 20, 20, 16),
                                (4, 1, 21, 20, 16), (4, 1, 21, 20, 96), (5, 1, 21, 20, 16)):
        letter = " AB"[plane]
        args = {"ListIndex"+letter: 1, letter+"listX": {0: x}, letter+"listY": {0: y},
                letter+"listT": {0: t}, "Life"+letter: {x*64+y: t}}
        move(MeCmd=cmd, MeTargLifePlane=plane, MeGoalPlane=plane, MeTargIndex=0,
             MeTargLife=144 if cmd == 3 else t, **args)
    # Expire the old ribbon during the first adjacent-target redraw. The
    # food post takes its two clock samples after both movement redraws.
    move(MeCmd=4, MeTargLifePlane=1, MeTargIndex=0, MeTargLife=16, ListIndexA=1,
         AlistT={0: 19}, AlistX={0: 21}, AlistY={0: 20}, opened=True, SpidOn=0,
         editMessage=5, edit_message_deadline=999, AdviceFeedbackEnabled=1)



def spider(run):
    for game in (0, 1):
        run("InitSpider", CurGameType=game, DeathCnt=115, Starg=15, MeSMode=7)
    p = player_state() | dict(SpidX=168, SpidY=168, SpidDir=2, SpidOn=1, Scycle2=0,
                              SMode=0, MeSMode=0, LifeA=bytes(8192), Starg=-2,
                              SuserX=32, SuserY=12, RevSpider=0)
    def step(mode, **extra):
        run("MoveSpider", **(p | dict(SMode=mode) | extra))

    def prey(x=11, y=10, t=16):
        return dict(ListIndexA=1, AlistX={0: x}, AlistY={0: y}, AlistT={0: t},
                    LifeA={x*64+y: t}, Starg=0, StargLife=t ^ 7)

    for x, y in ((-1, 0), (0, 0), (1, -2), (-32768, 32767)):
        run("SGetDis", 0, 0, x, y)
    run("KillSpider")
    for x, y in ((0, 0), (127, 63), (10, 10)):
        run("ScanForAnts", SpidX=x*16, SpidY=y*16, LifeA=bytes([255])*8192)
        run("ScanForAnts", SpidX=x*16, SpidY=y*16, LifeA=bytes(8192))
        for d in (0, 2, 4, 6):
            run("SpiderScan", SpidX=x*16, SpidY=y*16, SpidDir=d, LifeA=bytes(8192))
    for seed in (0, 1, 2, 0x8001, 0xbabe, 0xffff):
        # Fill a 25 x 25 grid with listed targets to exercise both laser outcomes.
        coords = list(itertools.product(range(8, 33), repeat=2))
        run("SpiderScan", SpidX=320, SpidY=320, SpidDir=2, MapPlane=1 if seed else 2,
            map_open=bool(seed), map_yard_redraw_pending=0,
            simulation_lfsr_state=seed, LifeA=bytes([144])*8192, ListIndexA=len(coords),
            AlistX={i: x for i, (x, y) in enumerate(coords)},
            AlistY={i: y for i, (x, y) in enumerate(coords)}, AlistT=bytes([144])*1001)
    run("SpiderScan", **(p | dict(LifeA={650: 255}, simulation_lfsr_state=0)))
    for extra in (dict(), prey(), dict(LifeA={714: 255}), dict(LifeA={714: 16}),
                  dict(SpidDir=6), dict(SpidDir=3), dict(MeSMode=7),
                  dict(MeSMode=7, MePlane=2), dict(MeSMode=7, MeMode=1),
                  dict(MeSMode=7, MeLocX=92), dict(MeSMode=7, ListIndexA=1),
                  dict(MeSMode=7) | prey(), dict(MeSMode=7) | prey(95, 10)):
        run("SFoundAnt", **(p | extra))
    for seed in (0, 1, 150, 600, 0x8000, 0xdead, 0xffff):
        step(0, SpidOn=0, simulation_lfsr_state=seed)
        step(0, simulation_lfsr_state=seed)
        step(1, simulation_lfsr_state=seed, RevSpider=seed%2)
        step(4, simulation_lfsr_state=seed, RevSpider=seed%2)
    step(0, SpidOn=0, CurGameType=0)
    step(0, SpidOn=0, simulation_lfsr_state=8250)
    step(6)  # No state handler
    step(2, MeMode=1, Starg=0, StargLife=144, MeSMode=0)
    step(2, MeMode=1, SpidDir=6, SpidX=2047, RevSpider=1, **prey(100, 10))
    run("SFoundAnt", **(p | dict(MeSMode=7, MeLocX=400)))
    for mode in (0, 1):
        step(mode, **prey())
        step(mode, LifeA={714: 255})
        step(mode, MeSMode=8)
    # A coincident goal stops before GetBestDir. A blocked goal yields
    # -2, while an unobstructed one to the east yields 2.
    for cmd in (0, 1):
        for goal, tile in ((32, 0x54), (20, 0), (32, 0)):
            step(0, MeMode=1, MeCmd=cmd, SuserX=goal, SuserY=20,
                 MapA=bytes([tile])*8192, OptionStates=b.words(cmd))
    step(0, MeMode=1, MeSMode=7, **prey())
    step(0, MeMode=1, MeSMode=7)
    step(0, MeMode=1, MeSMode=8, SuserX=20, SuserY=20)
    step(0, MeMode=1, MeCmd=1, SuserX=21, SuserY=20)
    for revenge in (0, 2, 4, 5, 6):
        step(0, Scycle2=3, SpidRevenge=revenge, LifeA=bytes([16])*8192, simulation_lfsr_state=0)
    step(0, Scycle2=3, LifeA={i: 16 for i in (585, 586, 587, 649, 650, 651)})
    step(0, Scycle2=3)
    step(2, MeMode=1, Scycle2=3, LifeA=bytes([16])*8192)
    for controlled in (0, 1):
        step(2, MeMode=controlled, Starg=0, StargLife=144, MeSMode=6, OptionStates=b.words(1))
        step(2, MeMode=controlled, RevSpider=controlled, OptionStates=b.words(1), **prey(92, 20))
        step(2, MeMode=controlled, RevSpider=controlled, **prey(18, 12))
        step(2, MeMode=controlled, MeSMode=6, OptionStates=b.words(1), **prey())
        step(3, MeMode=controlled, Starg=0, StargLife=144, OptionStates=b.words(1))
        step(3, MeMode=controlled, EatCnt=0, SpidBurpCnt=1)
    step(2, Starg=-1, MePlane=2)
    step(2, Starg=-1)
    step(2, Starg=-1, MeLocX=11, MeLocY=10)
    step(3, MeSMode=7, **prey(t=144))
    for seed in (0, 1, 0x8000, 0xffff):
        step(3, EatCnt=11, simulation_lfsr_state=seed)
        step(3, EatCnt=0, SpidBurpCnt=1, SillySoundsOptionStorage=b.words(1, 0),
             simulation_lfsr_state=seed, TERRAINset=1)
    step(3, MapA={714: 56}, SpidBurpCnt=2)
    for count in (1, 100, 401, 402, 500):
        for seed in (0, 0xffff):
            step(5, DeathCnt=count, Scycle2=3, simulation_lfsr_state=seed)
    step(1, SpidX=2047)
    step(1, TERRAINset=1, MapA=bytes([145])*8192)
    # MoveSpider clears SpidOn at the edge before its last house terrain test.
    step(1, SpidX=2047, SpidDir=2, TERRAINset=1)
    step(1, SpidX=0, SpidDir=6, TERRAINset=1)
    step(2, MeMode=1, SpidX=2047, RevSpider=1, **prey(100, 10))
    # Both routines truncate the squared distance to a signed word.
    # Check the zero and negative wrapped distances on each entry.
    for goal in (20, 220, 276):
        step(0, MeMode=1, SuserX=goal, SuserY=20)
        run("GetBestDir", 1, 20, 20, goal, 20, MapA=bytes(8192))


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
        if side == "R":
            # Stay with the heading after the first two SRand4 calls.
            case("DoNesting", 7, 9, worker, 2, seed=0x4001)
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


def surface_actions(run):
    for house, low, high, hole in ((0, 0x48, 0x4b, 0x50), (1, 0x18, 0x27, 0x80)):
        for tile in (-1, low-1, low, high, high+1):
            run("IsItFood", tile, TERRAINset=house)
            for plane in (0, 1):
                run("IsThisFood", plane, tile, TERRAINset=house)
        for tile in (0, low, high, hole, 0x51):
            inputs = dict(TERRAINset=house, MapA={457: tile}, LifeA={457: 0},
                          ListIndexA=0, MePlane=1, MeLocX=7, MeLocY=8)
            for fn in ("IsItFoodAt", "IsLiftable"):
                run(fn, 1, 7, 9, **inputs)
            for caste, eat in ((16, 0), (48, 0), (48, 1), (64, 0)):
                for fn in ("PickupMyObject", "PickupMyFood"):
                    run(fn, 1, 7, 9, MeType=caste, MeWantFood=eat, **inputs)
        for x, hx in ((7, 7), (7, 0), (75, 75), (75, 0)):
            for tile in (hole-1, hole, 0x8f, 0x90):
                changes = dict(TERRAINset=house, MapA={64*x+9: tile}, HoleMapB={9: hx},
                               HoleMapR={9: hx})
                run("IsItHole", x, 9, **changes)
                run("IsItAHole", 1, x, 9, **changes)
                run("DropPebble", 1, x, 9, **changes)
        for t, fn in ((24, "DropMyFood"), (40, "DropMyRock")):
            for tile in (0, low, high, 0x38, hole, 0x51):
                for fallback in (False, True):
                    field = bytearray([0x51])*8192
                    field[457 if fallback else 521] = tile
                    inputs = dict(TERRAINset=house, MapA=bytes(field), LifeA=bytes(8192),
                                  HoleMapB={9: 8}, MeType=t)
                    run(fn, 1, 7, 9, 8, 9, **inputs)
                    run("DropMyObject", 1, 7, 9, 8, 9, **inputs)
            run(fn, 1, 7, 9, 7, 9, keys=9, MeType=t+32, MeDir=0, TERRAINset=house,
                MapA=bytes(8192), LifeA=bytes(8192))
    run("IsItHole", -1, 0)


def ant(t=18, mode=2, status=200, tile=0, life=0, seed=1, **changes):
    # East of (10,10) is the steepest home and trail gradient.
    inputs = dict(ListIndexA=1, Tindex=0, AlistT={0: t}, AlistX={0: 10}, AlistY={0: 10},
                  AlistM={0: mode}, AlistS={0: status}, MapA={650: 0, 714: tile},
                  LifeA={650: t, 714: life}, Barrier=80, TERRAINset=0, PherMapA=bytes(2048),
                  PherMapBT={165: 3, 197: 255, 66: 4}, PherMapRT={165: 7, 197: 255, 66: 5},
                  PherMapBN={165: 1, 197: 255}, PherMapRN={165: 1, 197: 255},
                  FuzLocX=11, FuzLocY=10, RedPlane=1, RedLocX=11, RedLocY=10, MePlane=1,
                  MeLocX=11, MeLocY=10, MeColor=0, MeType=16, MeWantFood=0,
                  PictureDialogsEnabled=bytes(2), simulation_lfsr_state=seed)
    return inputs | changes


def red_initiator(run):
    for pop, types in ((29, [144]), (30, []), (31, [16, 0]), (30, [145, 0xe8, 0, 16])):
        run("MakeRedInitiator", BpopT=pop, RedTask=2, NextFeed=b.words(17, 1),
            **slots("A", types))
    for plane, mx, recruits, x, y, pop in ((1, 120, 10, 40, 4, 17), (1, 120, 0, 40, 4, 19),
                                          (1, 64, 10, 30, 19, 20), (2, 120, 9, 30, 41, 52),
                                          (3, 0, 0, 30, 40, 0)):
        run("GetNewRedTask", MePlane=plane, MeLocX=mx, ModePopB={5: recruits},
            LastFoodDrop=b.words(x, y), CastePopR={1: pop//2, 2: pop-pop//2},
            simulation_lfsr_state=1)
    for x, y, tile, life in ((10, 10, 0, 0), (11, 10, 0, 0), (11, 10, 0, 16),
                              (11, 10, 0x48, 0), (11, 10, 0x54, 0), (11, 14, 0, 0),
                              (13, 11, 0, 16), (256, 200, 0, 0)):
        run("GetRedBestDirs", 1, 10, 10, x, y, MapA={714: tile}, LifeA={714: life},
            TERRAINset=0)
    for task, plane, tx, life, seed in ((0, 2, 11, 0, 1), (1, 1, 10, 0, 0), (1, 1, 10, 0, 1),
                                        (2, 1, 12, 0, 1), (2, 2, 11, 255, 1),
                                        (1, 1, 11, 144, 1), (1, 1, 11, 16, 1)):
        run("DoRedInitiator", 0, **ant(0xb0, 19, life=life, seed=seed, RedTask=task,
            MePlane=plane, FuzLocX=11, FuzLocY=10, RedDestX=tx, RedDestY=10,
            LastFoodDrop=b.words(11, 10)))


def interactions(run):
    for fn in ("DoRandAntA", "DoRandAntAA", "DoToNestAnt", "DoToAlarm", "DoForageAnt",
               "DoRecruitAnt", "DoAttackAnt", "DoReturnFoodAnt"):
        run(fn, 0, **ant(MapA={650: 0x50}))
        for t, tile, life, want in ((18, 0, 0, 0), (146, 0, 0, 0), (18, 81, 0, 0),
                                    (18, 0, 16, 0), (26, 0, 0, 0), (18, 0, 144, 0),
                                    (146, 0, 255, 0), (18, 0, 255, 0), (18, 0, 255, 1)):
            state = ant(t, tile=tile, life=life, MeWantFood=want)
            if fn == "DoToAlarm":
                state["PherMapA"] = {197: 45}
            run(fn, 0, **state)
        run(fn, 0, **ant(status=0))
    for fn in ("DoRandAntA", "DoToNestAnt", "DoForageAnt"):
        # A northbound ant turns northeast on the first step towards food.
        for t, tile in ((18, 72), (48, 72), (32, 72), (0xb0, 72), (48, 75)):
            run(fn, 0, **ant(t, MapA={650: 0, 713: tile, 714: tile}, LifeA={650: t, 713: 0, 714: 0}))
    for t in (18, 48, 32):
        run("DoRandAntA", 0, **ant(t, seed=0))
    run("DoForageAnt", 0, **ant(seed=0))
    for seed in (2, 0x1001):
        run("DoForageAnt", 0, **ant(48, MapA={650: 0, 713: 81}, seed=seed))
    # Current trail stronger than any neighbour. The third S draw chooses the mode.
    for seed in (1, 0x2001):
        run("DoForageAnt", 0, **ant(seed=seed, PherMapBT={165: 255, 197: 1}))
    for fn in ("DoToAlarm", "DoForageAnt", "DoRecruitAnt"):
        run(fn, 0, **ant(PherMapA={165: 45}))
    run("DoToAlarm", 0, **ant(seed=0))
    for t, seed, tile, life, status in ((16, 1, 0, 0, 10), (40, 0, 0, 0, 2), (72, 1, 81, 0, 3),
                                        (40, 1, 0, 16, 10), (40, 1, 0, 0, 10),
                                        (168, 1, 0, 0, 10), (72, 1, 0, 0, 0)):
        # From the west edge the second S draw chooses an eastward bounce.
        run("DoDigOutAntA", 0, **ant(t, 5, status, seed=0x2001 if seed else 0,
            AlistX={0: 0}, MapA={10: 0, 74: tile}, LifeA={10: t, 74: life}))
    run("DoDigOutAntA", 0, **ant(40, 5))
    for caste in range(16):
        run("DoAttackAnt", 0, **ant((caste << 3) | 0x85, 7))
    for d in range(8):
        run("RandTurn", d, simulation_lfsr_state=0x8000+d)
    for x, side in ((63, "B"), (64, "R")):
        for count, full, hole in ((0, False, 0), (499, False, x), (500, False, x), (500, True, x)):
            changes = {"ListIndex"+side: count, side+"listT": bytes([16])*500+bytes(1)
                       if full else bytes(501), "HoleMap"+side: {10: hole}, "Map"+side: {641: 32}}
            run("GoInNest", x, 10, 0, **ant(26, 3, AlistX={0: x}, **changes))


def surface_roles(run):
    for seed in (0, 1):
        run("SimEggA", 0, **ant(3, 8, seed=seed))
    run("SimQueenA", 0, **ant(96, 9))
    for head, count in ((96, 1), (0, 2), (0, 1)):
        body = ant(104, 9, LifeA={650: 104, 649: head}, ListIndexA=count,
                   AlistX={0: 10, 1: 10}, AlistY={0: 10, 1: 9}, AlistT={0: 104, 1: 16})
        run("SimQueenA", 0, **body)
        run("LostHeadA", 10, 10, 104, **body)
    run("DoRestAnt", 0, **ant(mode=13, MapA={650: 80}))
    run("DoRestAnt", 0, **ant(mode=13, seed=0))
    for red in (0, 128):
        side = "R" if red else "B"
        for fly, scent, seed in ((0, 99, 1), (1, 100, 1), (100, 109, 0), (101, 110, 0x8000)):
            inputs = ant(32+red, 14, seed=seed, Tindex=1,
                         **{"FlyAway"+side: fly, "PherMap"+side+"N": {165: scent}})
            run("DoRepoLoit", 0, **inputs)
            run("DoRepoExit", 0, **inputs)
            run("DoDefendNest", 0, **inputs)
        for seed, count, kind in ((1, 0, 2), (0, 50, 2), (0, 49, 1), (0, 49, 2), (0x4000, 0, 2)):
            run("DoRepoFly", 0, **ant(64+red, 16, seed=seed, CurGameType=kind,
                                      **{"SwarmCnt"+side: count}))
    for fn in ("Rest", "Fight"):
        for count, plane, tx, ty, current_plane in ((1, 1, 0, 0, 1), (0, 2, 0, 0, 1),
                                                    (0, 1, 0, 0, 1), (0, 1, 10, 0, 1),
                                                    (0, 1, 10, 10, 2), (0, 1, 10, 10, 1)):
            changes = dict(MapPlane=plane, MapPnt=b.words(0, 0), edit_view_columns_tiles=16,
                           edit_view_rows_tiles=16, SillySoundsOptionStorage=b.words(1, 0),
                           **{fn+"BalloonCnt": count, "Cur"+fn+"Pnt": b.words(tx, ty),
                              "Cur"+fn+"Plane": current_plane})
            run(fn+"Balloons", 10, 10, 1, **changes)
            if fn == "Fight":
                run("DoFightA", 0, **ant(112, 10, 18, **changes))
            else:
                run("DoRestAnt", 0, **ant(mode=13, **changes))
    run("DoRestAnt", 0, **ant(mode=13))
    run("DoFightA", 0, **ant(112, 10, 18))
    run("DoFightA", 0, **ant(240, 10, 146, seed=0, Tindex=1))
    for count in (1, 2):
        run("StartFightA", 0, 10, 10, 11, 10, **ant(life=145, ListIndexA=count,
            AlistX={0: 10, 1: 11}, AlistY={0: 10, 1: 10}, AlistT={0: 18, 1: 145}))
    for a, other in ((18, 178), (178, 18), (34, 224), (232, 34)):
        for invincible, seed in ((1, 1), (0, 1), (0, 0xdeadbeef)):
            run("GetWinner", a, other, Invincible=invincible, runtime_lcg=seed)
    run("GetWinner", 146, 18, Invincible=0, runtime_lcg=0)
    for house in (0, 1):
        for old, new, t in ((0, 0, 0), (8, 2, 128), (16, 23, 128), (23, 24, 0), (24, 4, 0)):
            run("DeadAntHere", 10, 10, t, DdPtr=99 if old == 0 else 0,
                DeadX={0: 11, 1: 11}, DeadY={0: 10, 1: 10}, MapA={714: old, 650: new},
                LifeA={650: 33}, TERRAINset=house)
    for opened in (False, True):
        run("DoTroph", 10, 10, 2, opened=opened, **ant(life=255, MeWantFood=1, MeHealth=12,
            MapPlane=1, MapPnt=b.words(0, 0), edit_view_columns_tiles=16, edit_view_rows_tiles=16,
            SpidOn=0, editMessage=0))


def simulation_step(run):
    for cycle in (0, 32, 64, 96):
        run("DoSmells", Cycle=cycle, HistStart=63, HistCnt=10, **slots("A"))
    for start, count in ((0, 63), (63, 3)):
        run("HistUpdate", HistStart=start, HistCnt=count, BAntsExpired=0x10001,
            BAntsKilled=0x7fffffff, BAntsEaten=0xffff)
    run("HistUpdate", opened=True)
    run("FullCount", **slots("A"))
    run("CountUpdate")
    for fly, flag in ((0, 0), (1, 1)):
        counts = dict(TemBModePop=b.words(*range(20)), TemRModePop=b.words(*range(19), flag))
        run("ClrModePop", FlyAwayB=fly, FlyAwayR=fly, **counts)
        run("TallyModePop", BpopT=31, **slots("A"), **counts)
    for kind, keep, health, food in ((3, 0, 0, 0), (1, 1, 10, 40), (1, 0, 12, 39)):
        run("FeedAnts", CurGameType=kind, AlwaysHealthy=keep, HealthB=health, HealthR=health,
            FoodA=food, NextFeed=b.words(40, 1))
    for mode, t in enumerate((16, 18, 48, 24, 16, 40, 16, 26, 3, 96, 112, 16, 18, 16,
                              32, 64, 32, 16, 16, 176)):
        run("DoAntSimA", **ant(t, mode, 18))
    for t, seed, health in ((0, 0, 0), (16, 0, 100), (16, 0x4000, 0), (146, 0x4000, 0)):
        run("DoAntSimA", **ant(t, seed=seed, HealthB=health, HealthR=health))
    run("DoAntSimA", ListIndexA=0)
    run("DoAntSimA", ListIndexA=3, AlistT={0: 18, 1: 0, 2: 146}, AlistM={0: 0, 2: 2},
        AlistX={0: 10, 2: 9}, AlistY={0: 10, 2: 10}, LifeA={586: 146, 650: 18},
        MapA=bytes(8192), PherMapA=bytes(2048), TERRAINset=0, simulation_lfsr_state=1)
    for cycle, silly in ((0, 1), (31, 0), (63, 0), (95, 1), (4095, 0), (4096, 1)):
        run("DoAntSim", **ant(18, 2, Cycle=cycle, SillySoundsOptionStorage=b.words(silly, 0),
            GameTime=0xffffffff, IsGameOver=0, JustXfered=1, RainOn=0, ClearRainFlag=0,
            WaterTable=64, FoodA=60))

    for completed, scenario in ((0, 1), (1, 1)):
        run("EndGameDialog", end=(completed, scenario), IsGameOver=1, CurGameType=1,
            BlackWon=completed, edit_view_columns_tiles=20, edit_view_rows_tiles=13)
    run("EndGameDialog", end=(1, 1), IsGameOver=1, CurGameType=2, GameTime=4300000,
        BlackWon=1, edit_view_columns_tiles=20, edit_view_rows_tiles=13)
    # Middle score bands with an empty history and no recorded losses.
    for elapsed in (1600, 3200, 62000):
        run("EndGameDialog", end=(1, 1), IsGameOver=1, CurGameType=1,
            BlackWon=1, GameTime=elapsed, HistCnt=0, TotalEggsLaidB=0,
            BlackLost=0, RedLost=0, MeHealth=100,
            edit_view_columns_tiles=20, edit_view_rows_tiles=13)
    run("DoAntSim", end=(1, 1), Cycle=0, ListIndexA=0, IsGameOver=1, RainOn=0,
        ClearRainFlag=0, WaterTable=64, edit_view_columns_tiles=20, edit_view_rows_tiles=13)

    # Complete steps on both worlds with no fixture overrides.
    run("DoAntSim")
    run("DoAntSim")


def strategy_cases(run):
    for x, y, spider, seed in ((0, 0, 1, 0), (127, 63, 1, 2), (64, 32, 1, 1), (12, 8, 0, 3)):
        run("GetStrategy", MePlane=1, MeLocX=x, MeLocY=y, SpidOn=spider, SpidX=1024, SpidY=512,
            simulation_lfsr_state=seed)
    run("GetStrategy", MePlane=2, HealthR=5, BpopT=8, RpopT=60, BlkQueens=1)
    for health, own, other, queens, dug in (
            (5, 65, 20, 1, 300), (5, 20, 60, 1, 300), (5, 80, 0, 1, 90), (5, 65, 20, 0, 300),
            (29, 60, 9, 0, 90), (35, 40, 2, 1, 10), (50, 40, 2, 1, 10),
            (50, 40, 2, 1, 60), (50, 40, 2, 1, 90), (50, 101, 2, 1, 300),
            (50, 101, 50, 1, 300), (50, 101, 0, 0, 300), (50, 101, 2, 0, 300)):
        run("GstrB", HealthB=health, BpopT=own, RpopT=other, RedQueens=queens, TilesDugB=dug)
        run("GstrR", HealthR=health, RpopT=own, BpopT=other, BlkQueens=queens, TilesDugR=dug,
            JustToBeMean=0, CastePopR={3: 20, 4: 1}, FlyAwayR=0)
    for seed, own, other in ((0, 40, 20), (1, 40, 20), (16, 40, 20), (0, 20, 3), (0, 25, 30)):
        run("GstrR", HealthR=60, RpopT=own, BpopT=other, TilesDugR=150, JustToBeMean=0,
            simulation_lfsr_state=seed, FlyAwayR=1)
    run("GstrR", JustToBeMean=1, CastePopR={3: 0, 4: 20}, FlyAwayR=0)
    run("StartAttack", AdviceFeedbackEnabled=1)
    run("StartAttack", AdviceFeedbackEnabled=0)
    for i in range(4):
        run("SetCasteProd", CastePopB={1: 1, 2: 2, 3: 3, 4: 4},
            IdealCaste={2 * j: 90 if i == j else 5 for j in range(4)}, CasteTabB={i * 2 + 1: 129})
    run("SetCasteProd", CastePopB=bytes(12), IdealCaste=bytes(14))
    for pop in ((0, 0, 0), (300, 30, 50), (100, 120, 10), (32767, 25, 10), (1, 1, 100)):
        run("SetModeProd", ModePopB=dict(enumerate(pop)), ModeTabB={1: 23, 3: 98, 5: 187},
            modeLevels={0: 16384, 1: 16384, 2: 32767})
    for caste in (1, 2, 3, 5, 6, 7, 9, 12):
        for plane, mode in ((1, 6), (2, 6), (1, 4)):
            run("ForceModeA", 0, caste, mode, MePlane=plane, MeLocX=99, MeLocY=43,
                AlistT={0: caste * 8}, AlistX={0: 2}, AlistY={0: 5}, MapA={133: 72 if plane == 2 else 1})
            run("ForceModeB", 0, caste, mode, MePlane=plane, MeLocX=81, MeLocY=37, BlistT={0: caste * 8})
    ants = {}
    for letter in "ABR":
        ants.update(slots(letter, (0, 16, 48, 96, 16, 144)))
        ants[letter + "listM"] = dict(enumerate((0, 6, 2, 3, 1, 6)))
    for n in (0, 1, 3, 10):
        run("Recruit", n, **ants)
        run("UnRecruit", 0, TemBModePop={6: n * 2}, **ants)
    run("UnRecruit", 1, TemBModePop={6: 0}, **ants)
    for n in (0, 1, 20):
        data = dict(ListIndexA=7, AlistT=dict(enumerate((0, 16, 144, 176, 224, 144, 144))),
                    AlistM=dict(enumerate((0, 6, 6, 1, 2, 19, 3))))
        run("RecruitRed", n, **data)
        run("UnRecruitRed", **data)
    for caste in (2, 6, 12):
        for auto in (0, 1):
            run("GetNewModeB", caste, ModeAuto=auto, StrategicModeB=4, ModeMe=6)
        run("GetNewModeR", caste, StrategicModeR=5)
        for color in (0, 128):
            run("GetNewMode", caste, caste * 8 + color, StrategicModeR=1, StrategicModeB=3)
    for x, y in itertools.product((0, 60, 127), (0, 30, 63)):
        run("Bounce", x, y)
        run("GetForageDir", x, y, 4, 0)
    for name in ("GetRandDir", "GetAlarmDir", "GetDefendDir", "GetRedDefendDir"):
        run(name, 0, 4, 5)
        run(name, 20, 10, 2)
    run("GetAlarmDir", 1, 1, 2, PherMapA={2047: 127})
    run("GetAlarmDir", 1, 1, 2, PherMapA=bytes(2048))
    for color, side in ((0, "B"), (128, "R")):
        for center, adjacent in ((0, 0), (30, 60), (60, 30)):
            trail = bytearray(2048)
            trail[0], trail[-1] = center, adjacent
            run("GetForageDir", 1, 1, 5, color, **{"PherMap" + side + "T": bytes(trail)})
        run("GetNestDir", 0, 0, 4, color)
        for scent, seed, hole in ((1, 1, 4), (1, 32768, 4), (0, 1, 1), (0, 0, 4), (0, 1, 4)):
            grid = bytearray(2048)
            grid[0], grid[-1] = scent, 99
            run("GetNestDir", 1, 1, 7, color, simulation_lfsr_state=seed,
                **{"PherMap" + side + "N": bytes(grid), "LastNewHole" + side: b.words(hole, hole)})
    for plane in (0, 1, 2, 3):
        for x in (10, 100):
            run("GetDefendDir", 10, 12, 6, MePlane=plane, FuzLocX=x, FuzLocY=12, ChaseSpid=0)
            run("GetRedDefendDir", 10, 12, 6, RedPlane=plane, RedLocX=x, RedLocY=12)
    run("GetDefendDir", 10, 12, 6, MePlane=1, ChaseSpid=1, SpidX=160, SpidY=192)


def creature_cases(run):
    for seed in (0, 1, 2, 0x8001, 0x7221):
        run("DoSow", simulation_lfsr_state=seed, SowX={0: 0, 1: 20, 2: 30},
            SowY={0: 0, 1: 20, 2: 30}, SowDir={0: 0, 1: 2, 2: 4},
            LifeA={21 * 64 + 20: 17}, MapA={30 * 64 + 31: 70})
    run("DoSow", simulation_lfsr_state=0x4001, MapA=bytes(8192), LifeA=bytes(8192))
    lion = dict(LionIndex=1, LionListX={0: 10}, LionListY={0: 10}, LionListM={0: 0},
                LionListT={0: 0}, LionListS={0: 0}, LifeA=bytes(8192), MapA={650: 56})
    run("SetAntLion", 0, **lion)
    for count in (0, 1, 3):
        group = lion | dict(LionIndex=count, LionListX={0: 10, 1: 11, 2: 10},
                            LionListY={0: 10, 1: 20, 2: 10}, LionListM={1: 1, 2: 2})
        run("FindInLionList", 10, 10, **group)
        run("FindInLionList", 10, 11, **group)
        run("KillAntLion", 0, **group)
    for initial, seed in ((0, 1), (1, 1), (1, 512)):
        run("DoAntLions", LionIndex=0, InitialLions=initial, simulation_lfsr_state=seed)
    for tile, seed in ((81, 256), (81, 1), (72, 256), (72, 1)):
        run("DoAntLions", **(lion | dict(MapA={650: tile}, simulation_lfsr_state=seed)))
    run("DoAntLions", **(lion | dict(MapA=bytes([81]) * 8192, simulation_lfsr_state=256)))
    for life, seed in ((0, 1), (16, 0), (145, 1), (254, 1)):
        run("DoAntLions", **(lion | dict(LifeA={650: life}, ListIndexA=1, AlistX={0: 10},
            AlistY={0: 10}, AlistT={0: life}, MeType=16, MePlane=1, simulation_lfsr_state=seed)))
    run("DoAntLions", **(lion | dict(LifeA={650: 16}, ListIndexA=0)))
    for mode, frame, hold in ((1, 1, 0), (1, 4, 1), (1, 5, 2), (1, 4, 0),
                              (2, 3, 0), (2, 0, 0), (3, 0, 0)):
        run("DoAntLions", **(lion | dict(LionListM={0: mode}, LionListT={0: frame},
                                         LionListS={0: hold}, AntsEatenByLions=2)))
    run("DoAntLions", **(lion | dict(LionListM={0: 1}, LifeA=bytes([16]) * 8192)))
    run("DoAntLions", **(lion | dict(LionListM={0: 2}, AntsEatenByLions=14)))
    run("DoAntLions", LionIndex=9, LionListM=bytes([2]) * 10, LionListT=bytes(10))
    for x, y in ((-1, 2), (2, 64), (30, 12)):
        run("PillGetLife", x, y)
        run("PlacePillTile", x, y, 109)
        for d in (0, 1):
            run("StorePillarMap", x, y, PillDir=d)
            run("ReplacePillarMap", x, y, PillDir=d)
            run("PillFoodTile", x, y, PillDir=d, PillarMap={0: 35 * d})
    for seed in (0, 1, 0x8000, 0x8001):
        run("MakeAPill", simulation_lfsr_state=seed)
    run("DoPillar", TERRAINset=1)
    run("DoPillar", TERRAINset=0, PillarState=0)
    for filled in (0, 16):
        run("IsPillDead", PillarX=8, PillarY=10, LifeA=bytes([filled]) * 8192)
    run("MakePillFood", PillDir=4)  # direct switch default, no writes
    for d, (x, y) in enumerate(((20, -6), (134, 20), (20, 69), (-6, 20))):
        run("MakePillFood", PillDir=d, PillarX=20, PillarY=20)
        state = dict(PillarState=1, TERRAINset=0, PillDir=d, LifeA=bytes(8192))
        for seg in (5, 3, 1):
            run("DoPillar", PillarX=20, PillarY=20, PillarSeg=seg, **state)
        run("DoPillar", PillarX=x, PillarY=y, PillarSeg=1, **state)
    for life in ({1299: 16}, bytes([16]) * 8192):
        run("DoPillar", PillarX=20, PillarY=20, PillarState=1, TERRAINset=0, PillDir=0, LifeA=life)


def yard_cases(run):
    for message in (-1, 0, 22, 23):
        run("SendBoyMsg", message)
    for seed in (1, 0, 63056):
        run("SimRain", runtime_lcg=seed, RainOn=0, GlobalKey=0, TERRAINset=0)
    run("SimRain", TERRAINset=0, RainOn=0, GlobalKey=168)
    for count in (0, 1, 2):
        run("SimRain", TERRAINset=0, RainOn=1, RainCnt=count)
    run("SimRain", TERRAINset=1, RainOn=1, RainCnt=4)
    for x, y in ((-1, 0), (0, -1), (12, 15), (11, 16), (0, 0), (11, 15)):
        run("IsValidYard", x, y)
    run("InitGrassMap", GrassMap=bytes([19]) * 24)
    for x, y in ((11, 15), (10, 15), (3, 0), (5, 6)):
        run("GetMowDir", x, y, GrassMap=bytes(24))
        run("GetMowDir", x, y, GrassMap=bytes([255]) * 24)
    for bits in (0, -32768):
        run("NotMowed", 11, 15, GrassMap={11: bits})

    for n, count in enumerate((3, 3, 18, 18, 3, 3, 10, 10, 5, 5, 3, 3, 4, 4, 3, 3)):
        for phase in (0, count):
            run("SimKidInside", NodeNum=n, NodeCnt=phase, ForSaleState=0, CurYardPnt=b.words(11, 8),
                simulation_lfsr_state=n % 3)
    for n in (20, 21):
        for phase in range(8 if n == 20 else 5):
            run("SimKidInside", NodeNum=n, NodeCnt=phase, ForSaleState=0,
                MapMode=bytes(4), YardMode=1, CurYardPnt=b.words(11, 8))
    for n in (30, 31, 32, 33, 34, 35, 38):
        for seed in (0, 1):
            run("SimKidInside", NodeNum=n, NodeCnt=0, ForSaleState=0, simulation_lfsr_state=seed)
    run("SimKidInside", ForSaleState=1)
    run("SimKidInside", NodeNum=10, NodeCnt=3, ForSaleState=0, simulation_lfsr_state=0,
        MapMode=bytes(4), YardMode=2)
    run("SimKidOutside", BoyHere=0, FootHere=0, CurYardPnt=b.words(11, 8))
    for toggle in (0, 1):
        for node, phase, patch in ((0, 0, (0, 2)), (2, 0, (0, 2)), (20, 2, (1, 3))):
            run("SimKidInside", NodeNum=node, NodeCnt=phase, ForSaleState=0, FootTog=toggle,
                CurYardPnt=b.words(*patch), BpopT=1, RpopT=0, CurGameType=2, MePlane=1,
                simulation_lfsr_state=0, LifeA={0: 16}, ListIndexA=1, AlistX={0: 0}, AlistY={0: 0},
                AlistT={0: 16}, SpidX=0, SpidY=0)
    run("SimKidOutside", FootHere=1, YardCycle=5)
    outside = dict(FootHere=0, BoyIsMowing=0, BoyTurnCnt=1, BoyStandCnt=0, CurGameType=1,
                   CurYardPnt=b.words(11, 8), BoyDir=1, BoyX=200, BoyY=100)
    for seed, game in ((450, 1), (150, 1), (25, 1), (1, 3), (1, 0), (16, 1)):
        run("SimKidOutside", **(outside | dict(BoyHere=1, simulation_lfsr_state=seed,
                                               RainOn=int(seed == 25), CurGameType=game)))
    for state, home in ((2, 12), (4, 12), (5, 5)):
        for x, y in ((4, home + 1), (4, home - 1), (4, home), (3, home)):
            run("SimKidOutside", **(outside | dict(BoyHere=state, BoyPx=x, BoyPy=y, BoyTurnCnt=0)))
    for x, y in ((20, 10), (28, 220), (520, 200), (150, 90), (200, 80), (330, 80)):
        run("SimKidOutside", **(outside | dict(BoyHere=5, BoyStandCnt=3, BoyX=x, BoyY=y)))
    for seed in (1, 50):
        run("SimKidOutside", **(outside | dict(BoyHere=3, BoyIsMowing=1, BoyPx=4, BoyPy=5,
            LastMowX=4, LastMowY=6, simulation_lfsr_state=seed, YMapPopB=bytes([2]) * 192,
            YMapPopR=bytes([4]) * 32, red_yard_population_tail=bytes([4]) * 160)))
    for d, toggle in itertools.product((0, 1), (0, 1)):
        run("SimKidOutside", **(outside | dict(BoyHere=3, BoyIsMowing=1, BoyPx=4, BoyPy=6,
            LastMowX=4, LastMowY=6, BoyDir=d, FootTog=toggle, CurYardPnt=b.words(4, 6),
            BoyX=214 if d == 0 else 208, BoyY=105 if d == 0 else 101)))
    for d, x, y in ((0, -2, -2), (1, 120, 10), (0, 5, 5), (1, 6, 6)):
        run("FootFall", x, y, BoyDir=d, LifeA={457: 16, 458: 255, 459: 32}, SuserX=8, SuserY=8,
            MeMode=d, ListIndexA=1, AlistT={0: 16}, AlistX={0: 7}, AlistY={0: 9})
    # No player marker underfoot to end spider control before KillSpider.
    run("FootFall", 6, 6, BoyDir=1, LifeA=bytes(8192), SuserX=8, SuserY=8, MeMode=1)
    # FootFall tests rows through 127. The LifeA read carries to the
    # next column, but FindInAList keeps the original row.
    for marker in (16, 255):
        run("FootFall", 0, 63, BoyDir=0, LifeA=bytes(64) + bytes([marker]) + bytes(8127),
            MeMode=2, ListIndexA=1, AlistT={0: 16}, AlistX={0: 1}, AlistY={0: 0})
    run("MowerFall", 1, 2, CurGameType=0)
    for seed, mode, plane, spider in ((0, 0, 1, 1), (16385, 1, 1, 1), (1, 2, 1, 0), (0, 0, 2, 0)):
        run("MowerFall", 90, 50, CurGameType=1, MeMode=mode, MePlane=plane, SpidOn=spider,
            simulation_lfsr_state=seed, ListIndexA=2, AlistT={0: 0, 1: 16})

    for x, seed, black, red in ((4, 1, 1, 1), (6, 1, 0, 0), (6, 1, 0, 1), (6, 1, 1, 0), (6, 32768, 1, 1)):
        run("SimBird", BirdOn=0, BirdDelay=2, main_iteration_count=3, CurYardPnt=b.words(x, 8),
            simulation_lfsr_state=seed, SwarmCntB=black, SwarmCntR=red)
    run("SimBird", BirdOn=0, BirdDelay=2, main_iteration_count=2)
    bird = dict(BirdOn=1, BirdGoalY=50, BirdGoalX=100, BirdX=90, BirdY=50, MapMode=bytes(4),
                SwarmCntB=9, QueenStorageB=23, SwarmCntR=7, QueenStorageR=5)
    run("SimBird", BirdOn=0, BirdDelay=65536, main_iteration_count=2)
    run("SimBird", simulation_lfsr_state=1, **bird)
    for y in (20, 45, 49, 50, 51, 56, 90, 260):
        run("SimBird", **(bird | dict(BirdY=y, simulation_lfsr_state=(y << 10) & 65535)))
    for opts in (dict(BirdX=0), dict(BirdX=-20), dict(BirdX=510), dict(BirdOn=2),
                 dict(BirdOn=2, BirdY=2), dict(YardMode=2), dict(MapMode=b.words(1, 0)),
                 dict(SwarmCntB=0, QueenStorageB=0, SwarmCntR=0, QueenStorageR=0)):
        run("SimBird", **(bird | opts))
    for key, delay, seed in ((0, 4000, 1), (0, 0, 1), (0x8d, 0, 1), (0, 0, 8)):
        run("SimCat", CatOn=0, CatDelay=delay, GlobalKey=key, simulation_lfsr_state=seed)
    for mode, cycle, frame in ((2, 1, 10), (2, 30, 12), (3, 0, 21), (3, 0, 29)):
        run("SimCat", CatOn=mode, CatCycle=cycle, CatFrame=frame, CatDir=2)
    run("SimCat", CatOn=2, CatFrame=11, CatCycle=30, CatDir=6)
    cat = dict(CatOn=1, CatCycle=120, CatFrame=2, CatX=300, CatY=25, CatDir=2,
               DogX=304, DogY=25, DogDir=2, BoyHere=0, MapMode=bytes(4), YardMode=0,
               simulation_lfsr_state=1)
    for opts in ({}, dict(CatX=495), dict(CatX=252, CatDir=6), dict(CatDir=6, CatFrame=5),
                 dict(CatDir=6, CatFrame=4), dict(CatFrame=0), dict(CatCycle=2), dict(YardMode=2),
                 dict(MapMode=b.words(1, 0)), dict(simulation_lfsr_state=32),
                 dict(simulation_lfsr_state=2), dict(simulation_lfsr_state=2, BoyHere=1),
                 dict(simulation_lfsr_state=2, DogDir=0), dict(DogX=0)):
        run("SimCat", **(cat | opts))
    for x, y in ((4, 0), (9, 0), (5, 1), (6, 0)):
        run("FollowCatDir", DogPx=x, DogPy=y)
    for x, y in ((4, 3), (4, 4), (5, 5), (2, 0), (6, 7), (0, 4), (9, 4)):
        run("FollowBoyDir", DogPx=x, DogPy=y, BoyPx=4, BoyPy=4, BoyIsMowing=1, MapMode=bytes(4))
    for kind in range(5):
        run("MakeBark", kind, 5, MapMode=bytes(4), YardMode=1, DogBarkDelay=0)
    run("MakeBark", 0, 5, MapMode=bytes(4), YardMode=2)
    run("MakeBark", 1, 5, MapMode=bytes(4), DogBarkDelay=3000)
    run("MakeBark", 2, 5, MapMode=b.words(1, 0))
    dog = dict(DogTurnCnt=0, CatOn=0, DogX=250, DogY=120, DogDir=1, NodeNum=38,
               MapMode=bytes(4), DogBarkDelay=0)
    for opts in ({}, dict(CatOn=1), dict(NodeNum=0), dict(DogX=0, DogY=0), dict(DogX=510, DogY=280),
                 dict(DogTurnCnt=2, simulation_lfsr_state=15), dict(DogTurnCnt=2, simulation_lfsr_state=1),
                 dict(DogTurnCnt=2, DogDir=5, simulation_lfsr_state=1)):
        run("SimDog", **(dog | opts))
    for cycle, node, sale in ((1023, 38, 0), (-1, 0, 1), (6, 2, 0)):
        run("DoSimYard", YardCycle=cycle, NodeNum=node, NodeCnt=0, ForSaleState=sale,
            BoyHere=1, CatOn=0, CatDelay=0, CurYardPnt=b.words(11, 8), CurGameType=1,
            GlobalKey=168, RainOn=0, TERRAINset=0)


def colony_cases(run):
    for n, queens in ((0, 0), (3, 0), (4, 6), (81, 72)):
        run("MaintainSwarm", SwarmCntB=n, SwarmCntR=n, QueenStorageB=queens, QueenStorageR=queens)
    for x, y in ((4, 5), (11, 15), (-1, 0), (0, -1)):
        run("GetNearbyPatches", x, y, YMapPopB={69: 10, 70: 1}, YMapPopR={16: 3})
    for color, seed in itertools.product((0, 1), (0, 21505, 26625, 4096, 16385)):
        for x, y in ((0, 0), (11, 15), (4, 8)):
            run("Reproduce", x, y, color, simulation_lfsr_state=seed,
                YMapPopB=bytes([0 if x == 4 else 255]) * 192, YMapPopR=bytes([1]) * 32,
                red_yard_population_tail=bytes([0 if x == 4 else 255]) * 160)
    run("GetNearbyPatches", 0, 0, YMapPopR={16: 3})
    for count in (0, 17):
        run("StartMigrate", 172, 66, YMapPopB={0: count})
    # Invalid column, valid row reads the preceding UnCarryCaste table.
    for value in (0, 4):
        run("StartMigrate", 90, 106, UnCarryCaste={4: value})
    run("EndMigrate", 172, 66, MigrateX=-1)
    for x, y in ((0, 66), (220, 0), (508, 66), (160, 230), (172, 66), (200, 66), (190, 76)):
        run("EndMigrate", x, y, MigrateX=0, MigrateY=0, YMapPopB={0: 19, 16: 246, 17: 3})
    run("SimColonies", YardCycle=1)
    common = dict(YardCycle=32, CurYardPnt=b.words(11, 8), CurGameType=2,
                  YMapPopB=bytes(192), YMapPopR=bytes(32), red_yard_population_tail=bytes(160),
                  BpopT=8, RpopT=9, CastePopB=bytes(12), ForSaleState=0, LastColonyPopR=1)
    for breeders in ({}, {0: 1}, {3: 1}, {4: 1}, {5: 1}):
        run("SimColonies", **(common | dict(CastePopB=bytes(12) if not breeders else breeders)))
    for seed in (0, 5, 0x5401):
        run("SimColonies", **(common | dict(CurGameType=1, BpopT=270, RpopT=1023,
            LayDownQueenMode=1, SwarmDelayB=30, SwarmDelayR=30, QueenStorageB=2, QueenStorageR=3,
            YMapPopB={0: 249, 16: 230, 17: 250}, YMapPopR={0: 250, 1: 249, 16: 250},
            simulation_lfsr_state=seed)))
    run("SimColonies", **(common | dict(RpopT=0, BpopT=0, LayDownQueenMode=1,
                                        SwarmDelayB=1, SwarmDelayR=1)))
    run("SimColonies", **(common | dict(RpopT=0, LastColonyPopR=0, YMapPopB={48: 1, 53: 1})))
    # Equal self terms cancel. East and south can then remove one colour.
    run("SimColonies", **(common | dict(YMapPopB={0: 1, 16: 1, 17: 4, 176: 4, 177: 5},
        YMapPopR={0: 1, 1: 5, 16: 1, 17: 1}, red_yard_population_tail={144: 1})))
    run("SimColonies", **(common | dict(YMapPopB={0: 1}, YMapPopR={0: 2, 1: 1})))
    run("SimColonies", **(common | dict(YMapPopB=bytes([1]) * 192)))
    run("SimColonies", **(common | dict(ForSaleState=1)))
    victory = common | dict(ForSaleState=1, RpopT=0, MapPlane=0, MapMode=bytes(4), YardMode=0,
                            SwarmCntB=7, QueenStorageB=3, SwarmCntR=9, QueenStorageR=4,
                            SwarmXB={0: 16, 1: 241}, SwarmYR={0: 240}, RainOn=1)
    run("SimColonies", **victory)
    run("SimColonies", map_open=True, **(victory | dict(MapPlane=1, MapMode=b.words(1, 0), YardMode=1)))
    run("SimColonies", **(victory | dict(MapPlane=1, MapMode=b.words(1, 0), YardMode=2,
        BoyHere=1, BoyFrame=0, BoyMessOn=1, BoyMsgCnt=12, mapMessage=1234,
        map_message_deadline=999, SwarmCntB=40, QueenStorageB=35)))
    run("SimColonies", **(victory | dict(ForSaleState=0, YMapPopB=bytes([7]) * 192,
        MapPlane=2, MapMode=b.words(2, 0), RainOn=0, LastColonyPopR=0)))

    # Exercise multiple payoff frames and the timeout before dismissal.
    for dismiss in (20, 200):
        run("SimColonies", dismiss=dismiss, complete=2, **victory)
    # SimRain posts a boy message before the payoff draws the ribbon.
    # Its TickCount read must advance the same clock used by DrawYard.
    run("DoSimYard", **(victory | dict(YardCycle=31, TERRAINset=0, RainOn=0, GlobalKey=168,
        NodeNum=1, mapMessage=1234, map_message_deadline=1000)))


def transfers(run):
    patch = dict(CurYardPnt=b.words(11, 8), YMapPnt=b.words(2, 4), CurGameType=2,
                 ColonyTotalBlack=2, BpopT=1, MeType=16, MeNestStarted=1, JustXfered=0,
                 QueenStorageB=2, QueenStorageR=5, SwarmCntB=3, SwarmCntR=7,
                 YMapPopB=bytes(192), YMapSeeds=b.words(*(0x75af + i for i in range(192))))
    for changes in (dict(YMapPnt=b.words(11, 8)), dict(CurGameType=1), dict(ColonyTotalBlack=1),
                    {}, dict(MeType=64), dict(MeType=64, MeNestStarted=0), dict(YMapPopB={36: 8}),
                    dict(ColonyTotalBlack=1, BpopT=3, YMapPnt=b.words(5, 6), YMapPopB={86: 12},
                         red_yard_population_tail={54: 7})):
        run("XferPatch", **(patch | changes))
    for hidden in (0, 1):
        run("XferPatch", map_open=True, **(patch | dict(MapPlane=1, MapMode=b.words(1, 0), FootHere=1,
            mapMessage=1234, map_message_deadline=999, YMapPopB={36: 7}) |
            {"src/ui/map_window.c::g_2994": hidden}))


def player_commands(run):
    p = player_state() | dict(CurGameTool=-1, YellowDied=1, MapPnt=b.words(0, 0),
                              edit_view_columns_tiles=128, edit_view_rows_tiles=64,
                              editTileRect=b.words(4, 8, 320, 160), SpidOn=0,
                              SillySoundsOptionStorage=bytes(4))
    for plane, letter in enumerate("AABR"):
        x = 127 if plane < 2 else 63
        view = p | dict(MapPlane=plane, MePlane=max(1, plane))
        if plane:
            for action in (0, 1):
                run("MapAreaEvent", x, 63, action, front=2, map_open=True, opened=bool(action),
                    **(view | dict(edit_view_columns_tiles=20, edit_view_rows_tiles=12) |
                       {"Life" + letter: {x * 64 + 63: 0}}))
        for action in (0, 1):
            for tx, ty in ((0, 0), (x, 1), (x, 63)):
                run("processEdit", tx, ty, action, opened=True,
                    **(view | {"Life" + letter: {tx * 64 + ty: 0}}))
        for life in (0x10, 0x90, 0x18, 0xff):
            target = view | slots(letter, (life,)) | {"Life" + letter: {457: life}}
            run("processEdit", 7, 9, 1, opened=True, **target)
            run("processEdit", 7, 9, 1, opened=True, **(target | {"ListIndex" + letter: 0}))
        for mode, tool in ((0, 10), (1, -1), (1, 11), (0, 11), (2, -1)):
            run("processEdit", 7, 9, 1, opened=True,
                **(view | dict(MeMode=mode, CurGameTool=tool) | {"Life" + letter: {457: 0}}))
    for tile, body in ((0, 16), (0, 24), (0x10, 16), (0x20, 16), (0x1c, 16)):
        run("processEdit", 7, 9, 1, opened=True, **(p | dict(MapPlane=2, MeType=body,
            LifeB={457: 0}, MapB={457: tile})))
    for plane, letter in ((2, "B"), (3, "R")):
        for tile in (0x18, 0x1c, 0):
            run("processEdit", 7, 0, 1, opened=True, **(p | dict(MapPlane=plane, MePlane=plane) |
                {"Life" + letter: {448: 0}, "Map" + letter: {448: tile}}))
    for body, tile in ((16, 0x48), (16, 0x51), (8, 0), (24, 0), (40, 0), (56, 0), (72, 0)):
        run("processEdit", 21, 20, 1, opened=True, **(p | dict(MeType=body,
            LifeA={1364: 0}, MapA={1364: tile})))
    for life in (0xff, 0xfe):
        run("processEdit", 20, 20, 0, opened=True, **(p | dict(LifeA={1300: life},
            edit_view_columns_tiles=32, edit_view_rows_tiles=32)))
    for plane, letter in enumerate("ABR", 1):
        for front in (1, 2, 3):
            run("processEdit", 7, 9, 0, 1, opened=True, front=front,
                **(p | slots(letter, (16,)) | {"MapPlane": plane, "Life" + letter: {457: 16}}))
    for mode, tool, plane in ((1, -1, 1), (0, 10, 0), (1, 11, 1), (1, -1, 2), (0, 0, 1)):
        run("processEdit", 7, 9, 0, opened=True, front=1,
            **(p | dict(CurGameTool=tool, MeMode=mode, MapPlane=plane, LifeA={457: 0})))
    for keys in (0, 9):
        run("processEdit", 7, 9, 0, keys=keys, front=1, opened=True,
            **(p | slots("A", (0x90,)) | dict(CurGameTool=10, LifeA={457: 0x90})))
    for tool, mode, life, count in itertools.product((-1, 11), (0, 1), (0, 16), (0, 1)):
        run("processSpider", 7, 9, mode, **(p | slots("A", (16,)) | dict(
            MeMode=1, CurGameTool=tool, LifeA={457: life}, ListIndexA=count)))
    run("processSpider", 127, 63, 0, **p)
    for cmd in range(1, 13):
        for mode in (0, 1, 2):
            run("YellowCommand", cmd, **(p | slots("A") | dict(MeMode=mode, MeSMode=cmd-4)))
    for cmd, tool in ((6, 10), (10, 11)):
        run("YellowCommand", cmd, **(p | dict(CurGameTool=tool, GamePaused=1)))
    for cmd in (11, 12):
        run("YellowCommand", cmd, **(p | dict(MeMode=1, MeSMode=cmd-4, SMode=2)))
        run("YellowCommand", cmd, **(p | dict(MeMode=1, MeSMode=0)))
    for plane, y in ((1, 20), (2, 2), (2, 3), (3, 10)):
        for cmd in (7, 8, 9):
            run("YellowCommand", cmd, **(p | dict(MeType=64, MeNestStarted=0, MeLocY=y,
                MePlane=plane, MapPlane=plane, MapB=bytes(4096), LifeB=bytes(4096))))
    run("YellowCommand", 7, **(p | dict(MeDropAlarm=1, ELayerMode=0)))
    run("YellowCommand", 8, **(p | dict(MeType=64, MeNestStarted=0, LifeA=bytes(8192))))
    for mode, moving in itertools.product((0, 1, 2), (0, 1)):
        run("YellowCommandKey", 0x88, **(p | dict(MeMode=mode, MeMoveMe=moving,
                                                 SuserX=20+moving, SuserY=20)))
        run("YellowCommandKey", 0x824, **(p | dict(MeMode=mode, MeSMode=8 * moving)))
    for mode, body, count in ((0, 16, 5), (0, 64, 2), (1, 16, 3), (2, 16, 1)):
        menu = p | slots("A") | dict(MeMode=mode, MeType=body, MeNestStarted=0)
        for item in range(-1, count):
            run("AntMenu", item, **menu)
        if count > 2:
            run("AntMenu", 1, keys=8 if mode else 1, **menu)
    for plane in (1, 2, 3):
        run("ResetYellowVars", plane, 7, 9, **p)
        run("CenterAnt", **(p | dict(MePlane=plane, edit_view_columns_tiles=10,
                                    edit_view_rows_tiles=8)))
    for name in ("DoHealthSetY", "DoWarnSetB"):
        for percent in (-1, 0, 30, 100, 101):
            run(name, percent, opened=True, editMessage=5, edit_message_deadline=999,
                MapPlane=1, SpidOn=0)


def yard_commands(run):
    state = dict(CurYardPnt=b.words(11, 8), YMapPnt=b.words(2, 4), CurGameType=2,
                 ColonyTotalBlack=2, BpopT=1, MeType=16, MeNestStarted=1, JustXfered=0,
                 QueenStorageB=1, QueenStorageR=5, SwarmCntB=0, SwarmCntR=0, YardMode=2,
                 MapPlane=0, YMapPopB=bytes(192), YMapSeeds=b.words(*(0x75af+i for i in range(192))))
    for x, y in ((-1, 0), (0, -1), (12, 0), (0, 16), (0, 0), (11, 15), (11, 8), (2, 4)):
        run("YardArea", x, y, 0, front=6, **state)
    run("YardArea", 11, 8, 1, front=6, **state)
    for game in (0, 1, 3):
        other = state | dict(CurGameType=game)
        run("YardArea", 2, 4, 0, front=6, **other)
        run("ProcYardEvent", 0x190d, front=6, LayDownQueenMode=0, **other)
        run("ProcYardEvent", 0x1910, 11, 8, front=6, LayDownQueenMode=1, **other)
    run("ProcYardEvent", 0x190b, front=6, FlyAwayB=72, CastePopB={3: 1, 4: 0}, **state)
    for seed, black, red in ((0x75af, 8, 0), (0x1234, 4, 6)):
        run("RandWorld", seed, black, red, 2, 4, **state)
    for change in (dict(CurGameType=1), dict(ColonyTotalBlack=1), {}, dict(YMapPopB={36: 8}),
                   dict(MeType=64, MeNestStarted=0)):
        run("YardArea", 2, 4, 1, front=6, **(state | change))
    for kind, body, count in ((1, 16, 2), (2, 16, 0), (2, 32, 1), (2, 64, 2), (2, 16, 1)):
        run("ProcYardEvent", 0x190b, front=6, **(state | dict(
            CurGameType=kind, MeType=body, CastePopB={3: count, 4: 0})))
    for mode in (0, 1):
        run("ProcYardEvent", 0x190d + mode, front=6, LayDownQueenMode=mode, **state)
    for x, y, change in ((11, 8, {}), (8, 5, dict(QueenStorageB=2)), (7, 5, {}),
                         (12, 5, {}), (9, 12, {}), (9, 4, {}), (11, 8, dict(QueenStorageB=0)),
                         (1, 2, dict(QueenStorageB=0, CurGameType=1)),
                         (0, 0, dict(CurYardPnt=b.words(0, 0), YMapPopB={0: 255})),
                         (11, 15, dict(CurYardPnt=b.words(11, 15), CurGameType=1))):
        run("PlaceQueenInYard", x, y, front=6, LayDownQueenMode=1, **(state | change))
    run("PlaceQueenInYard", 11, 8, front=1, **state)
    run("PlaceQueenInYard", 0, 0, 8, 8, 9, 9, front=6, keys=1,
        **(state | dict(QueenStorageB=2, YardMode=0, RainOn=1)))
    run("ProcYardEvent", 0x1910, 10, 9, front=6, **state)
    for choices in ((2, 4), (11, 8, 2, 4), (-1, 2, 12, 2, 2, 4), (0, 0, 11, 15)):
        run("SpecialXfer", *choices, front=6, **(state | dict(
            YMapPopB={184: 3, 36: 8, 191: 5}, YardMode=0)))
    for front, map_open in ((1, False), (2, True)):
        run("SpecialXfer", 2, 4, front=front, map_open=map_open,
            **(state | dict(YMapPopB={184: 3, 36: 8}, MapPlane=1, YardMode=0)))
    for choices in ((2, 4), (11, 8, 2, 4)):
        run("YellowDeath", 3, *choices, front=6, **(player_state() | state | dict(
            YMapPopB={184: 3, 36: 8}, MapPlane=1, YardMode=0)))
        run("DoAntSim", *choices, front=6, **(player_state() | state | dict(
            YMapPopB={184: 3, 36: 8}, MapPlane=1, YardMode=0, Cycle=0, MeMoveMe=0,
            MeHealth=0, MeHealthCntDwn=99, IsGameOver=0, SpidOn=0, WaterTable=64)))


def experiment_commands(run):
    p = player_state() | dict(CurGameType=3, MeMode=2, SpidOn=0, MapMode=b.words(1, 0),
                              MapPnt=b.words(2, 4), editTileRect=b.words(4, 8, 320, 160),
                              ExpLastPnt=b.words(7, 9), SillySoundsOptionStorage=bytes(4))
    for fn in ("EditToolsMenu", "MapToolsMenu"):
        for game, item in ((0, 0), (1, -1), (1, 0), (2, 1), (3, -1), (3, 5), (3, 7)):
            for plane in (1, 2):
                run(fn, item, 4 if item == 5 else -1, opened=True, map_open=True,
                    **(p | dict(CurGameType=game, MeMode=2 if game == 3 else 0, MapPlane=plane,
                                RebornX=12, RebornY=9)))
    for game in (1, 3):
        run("InitYelloAnt", **(p | dict(CurGameType=game, RebornX=12, RebornY=9)))
    run("DoExpMenu", -1, -1)
    run("DoExpMenu", 1, 0, 1, CurExpTool=1, ExpSubStates={1: 1})
    for tool in range(8):
        run("SetExpTool", tool)
        run("DoExpMenu", tool, -1, CurExpTool=3)
        if 1 <= tool <= 6:
            for subtype in range(5 if tool == 5 else 2):
                run("DoExpMenu", tool, subtype, ExpSubStates={tool: -1})
    for plane, letter in enumerate("ABR", 1):
        for t in (0, 3, 16, 0x90):
            run("MagnifyMenu", 7, 9, plane, **(slots(letter, (16,)) | {"Life" + letter: {457: t}}))
        for tool in range(8):
            tile = {"Map" + letter: {457: 0}, "Life" + letter: {457: 16 if tool == 0 else 0}}
            state = p | dict(MapPlane=plane, CurExpTool=tool) | tile
            run("DoTool", 7, 9, **state)
            run("processExp", 7, 9, front=1, opened=True, **state)
        for subtype in (0, 1):
            for y, t in ((0, 0), (9, 0), (9, 0x20)):
                run("ExpAddAnt", 7, y, **(p | dict(MapPlane=plane, ExpSubStates={3: subtype}) |
                    {"Map" + letter: {448+y: t}, "Life" + letter: {448+y: 0}}))
            for keys in (0, 8):
                for x, y in ((0, 0), (7, 9), (127 if plane == 1 else 63, 63)):
                    run("ExpAddFood", x, y, keys=keys, MapPlane=plane, ExpSubStates={4: subtype},
                        **{"Map" + letter: {x*64+y: 0x48 if plane == 1 else 0x10}})
                for tile in (0, 0x20, 0x48 if plane == 1 else 0x10, 0x4b if plane == 1 else 0x13):
                    run("IncFoodHere", 7, 9, keys=keys, MapPlane=plane, FoodA=subtype,
                        **{"Map" + letter: {457: tile}})
            for life in (0, 16, 144):
                run("ExpKillAnts", 7, 9, MapPlane=plane, ExpSubStates={6: subtype},
                    **(slots(letter, (16,)) | {"Life" + letter: {457: life}, "Map" + letter: {457: 0}}))
        for y, tile in ((0, 0), (1, 0x20), (9, 0), (9, 0x20)):
            for subtype, keys in ((0, 0), (1, 0), (0, 8)):
                run("ExpDig", 7, y, 7, y, keys=keys, **(p | dict(MapPlane=plane,
                    ExpSubStates={2: subtype}) | slots(letter) |
                    {"Map" + letter: {448+y: tile}, "Life" + letter: {448+y: 16}}))
    run("ExpKillAnts", 7, 9, MapPlane=1, MapA={457: 0x38}, LionIndex=1,
        LionListX={0: 7}, LionListY={0: 9}, SpidX=112, SpidY=144, ExpSubStates={6: 1})
    run("ExpKillAnts", 0, 0, MapPlane=1, MapA=bytes(8192), ExpSubStates={6: 0})
    run("ExpAddAnt", 7, 9, MapPlane=1, MapA={457: 0x60}, LifeA={457: 16})
    run("ExpDig", 7, 9, 8, 10, MapPlane=1, MapA=bytes(8192), LifeA=bytes(8192))
    # Direct helpers have default switch arms. processExp does not dispatch Yard.
    run("ExpAddAnt", 7, 9, MapPlane=0)
    run("ExpKillAnts", 7, 9, MapPlane=0, ExpSubStates={6: 1})
    for subtype in (0, 1):
        run("ExpDig", 7, 9, 7, 9, MapPlane=0, ExpSubStates={2: subtype})
    for letter in "BR":
        run("ExpDig", 7, 9, 7, 9, ExpSubStates={2: 1}, MapPlane=2 if letter == "B" else 3,
            **{"Life"+letter: {457: 0}, "Map"+letter: {457: 0}})
        for n in (0, 1, 6):
            run("ClearLife"+letter, 7, 9, **(slots(letter) | {"ListIndex"+letter: n}))
            run("FillDirt"+letter, 7, 9, **{"TilesDug"+letter: n, "TileTotX"+letter: 1,
                                                "TileTotY"+letter: 10})
        run("FillDirt"+letter, 7, 9, **{"TilesDug"+letter: 2, "TileTotX"+letter: 33,
                                         "TileTotY"+letter: 1})
    for mask in range(16):
        tiles = {457: 0x60}
        for i, index in enumerate((456, 521, 458, 393)):
            tiles[index] = 0x60 if mask & (1 << i) else 0
        run("ConnectWall", 7, 9, MapA=tiles)
    for x, y in ((0, 0), (7, 9), (127, 63)):
        run("ConnectAll", x, y, MapA={x*64+y: 0x60})
    for keys, subtype in ((0, 0), (0, 1), (8, 0)):
        for tile in (0x50, 0x51, 0x67, 0x68):
            run("DropWall", 7, 9, 10, 13, keys=keys, ExpSubStates={1: subtype},
                MapA={457: tile, 521: 0}, LifeA={457: 0, 521: 16})
        run("DropWall", -1, 5, 0, 5, keys=keys, ExpSubStates={1: subtype})
    for subtype, field in enumerate(("PherMapBN", "PherMapBT", "PherMapRN", "PherMapRT", "PherMapA")):
        for keys, start in ((0, 250), (8, 20), (8, 150)):
            state = dict(ExpSubStates={5: subtype}, **{field: {0: start, 2047: start}})
            run("ExpIncSmell", 0, 0, keys=keys, MapPlane=1, **state)
            run("ExpIncSmell", 127, 63, keys=keys, MapPlane=1, **state)
            run("SmoothACell", 0, 0, **state)
            run("SmoothMany", 63, 31, **state)
            run("GetSM", 0, 0, **state)
            run("SetSM", 0, 0, start * 2 - 60, **state)
    run("SetSM", -1, 0, 255)
    run("GetSM", 0, 32)
    run("ExpIncSmell", 7, 9, MapPlane=2)
    for front in (1, 2):
        for phase in (0, 1, 4):
            run("ReDrawMapEdit", phase, front=front, opened=True, map_open=True,
                editMessage=3, mapMessage=3, edit_message_deadline=999, map_message_deadline=999, **p)
        for tool in (1, 2, 4, 5, 6):
            run("processExp", 7, 9, 7, 9, 9, 11, 9, 11, -1, -1, front=front,
                opened=True, map_open=True, main_cycle_phase=32767, CurExpTool=tool,
                **(p | dict(MapPlane=2 if tool == 2 else 1)))
    run("processExp", 7, 9, **(p | dict(MapPlane=0)))
    run("processExp", -1, -1, 0, 0, front=1, CurExpTool=1, **p)
def controls(run):
    for speed in range(4):
        run("ProcMenu", 0x43 + speed)
        run("ProcMenu", 0x43 + speed)
    for item in range(0x31, 0x37):
        run("ProcMenu", item)
        run("ProcMenu", item, OptionStates=b.words(1), MusicAndEffectsOptions=bytes(4),
            PictureDialogsEnabled=bytes(2), AdviceFeedbackEnabled=0, SillySoundsOptionStorage=b.words(1, 0))
    for paused, tool in itertools.product((0, 1), (-1, 10, 11)):
        run("ProcMenu", 0x41, GamePaused=paused, CurGameTool=tool, SaveGamePaused=1)
    for name, prefix in (("ProcModeEvent", "mode"), ("ProcCasteEvent", "caste")):
        for auto in (0, 1):
            settings = {prefix.title()+"Auto": auto, prefix+"Set": 2-auto,
                        prefix+"Levels": b.words(0, 65535, 0)}
            for button in (1, 2, 3, 4, 5, 12, 13, 14):
                run(name, button, **settings)
            for triple in [(65535, 0, 0), (0, 65535, 0), (0, 0, 65535), (32767, 16384, 16384)]:
                run(name, 10, *triple, **settings)


def views(run):
    for plane in range(1, 4):
        state = dict(MapPlane=plane, MapPnt=b.words(12, 12), edit_view_columns_tiles=12,
                     edit_view_rows_tiles=8, map_background_redraw_phase=1)
        for opened in (False, True):
            run("ProcMenu", 0x25 + plane, opened=True, **state)
            run("GotoSpider", SpidOn=int(opened), SpidX=1600, SpidY=288, opened=opened, **state)
            run("GotoBQueen", LastBlackEgg=b.words(63, 63), opened=opened, **state)
            run("GotoRQueen", LastRedEgg=b.words(-1, -1), opened=opened, **state)
            for target in range(1, 4):
                run("GotoMapPoint", target, 40, 61, opened=opened, **state)
            for dx, dy in ((0, 0), (1, -1), (-25, 4), (5, 23), (120, 0), (0, -20)):
                run("edit_scroll_and_redraw", dx, dy, opened=opened, **state)
            for x, y in ((0, 0), (127 if plane == 1 else 63, 63), (13, 16)):
                run("MapAreaEvent", x, y, opened=opened, front=2, map_open=True, **state)
        for item, mode in enumerate((4, 5, 8, 6, 7), 0x109):
            run("ProcMapEvent", item, front=2, map_open=True, MapMode=b.words(plane, 0), **state)
            run("ProcMapEvent", item, front=2, map_open=True, MapMode=b.words(mode, 0), **state)
        for result in range(-1, 6):
            run("EditScentMenu", result, front=1, opened=True, ELayerMode=3, **state)
    for hidden in (0, 1):
        run("ProcMapEvent", 0x10e, front=2, map_open=True, **{"src/ui/map_window.c::g_2994": hidden})
    # The second argument selects the session's open-Yard shorthand on the
    # native side. DOS receives MENU_CMD_YARD in the same four starting views.
    for previous in range(4):
        run("ProcMenu", 0x21, 0, MapPlane=0, MapMode=b.words(0, 0), YardMode=previous,
            ColonyUpdateFlag=1, RainOn=1, BoyHere=0, directed=True)
    for mode in range(4):
        for previous in (mode, (mode+1) % 4):
            run("ProcMenu", 0x21+mode, MapPlane=0, MapMode=b.words(0, 0), YardMode=previous,
                ColonyUpdateFlag=1, RainOn=1)
        for time in (0, 4099, 4100, 8099, 8100, 0x80000000):
            run("CalcScore", CurGameType=mode, GameTime=time)
            run("CalcScore", CurGameType=mode, GameTime=time, HistStart=0, HistCnt=3,
                H_BHeal={61: 98, 62: 99}, H_BFood={61: 200, 62: 301}, H_RFood={63: 444},
                TotalEggsLaidB=102, TotalEggsDiedB=50, BlackLost=401, RedLost=100,
                YMapPopB={0: 1, 50: 1, 191: 2})


def cheats(run):
    for row in range(23):
        for flag in (0, 1):
            run("CheatKeys", row, GamePaused=flag, Invincible=flag, RevSpider=flag,
                NeverHungry=flag, AlwaysHealthy=flag, MeHealth=25, MeLocX=20, MeLocY=14,
                PictureDialogsEnabled=b.words(flag), QueenStorageB=32767, QueenStorageR=32767,
                YMapPopB={0: 255, 191: 254}, BColoniesStarted=32767,
                map_open=bool(flag), RainOn=flag, dismiss=flag*20)
    for row in (9, 10):
        for x, y in ((0, 0), (63, 63), (127, 30)):
            run("CheatKeys", row, MeLocX=x, MeLocY=y)
    for color in (0, 1):
        for keys in (4, 12, 5, 13):
            run("MapToYellowAnt", color, front=2, keys=keys, map_open=True)
            run("MapToYellowAnt", color, front=2, keys=keys, map_open=True,
                **slots("A", (0x90, 0, 0x92, 0x10, 0, 0x60)))
        run("MapToYellowAnt", color, front=2, keys=5, map_open=True, ListIndexA=1000)
        run("MapToYellowAnt", color, front=2, keys=5, map_open=True, ListIndexA=990,
            fd_3D57_0798=b.words(1, 0, 0, 0))
        many = dict(enumerate([16 if color else 144]*60))
        run("MapToYellowAnt", color, front=2, keys=13, map_open=True, ListIndexA=60,
            AlistT=many, AlistX=dict(enumerate(range(60))), AlistY={i: 4 for i in range(60)})
    for seed in range(48):
        run("MysteryButton", front=2, map_open=True, runtime_lcg=seed, Invincible=seed % 2)


def navigation(run):
    for prompt, count in enumerate((2, 3, 2)):
        for button in range(count):
            run("ui_choice_prompt", prompt, button)
    hist = "src/ui/history_window.c::"
    for graph in range(10):
        run("ToggleHistButton", graph)
        run("ToggleHistButton", graph, **{
            hist+"shownGraphs": b.words(0, 1, 2, 3), hist+"freeColors": 0,
            hist+"histColor": {1: 1, 2: 2, 3: 3}, hist+"histShown": {i: 1 for i in range(4)}})
    info = "src/ui/info_cards.c::"
    for card in (1, 2, 32767, -128):
        for index in (0, 1, 15, 16, 32767):
            run("ProcInfoEvent", card, **{info+"g_2E04": {0: 128, 1: 200, 14: 300},
                                         info+"g_2E24": index, info+"g_2E26": 201})


def edge_cases(run):
    run = partial(run, directed=True)
    # CheatKeys.queen-right-edge. Worker, spider and retained Experimental
    # coordinates after exchange. The player marker is absent in mode 2.
    for row, x in itertools.product((7, 8), (62, 63)):
        for plane, mode in itertools.product((1, 2, 3), (0, 1, 2)):
            if mode == 1 and plane != 1:
                continue
            run("CheatKeys", row, MeLocX=x, MeLocY=12, MePlane=plane, MapPlane=plane,
                MeMode=mode, MeType=16, GamePaused=1, CurGameType=3 if mode == 2 else 1,
                SpidOn=int(mode == 1), SpidX=x*16+8, SpidY=12*16+8,
                **{"Life" + "ABR"[plane-1]: {x*64+12: 255 if not mode else 0}})
        side = "B" if row == 7 else "R"
        for y, tile, count in ((0, 24, 0), (1, 46, 0), (2, 47, 0), (12, 32, 499),
                               (12, 32, 500), (53, 32, 0), (54, 32, 0), (63, 32, 0)):
            # S=16 rolls the black connection on the first deep dig.
            run("CheatKeys", row, MeLocX=x, MeLocY=y, MePlane=1, simulation_lfsr_state=16,
                MapB=bytes(4096), MapR=bytes([tile])*128 + bytes(3968),
                ExitMapB=bytes([tile])*128 + bytes(3904) + bytes([51])*64,
                ExitMapR=bytes([9])*4096, LifeA=bytes([170])*8192,
                AlistX=bytes([205])*1001, LifeR=bytes([205])*4096,
                **{"ListIndex" + side: count})
    # Wider surface positions, including fresh Experimental and both
    # sides of each 1001-byte surface list boundary.
    for row, (x, y) in itertools.product((7, 8), ((64, 32), (78, 0), (94, 1),
                                                 (109, 63), (125, 12), (127, 63))):
        run("CheatKeys", row, MeLocX=x, MeLocY=y, MePlane=1, MeMode=2, CurGameType=3,
            MapR=bytes([32])*4096, ExitMapB=bytes([32])*4096, ExitMapR=bytes([32])*4096)

    # MagnifyMenu.yard-plane. Compare the Life return and the held
    # normal-tool Edit path, including empty-tile fallthrough.
    yard = player_state() | dict(CurGameType=2, MapPlane=0, YardMode=3, CurGameTool=-1,
                                 MapPnt=b.words(0, 0), editTileRect=b.words(0, 0, 320, 192),
                                 YellowDied=1, MeMoveMe=0)
    for life in (0, 3, 16, 0x98):
        state = yard | dict(LifeA={131: life})
        run("MagnifyMenu", 2, 3, 0, **state)
        for front in (1, 6):  # Edit in front, or behind Yard as in the witness
            run("processEdit", 2, 3, 0, 1, opened=True, front=front, **state)
    run("processEdit", 2, 3, 0, 1, opened=True, front=1,
        **(yard | dict(CurGameType=3, CurExpTool=0, LifeA={131: 16})))

    # DoAntSimA.queen-live-slot. queen_live.py isolated turns and
    # carry through 255, with both generators and all written grids checked.
    empty = dict(MapA=bytes(8192), LifeA=bytes(8192), MapB=bytes(4096), LifeB=bytes(4096),
                 MapR=bytes(4096), LifeR=bytes(4096), ExitMapB=bytes(4096),
                 HealthB=100, HealthR=100, PherMapF=bytes(2048), TERRAINset=0,
                 PherMapBN=bytes(2048), PherMapRN=bytes(2048), PherMapBT=bytes(2048),
                 PherMapRT=bytes(2048))
    for x, y, mode, t, status, extra in (
            (234, 26, 2, 17, 0, {}), (226, 29, 4, 148, 0, {}),
            (22, 226, 2, 51, 0, {}), (226, 54, 6, 51, 0, {}),
            (234, 11, 7, 179, 0, {}), (234, 17, 2, 21, 120, {}),
            (234, 26, 2, 17, 0, dict(PherMapF={1709: 1})),
            (234, 26, 2, 17, 0, dict(MapR={2713: 73})),
            (226, 29, 4, 148, 0, dict(MapR={2142: 90})),
            (255, 26, 4, 18, 0, {}), (22, 255, 2, 51, 0, {}),
            (246, 29, 4, 148, 0, {})):
        run("DoAntSimA", **ant(t, mode, status, seed=12345, AlistX={0: x}, AlistY={0: y},
                               **(empty | extra)))
    run("IsItYellow", 1, 234, 26, MePlane=1, MeMode=0, LifeR={2714: 255})
    run("AlarmHere2", 226, 54, 40, PherMapF=bytes(2048))
    run("JamScentRN", 246, 29, 119, YMapSeeds=bytes(384))
    run("JamScentBT", 256, 2, 119, PherMapRT=bytes(2048))
    run("DecTSmell", 234, 26, 0, PherMapRN={1709: 82})
    run("ForceModeA", 0, 3, 2, **ant(26, AlistX={0: 234}, AlistY={0: 26}, MapR=bytes(4096)))
    run("DeadAntHere", 234, 26, 0, **empty)

    # contracts.edge_cases. The cheat stamps 64*x+y-6098 in the surface modes.
    for t, mode in itertools.product((19, 147), (226, 234)):
        run("DoAntSimA", **ant(t, mode, MapA=bytes(8192), SowY={2: 0}, hScrollMax=0,
                               SwarmXB=bytes(50)))
    run("DoAntSimA", **ant(147, 234, SwarmXB={0: 255, 1: 255}))
    run("DoAntSimA", **ant(19, 226, SowY={2: 32767}))
    run("DoAntSimA", **ant(147, 234, seed=0x4000, HealthR=0))  # expires before counting
    for x, y, count in ((93, 18, 0), (94, 18, 0), (109, 58, 0), (94, 0, 499), (93, 18, 500)):
        run("CheatKeys", 8, **ant(19, MeLocX=x, MeLocY=y, ListIndexR=count,
                                  ExitMapB=bytes([46 if not y else 0])*4096, LifeA=bytes(8192)))

    for side, prior, row in (("B", "A", 7), ("R", "B", 8)):
        nest = (bytes([24]) + bytes([46])*63)*64
        for x in (0, 1, 21, 63):
            run("SmoothEdges" + side, x, -1, **{"Map" + side: nest,
                "Map" + prior: {-1: 79}})
        for x in (0, 19):
            run("CheatKeys", row, MePlane=1, MeLocX=x, MeLocY=0,
                **{"Map" + side: nest, "Map" + prior: {-1: 46}})

    pit = dict(LionIndex=1, LionListM={0: 0}, LionListT={0: 0}, LionListS={0: 0},
               LifeA=bytes(8192), MapA=bytes(8192), simulation_lfsr_state=55371,
               PictureDialogsEnabled=bytes(2))
    for x, y, extra in ((86, 63, {}), (86, 63, dict(LifeA={88*64: 19})),
                        (127, 63, dict(LifeB={64: 147})),
                        (0, 0, dict(ExitMapR={4031: 19}, simulation_lfsr_state=32769))):
        run("DoAntLions", LionListX={0: x}, LionListY={0: y}, **(pit | extra))
        run("DoAntLions", LionListX={0: x}, LionListY={0: y}, **(pit | extra | dict(
            LionListM={0: 1}, LionListT={0: 4}, LionListS={0: 2}, LifeA=bytes([19])*8192)))

    # Six neighbours. The seventh at (87,64) determines pit survival.
    for t in (0, 19):
        life = bytearray(8192)
        for k in (5566, 5630, 5631, 5568, 5503, 5502):
            life[k] = 19
        life[88*64] = t
        run("DoAntLions", LionListX={0: 86}, LionListY={0: 63},
            **(pit | dict(LionListM={0: 1}, LifeA=bytes(life))))

    p = player_state()
    for x, y, field, idx in ((64, 54, "LifeA", 65*64), (127, 54, "LifeB", 0),
                             (127, 112, "LifeB", 63)):
        for t in (0, 19, 254, 255):
            run("FootFall", x, y, **(p | dict(BoyDir=0, LifeA=bytes(8192), LifeB=bytes(4096),
                SuserX=0, SuserY=0, simulation_lfsr_state=48231) | {field: {idx: t}}))
    # A direct matching-slot control reaches DeadAntHere with the
    # unmodified high row. The corpse ring retains that original row.
    for x, life in ((64, dict(LifeA={65*64: 19})), (127, dict(LifeB={0: 19}))):
        run("FootFall", x, 64, **(p | life | dict(BoyDir=0, ListIndexA=1, AlistX={0: x},
            AlistY={0: 64}, AlistT={0: 19}, MapB=bytes(4096), TERRAINset=1)))
    for x, y, direction in ((1024, 0, 0), (0, 0, 6), (2047, 0, 2)):
        run("MoveSpider", **(p | dict(CurGameType=2, TERRAINset=1, SpidOn=1, SpidX=x,
            SpidY=y, SpidDir=direction, Scycle2=0, SMode=1, MeSMode=0, RevSpider=0,
            LifeA=bytes(8192), MapA=bytes([3])*8192, simulation_lfsr_state=7686)))
    run("MoveSpider", **(p | dict(MeMode=1, TERRAINset=1, SpidOn=1, SpidX=1024, SpidY=-4,
        SMode=3, Starg=-2, EatCnt=3, SpidDir=0, MeSMode=0, LifeA=bytes(8192))))
    for tile in (0, 46):
        run("YellowDeath", 0, **(p | dict(CurGameType=3, MePlane=2, MapPlane=2,
            MeLocX=32, MeLocY=12, RebornX=32, RebornY=12, MeDir=2, MeStartedFight=1,
            MapB={32*64+12: tile}, LifeB={32*64+12: 255, 33*64+12: 147})))
    for seed in (1234, 0):
        run("YellowDeath", 3, -1, 2, 1, 1, 0, 2, front=6, **(p | dict(
            CurGameType=2, ColonyTotalBlack=2, CurYardPnt=b.words(1, 1), YardMode=0,
            YMapPopB={17: 1, 2: 1}, YMapPopR={2: 0}, YMapSeeds={48: seed & 255, 49: seed >> 8})))

    # LoadGame.surface-slot-1000. SaveRec supplies identical first 1000 slots.
    tail = (25, 31, 2, 19, 120)
    for count, values in ((1000, (0, 0, 0, 0, 0)), (1000, tail), (999, tail)):
        run("LoadGame", CurGameType=3, ListIndexA=count, gfx_display_mode=8,
            editTileRect=b.words(0, 0, 320, 192), **{
                "Alist" + name: bytes(1000) + bytes([value]) for name, value in zip("XYMTS", values)})

    # YellowDialog.eating: timeout, pending, frame close, BIOS key,
    # outside desktop click and inside object click. Only one egg is due.
    for route, yard in [(n, None) for n in range(6)] + [(4, 0), (0, 2)]:
        run("EatMyFood", 1, route, opened=True, ticks=(100, 101), front=6 if yard is not None else 1,
            editTileRect=b.words(2, 4, 100, 100), YardMode=yard or 0, MapMode=bytes(4),
            RainOn=1, SwarmCntB=1, SwarmCntR=1, QueenStorageB=1, QueenStorageR=1,
            SwarmXB={0: 19}, SwarmXR={0: 19}, ColonyUpdateFlag=1,
            PictureDialogsEnabled=b.words(1), SillySoundsOptionStorage=b.words(1, 0),
            MapPlane=1, MapPnt=b.words(0, 0), ELayerMode=-1, SpidOn=0, GamePaused=0,
            EggBalloonCnt=1, EggBalloonTicks=0, CurEggPlane=1, CurEggPnt=b.words(2, 2),
            LastFightPnt=b.words(-1, -1), LastQueenPnt=b.words(-1, -1),
            LastRestPnt=b.words(-1, -1), simulation_lfsr_state=1)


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
        tutorial(c.run)
        yard_creatures(c.run)
        steering(c.run)
        lifecycle(c.run)
        player(c.run)
        spider(c.run)
        # Overlapping suites each alternated from the fresh world. Keep
        # that input order even where an earlier suite has an odd count.
        c.world_index.clear()
        nests(c.run)
        c.world_index.clear()
        surface_actions(c.run)
        red_initiator(c.run)
        interactions(c.run)
        surface_roles(c.run)
        simulation_step(c.run)
        c.world_index.clear()
        strategy_cases(c.run)
        creature_cases(c.run)
        yard_cases(c.run)
        colony_cases(c.run)
        transfers(c.run)
        player_commands(c.run)
        yard_commands(c.run)
        experiment_commands(c.run)
        controls(c.run)
        views(c.run)
        cheats(c.run)
        navigation(c.run)
        edge_cases(c.run)
        if not only or session_handlers.intersection(only):
            startup(c, Original, messages, leaders)
        c.report()
        process.stdin.close()
        if process.wait():
            raise RuntimeError("native driver failed")


def main(library, *only):
    with tempfile.TemporaryDirectory(dir=Path(library).parent) as tmp:
        exe = Path(tmp) / "sim_compare.exe"
        subprocess.run(["g++", "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror",
                        "-Icore/include", Path(__file__).with_suffix(".cpp"),
                        library, "-o", exe], check=True)
        compare(exe, only)


if __name__ == "__main__":
    main(*sys.argv[1:])
