"""Compare main from NewGame(1) to pass heads in the original executable.

The DOS services below implement a logical desktop. The game draw hooks,
chooser, generation, simulation, and outer loop execute on the original CPU.
"""
import collections
import struct
import types

from worldgen_compare import address, b, sine, terrain_services


session_handlers = set("""
    SeedSRand SeedRRand NewGame main DoScenario SetDefaultWindows RandYard RandWorld
    OpenEditWindow OpenMapYard OpenModeWindow OpenCasteWindow OpenHistoryWindow OpenInfoWindow
    OpenMiniMapWin DoTab YardToMap SetYardMode SetMapPlane SetMapPlaneLocation SetMapModeAnt
    ScoreDialog DrawCastePopUp PictureDialog CountAnts YellowDialog YellowBirth SpiderDialog
    win_Close win_lower_or_dismiss win_track_move win_track_resize win_toggle_zoom
    win_step_object_focus win_dispatch_desktop_click DoWinHelp
    SimColonies DrawSimPayoff DialogWaitInit DialogAbortOrCont YellowHelp myDelay MapToYard
    win_redraw_current_clip ProcHistoryEvent EndGameDialog ProcYardEvent ui_prompt_save_discard_cancel
""".split())


def startup(c, original, messages, leaders):
    class Desktop(original):
        windows = {0: 1, 0x100: 2, 0x1200: 3, 0x1300: 4, 0x1500: 5, 0x1900: 6, 0x500: 7}
        main = b.symbol("main")["seg"] * 16
        pass_head = address("win_NoWindowsShouldBeLocked")
        step = address("DoAntSim")
        poll = address("DialogAbortOrCont")
        wait = address("WaitedEnough")
        delay = address("myDelay")
        timer = b.match.DGROUP_SEG * 16 + 0x8ba8
        main_bp = 0xa440
        stamp = b.match.DGROUP_SEG * 16 + main_bp - 10  # main.yard-stamp

        def _on_block(self, cpu, pc, size, userdata):
            if self.overlay_frames and pc == self.overlay_frames[-1]["return"]:
                return super()._on_block(cpu, pc, size, userdata)
            if pc == self.pass_head:
                if self.selecting_yard:
                    self.set_reg("sp", self.reg("sp") + 4)  # ProcMenu arguments
                    self.selecting_yard = False
                else:
                    self.observe()
                    if self.population and self.steps:
                        # Make sure both branches were visible in the original.
                        assert self.word(address("ColonyUpdateFlag")) == (0 if self.steps == 1 else 1)
                    if self.population and self.steps == 0:
                        # Graphic menu at the first pass head. Return here
                        # with main's frame and its uninitialised slot live.
                        self.selecting_yard = True
                        self.write(0x92000, b.words(0, 0, 0, 0, 0, 0, 0xfd24, 0))
                        return self.call_game("ProcMenu", (0, 0x9200))
                if self.steps == self.passes:
                    # main is an infinite loop. Return at the test boundary.
                    self.set_reg("si", self.initial_registers["si"])
                    self.set_reg("sp", self.initial_registers["sp"])
                    return self._return_far()
                self.steps += 1
                if self.population:
                    assert self.word(address("YardMode")) == 3 and 0x1900 in self.order
                    self.set_word(address("ColonyUpdateFlag"), 1)
            if pc == self.step and self.steps == 1:
                self.set_word(address("simulation_lfsr_state"), 12345)
                self.write(address("runtime_lcg"), struct.pack("<I", 424242))
            if pc in (self.poll, self.wait, self.delay):
                # profile-v2: myDelay charges the primary wait for positive
                # intervals only. Birth also charges its outer myDelay(1).
                sp = self.reg("ss") * 16 + self.reg("sp")
                caller = self.word(sp)
                if ((pc == self.poll and caller != 0x2a4) or
                        (pc == self.wait and caller == 0x290 and self.word(sp + 8)) or
                        (pc == self.delay and self.birth and self.word(sp + 4) == 1)):
                    self.tick += 1
            if pc in self.callback_addresses:
                name, spec = self.callback_addresses[pc]
                unit = b.symbol(name).get("unit", "root")
                if pc != address(name) or unit == "root" or unit in self.loaded_units:
                    # Suppress the per-call byte trace for large world writes.
                    # Every binding is checked at each observation below.
                    sp = self.reg("ss") * 16 + self.reg("sp")
                    if name in ("win_Open", "win_Close", "win_toggle_zoom", "win_Swap", "win_DrawWindow"):
                        return self.window_service(name, sp)
                    if name == "app_cleanup_and_exit":
                        assert self.choice == -1
                        self.observe()
                        self.set_reg("sp", self.initial_registers["sp"])
                        return self._return_far()
                    if name == "ui_pump_events_edge_scroll" and self.word(sp) == 0x2ec:
                        self.tick += 1
                    args = [self.word(sp + 4 + 2*i) for i in range(spec.stack_words)]
                    result = spec.handler(self, args)
                    if isinstance(result, tuple):
                        self.set_reg("ax", result[0])
                        self.set_reg("dx", result[1])
                    elif result is not None:
                        self.set_reg("ax", result)
                    return self._return_far(spec.pop)
            for unit, start, stop, name in self.intervals.get(pc >> 10, ()):
                if start <= pc < stop and (unit == "root" or unit in self.loaded_units):
                    self.executed[name].add((pc, size))
            super()._on_block(cpu, pc, size, userdata)

        def window_service(self, name, sp):
            # Run the game callbacks at their synchronous window-manager
            # boundaries. Re-enter this service after each DOS far return.
            if not self.frames or self.frames[-1][0] != sp:
                self.pending = []
                self.frames.append((sp, self.pending, 0))
                changed = ["win_EditChanged", "win_MapChanged"]
                if name == "win_DrawWindow":
                    self.draw(self.reg("ax") & 0xff00)
                elif name == "win_Swap":
                    origin, win = self.word(sp + 4), self.word(sp + 6)
                    if origin in self.order:
                        self.order.remove(origin)
                        self.pending.extend(changed)
                    self.pending.extend(changed)
                    self.pending.append(win)
                    self.draw(win)
                elif name == "win_Open":
                    win = self.word(sp + 4)
                    if self.order[:1] != [win]:
                        self.pending.extend(changed)
                        self.pending.append(win)
                        self.draw(win)
                else:
                    if name == "win_Close":
                        self.order.remove(self.reg("ax"))
                    else:
                        assert self.reg("ax") == 0
                        self.zoomed = True
                        self.write(address("editTileRect"), b.words(0, 0, 576, 400))
                    self.pending.extend(changed)
                    for win in reversed(self.order):
                        self.draw(win)
            else:
                _, self.pending, arg_bytes = self.frames[-1]
                self.set_reg("sp", self.reg("sp") + arg_bytes)
                sp += arg_bytes
            while self.pending:
                fn = self.pending.pop(0)
                if isinstance(fn, int):
                    if fn in self.order:
                        self.order.remove(fn)
                    self.order.insert(0, fn)
                    continue
                args = (3,) if fn.startswith("win_Draw") else ()
                self.frames[-1] = (sp - len(args) * 2, self.pending, len(args) * 2)
                return self.call_game(fn, args)
            self.frames.pop()
            self.write(address("clip_window_z_order"), b.words(*self.order, 0x8000))
            self._return_far()

        def call_game(self, fn, args):
            frame = b.words(self.reg("ip"), self.reg("cs"), *args)
            self.set_reg("sp", self.reg("sp") - len(frame))
            self.write(self.reg("ss") * 16 + self.reg("sp"), frame)
            target = b.symbol(fn)
            vector = b.match.vector_for(target.get("unit"), target["seg"], target["off"])
            if vector:
                return self._jump(b.exe.MANAGER_SEG, vector.offset)
            return self._jump(target["seg"], target["off"])

        def draw(self, win):
            if win in (0, 0x100):
                self.pending.append("win_DrawEditWindow" if win == 0 else "win_DrawMapWindow")
            elif win == 0x1900:
                self.pending.append("win_DrawYardWindow")

        def observe(self):
            head, native = self.observations.pop(0)
            actual = [self.tick, *struct.unpack("<ih", self.read(self.timer, 6)),
                      *struct.unpack("<i", self.read(self.stamp, 4)),
                      int(self.zoomed), *(self.windows[w] for w in self.order)]
            assert head == actual, (head, actual)
            for key, data in native.items():
                dos = self.read(address(key), len(data))
                if dos != data:
                    i = next(i for i, v in enumerate(dos) if v != data[i])
                    raise AssertionError(f"choice {self.choice} pass {self.steps} {key} byte {i}: "
                                         f"DOS {dos[i]}, C++ {data[i]}")

        def event(self, vm, args):
            if self.order[0] == 0x1e00:
                return 0
            code = 0x1a00 if self.order[0] == 0x1a00 else 0x200 + (6, 2, 3, 4, 5)[self.choice]
            self.set_word(args[0] + args[1]*16 + 12, code)
            return 1

        def window_model(self, callbacks):
            # A VGA Edit resource with a draggable title. Layout and clipping
            # are external. Keep the actual z-order, lifecycle and redraw loops.
            def reclip(vm, args):
                order = struct.unpack("<32H", vm.read(address("clip_window_z_order"), 64))
                self.order = list(order[:order.index(0x8000)])

            def layout(vm, args):
                self.zoomed = bool(vm.word(0x9901c) & 0x80)
                wh = (576, 400) if self.zoomed else (320, 192)
                vm.write(address("editTileRect"), b.words(0, 0, *wh))

            def hook(offset, target):
                f = b.symbol(target)
                self.cpu.mem_write(b.match.DGROUP_SEG*16 + offset, b.words(f["off"], f["seg"]))

            hook(0x62e0, "app_window_state_changed")
            hook(0x62ec, "app_window_layout_changed")
            hook(0x62e4, "ui_pre_event_hook_noop")
            hook(0x62e8, "ui_pre_event_hook_noop")
            hook(0x62f4, "app_before_window_close")
            self.cpu.mem_write(0x9900c, b.words(2))
            self.cpu.mem_write(0x9901c, b.words(0x70e))
            self.cpu.mem_write(0x9902c, b.words(0, 0x9910, 0, 0x9920))
            self.cpu.mem_write(0x99221, bytes([12]))
            callbacks["win_rebuild_visible_clips"] = b.Callback(0, reclip)
            callbacks["win_Recalc"] = b.Callback(0, layout)
            callbacks["win_constrain_drag_rect"] = b.Callback(0, lambda *_: 0, pop=4)
            callbacks["win_ObjAddr"] = b.Callback(0, lambda *_: (0, 0x9910))
            callbacks["win_locked_resource_ptr"] = callbacks["win_WinRectAddr"] = callbacks["win_WinAddr"]
            for key in ("win_DrawWindow win_deactivate_pointer_regions win_activate_pointer_regions "
                        "win_redraw_desktop_menu clip_set_desktop_region clip_restrict_rect clip_SubExclude "
                        "clip_expand_by_rect clip_set_screen_intersection clip_set_screen_region "
                        "GRectInvOutline win_focus_nearest_object hotbox_center_pointer "
                        "win_ModeControlClosed win_CasteControlClosed win_set_flag_0040 "
                        "win_clear_flag_0040 win_MakeObjVisible win_MakeObjInvisible").split():
                callbacks[key] = b.Callback(0, lambda *_: 0)
            callbacks["win_object_count"] = b.Callback(0, lambda *_: 4)
            callbacks["win_is_obj_selectable"] = b.Callback(0, lambda *_: 1)
            callbacks["input_get_object_hit_rect"] = b.Callback(0, lambda *_: 1)

        def scenario(self, choice, passes, restart, operations, population=False):
            self.population, self.selecting_yard = population, False
            c.send("startup " + " ".join(map(str, (choice, passes, restart, int(population), *sine, *operations))))
            state = c.state()
            self.observations = [(list(map(int, c.line().split())), c.state())
                                 for _ in range(1 + passes + len(operations) + (restart != -2))]
            self.steps, self.passes, self.choice = 0, passes, choice
            self.birth = False
            self.tick, self.zoomed, self.order, self.frames = 1062, False, [], []
            self.first = self.last = 0
            self.executed = collections.defaultdict(set)
            self.intervals = collections.defaultdict(list)
            for name in session_handlers | {"MapAreaEvent", "ProcMapEvent", "CheatKeys", "ProcMenu"}:
                f = b.functions.get(name)
                start = address(name)
                for page in range(start >> 10, ((start + f["size"]) >> 10) + 1):
                    self.intervals[page].append((f["unit"], start, start + f["size"], name))
            callbacks = terrain_services()
            self.graphics(callbacks)
            self.transfer_map(callbacks)
            self.payoff(callbacks, False)
            del callbacks["DialogWaitInit"]
            del callbacks["myDelay"]
            for name in ("win_NoWindowsShouldBeLocked snd_service_pending ui_pump_events_edge_scroll "
                         "win_Open win_Close win_toggle_zoom win_FlushEvents win_ModeControlChanged "
                         "win_CasteControlChanged gr_BitMapSize SetEditWinTitle ZapEuMapAt myBeginSound "
                         "myBeginSong clip_SetWin clip_Off win_SetObjSelectedState SetMenuEntries "
                         "edit_invalidate_life_cache win_SetColorFromObjNum win_DrawBitMapAtObjNum "
                         "win_DrawHistoryWindow app_cleanup_and_exit DrawSimColonies DrawColonyBars "
                         "win_SetObjFormatStr _fstrcat StillDown kbd_poll_bios_key "
                         "win_Events ButtonHeldInit ButtonHeld font_PrintStr sprintf "
                         "Mini_DrawMapI DrawMiniMapCursor GetMousePos free db_PurgeObject "
                         "gr_CenterStrInRect font_StringWidth win_FillObjRect SetSimCursor").split():
                callbacks[name] = b.Callback(0, lambda *_: 0)
            callbacks["win_GetObjRect"] = b.Callback(0, lambda *_: 0, pop=4)
            callbacks["win_GetEvent"] = b.Callback(2, self.event, pop=4)
            callbacks["win_IsWinOpen"] = b.Callback(0, lambda vm, _: int(vm.reg("ax") & 0xff00 in self.order))
            callbacks["win_IsWinInFront"] = b.Callback(0, lambda vm, _: int(self.order[0] == vm.reg("ax")))
            callbacks["win_is_zoomed"] = b.Callback(0, lambda vm, _: int(self.zoomed))
            # One synthetic string per tutorial picture. The DOS routine still
            # owns the wait, opens the dialog, and redraws on close.
            callbacks["LoadStringAnt"] = b.Callback(0, lambda *_: (0, 0x9800))
            callbacks["font_FontHeight"] = b.Callback(0, lambda *_: 8)
            callbacks["font_CharWidth"] = b.Callback(0, lambda *_: 4)
            callbacks["win_WinAddr"] = b.Callback(0, lambda *_: (0, 0x9900))
            callbacks["PointInRect"] = b.Callback(0, lambda *_: 1)
            self.buttons = iter((1, 0))
            callbacks["myButton"] = b.Callback(0, lambda *_: next(self.buttons))
            callbacks["mySongIsDone"] = b.Callback(0, lambda *_: 1)
            self.window_model(callbacks)
            samples = iter((2, 3, 4))
            callbacks["TickCount"] = b.Callback(0, lambda *_: (next(samples, self.tick), 0))
            writes = [(address(k), v) for k, v in state.items()]
            writes.append((b.symbol_address("sine_quadrant_resource"), b.words(0, 0x9000)))
            for seg, count in messages.values():
                writes.append((seg * 16, struct.pack(f"<{count+1}I",
                               *(seg * 65536 + i for i in range(count)), 0)))
            writes.extend([(0x98000, b.words(8, 0x9800, 0, 0, 0)),
                           (self.timer, struct.pack("<ih", 1062, 270)),  # registration timeout
                           (address("clip_active_list_offset"), b.words(0, 0x9700)),
                           (0x97000, b.words(0, 0, 100, 100))])
            for seed in ("SeedSRand", "SeedRRand"):
                case = b.Case(seed, writes=writes, callbacks=callbacks, return_kind="void")
                self.run(case, original_entry=b.functions.get(seed), preserve=not writes)
                writes = []
            self.write(self.stamp, struct.pack("<i", 0x7fe20000))
            case = b.Case(f"main {choice}", callbacks=callbacks, return_kind="void",
                          registers={"bp": self.main_bp}, max_instructions=10000000, max_blocks=1500000)
            self.run(case, original_entry={"seg": self.main // 16, "off": 0x152}, preserve=True)
            for operation in operations:
                name, *params = operation.split()
                fn = b.functions.get(name)
                argv, registers, pop = [], {}, 0
                services = callbacks.copy()
                services.pop(name, None)
                self.birth = name == "YellowBirth"
                if name in ("YellowDialog", "YellowBirth", "SpiderDialog"):
                    services["win_DrawBitMap"] = b.Callback(0, lambda *_: 0)
                    if name == "YellowDialog":
                        argv = [9110, -1]
                    elif name == "YellowBirth":
                        argv = [2, 18, 20, 16, 0]
                if name == "SimColonies":
                    # A Full census with populated house patches and no reds.
                    # Run eviction, the forced pictures and DrawSimPayoff live.
                    self.set_word(address("YardCycle"), 32)
                    self.set_word(address("RpopT"), 0)
                    self.write(address("YMapPopR"), bytes(192))
                    self.write(address("YMapPopB"), bytes([1]) * 192)
                if name == "CountAnts":
                    # Previously counted red queen, now no live entries.
                    for letter in "ABR":
                        self.set_word(address("ListIndex" + letter), 0)
                    self.set_word(address("CastePopR") + 10, 1)
                    self.set_word(address("JustXfered"), 0)
                if name == "ui_prompt_save_discard_cancel":
                    def decision(vm, args):
                        vm.write(args[0] + args[1]*16 + 12, b.words(0x2103 + int(params[0])))
                        return 1
                    services["win_GetEvent"] = b.Callback(2, decision, pop=4)
                    services["win_PrintTextInRect"] = b.Callback(0, lambda *_: 0, pop=8)
                    for key in ("res_load_with_alloc_type", "db_ReleaseHandle"):
                        services[key] = b.Callback(0, lambda *_: 0)
                    argv = [choice & 1]
                if name == "ProcMenu":
                    self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 0, 0x21 + int(params[0]), 0))
                    argv = [0, 0x9200]
                if name == "ProcMapEvent":
                    self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 0, 0x116, 0))
                    argv = [0, 0x9200]
                if name == "ProcYardEvent":
                    mode = int(params[0])
                    obj = (8, 8, 9, 10)[mode]
                    self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 0, 0x1900 + obj, 0))
                    argv = [0, 0x9200]
                if name == "MapAreaEvent":
                    for key, value in (("multiplier", 128), ("mapXsize", 2), ("mapYsize", 2)):
                        self.cpu.mem_write(address(key), b.words(value))
                    self.cpu.mem_write(address("map_viewport_rect"), b.words(0, 0, 256, 128))
                    self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0x2000, 254, 126, 0x102, 0))
                    argv = [0, 0x9200]
                if name == "ProcHistoryEvent":
                    self.cpu.mem_write(0x92000, b.words(0, 0, 0, 0, 0, 0, 0x150e, 0))
                    argv = [0, 0x9200]
                if name == "YellowCommand":
                    argv = [0]
                if name == "CheatKeys":
                    if int(params[1]) == 0:
                        key = iter((1,))
                        services["kbd_poll_bios_key"] = b.Callback(
                            0, lambda *_: next(key, 0) if self.order[0] in (0x1a00, 0x1e00) else 0)
                        services["kbd_read_key_code"] = b.Callback(0, lambda *_: 13)
                    code = self.read(address("cheat_code_table") + int(params[0])*4, 4)
                    self.cpu.mem_write(address("cheat_key_prefix"), code[:3] + bytes(1))
                    self.cpu.mem_write(address("cheat_key_count"), b.words(3))
                    argv = [code[3] ^ 255]
                if name == "EndGameDialog":
                    services["win_Events"] = b.Callback(0, lambda *_: int(choice != 2))
                if name in ("win_Close", "win_lower_or_dismiss", "win_toggle_zoom"):
                    registers["ax"] = self.order[0]
                    # The shared resource record now represents the front
                    # window. win_Close cleared OPEN on the previous one.
                    self.set_word(0x9901c, self.word(0x9901c) | 0x200)
                if name in ("win_track_move", "win_track_resize", "win_dispatch_desktop_click"):
                    argv, pop = [0, 0x9200], 4
                    if name == "win_dispatch_desktop_click":
                        hits = iter([0] * (1 + self.order.index(0x100)) + [1])
                        services["PointInRect"] = b.Callback(0, lambda *_: next(hits))
                if name == "win_step_object_focus":
                    registers["ax"] = 1
                if fn["unit"] != "root":
                    self.loaded_units.clear()
                    self._load_overlay(fn["unit"])
                result_kind = "s16" if name == "ui_prompt_save_discard_cancel" else "void"
                case = b.Case(operation, args=argv, callbacks=services, return_kind=result_kind,
                              registers=registers, callee_pop=pop, max_instructions=10000000,
                              max_blocks=1500000)
                result = self.run(case, original_entry=fn, preserve=True)
                if result_kind == "s16":
                    assert self.observations[0][0].pop(0) == result["return"]
                try:
                    self.observe()
                except AssertionError as error:
                    raise AssertionError(f"after {operation}: {error}") from error
            if restart != -2:
                self.choice = restart
                self.loaded_units.clear()
                self._load_overlay("S15")
                case = b.Case(f"restart {restart}", args=[0], callbacks=callbacks, return_kind="s16",
                              max_instructions=10000000, max_blocks=1500000)
                result = self.run(case, original_entry=b.functions.get("NewGame"), preserve=True)
                assert result["return"] == restart
                self.observe()
            assert not self.observations
            for name, ranges in self.executed.items():
                c.blocks[name] = leaders(name)
                c.counts[name] += 1
                for pc, length in ranges:
                    c.hit[name].update(c.blocks[name].intersection(range(pc, pc + length)))

    views = ["win_track_move", "win_track_resize", "win_toggle_zoom", "win_toggle_zoom",
             "win_step_object_focus", "win_dispatch_desktop_click", "ProcMapEvent",
             "win_lower_or_dismiss", "DoTab", "DrawCastePopUp", "DoTab", "OpenMiniMapWin", "OpenModeWindow",
             "OpenCasteWindow", "OpenHistoryWindow", "ProcHistoryEvent", "OpenInfoWindow", "OpenInfoWindow",
             "win_Close", "OpenEditWindow", "OpenMapYard", "ScoreDialog", "ProcMenu 1", "ProcMenu 2",
             "ProcMenu 3", "ProcMenu 0", "ProcYardEvent 1", "ProcYardEvent 2", "ProcYardEvent 2",
             "ProcYardEvent 3", "ProcYardEvent 0", "YardToMap", "MapAreaEvent", "YellowCommand",
             "CheatKeys 3 0", "CheatKeys 4 270", "ui_prompt_save_discard_cancel 0",
             "ui_prompt_save_discard_cancel 1", "ui_prompt_save_discard_cancel 2",
             "CheatKeys 20 270", "CheatKeys 20 0", "win_Close", "OpenMapYard", "YardToMap", "EndGameDialog"]
    # Keep DOS dialog bodies, clocks and exposed-window redraws live.
    dialogs = ["YellowDialog", "YellowBirth", "SpiderDialog", "CountAnts"]
    for script in [
            (-1, 0, -2, []), (0, 10, 1, []), (1, 3, 0, views), (2, 3, -1, views),
            (3, 3, 2, views), (1, 1, -2, dialogs), (2, 2, 1, [], True),
            (2, 1, -2, ["ProcMenu 2", "SimColonies", "EndGameDialog"])]:
        vm = Desktop(types.SimpleNamespace(function=b.functions.get("main"),
                     vectors={b.exe.MANAGER_SEG * 16 + v.offset: v for v in b.exe.load().vectors}))
        vm.scenario(*script)
