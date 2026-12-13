"""Run after tools/check.py, from the repository root.

python -B tests/oracle/scene_compare.py build/check/core/libsimant_core.a

The native peer supplies NewGame/DoAntSim input snapshots. Both sides apply
the same directed edits. No blit, speech choice or S draw enters the peer.
Compare VGA expanded Life tiles, before clipping. Resolve composite cells
to world coords and flatten them in row order, preserving layer order.
"""
import collections
import itertools
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import types

from sim_compare import address, b, formats, function_name, leaders, messages, r, sine


def signed(x):
    return (x + 32768) % 65536 - 32768


def pointer(lo, hi):
    return 16 * hi + lo


def picture(layer, x, y, ident, dx=0, dy=0):
    return layer, x, y, dx, dy, "HCEGANT", 2, ident, 0


def text(layer, x, y, dx, dy, lo, hi):
    for (seg, count), ident in zip(messages.values(), (1010, 1210, 1220, 1230, 1240, 1250, 1260, 1020),
                                   strict=True):
        if hi == seg and lo < count:
            return layer, x, y, dx, dy, "SHARED", 4, ident, lo
    raise ValueError(f"unbound DOS text {hi:x}:{lo:x}")


class Video(b.Machine):
    def __init__(self, names):
        names = names.split()
        super().__init__(types.SimpleNamespace(
            function=b.functions.get(names[0]),
            vectors={b.exe.MANAGER_SEG * 16 + v.offset: v for v in b.exe.load().vectors}))
        self.blocks_by_name = {n: leaders(n) for n in names}
        self.ranges = set()
        self.calls = collections.Counter()
        self.functions = {address(n): n for n in names}
        self.ds = b.match.DGROUP_SEG * 16

    def _on_block(self, cpu, pc, size, userdata):
        # Pixel callbacks can number in the thousands. Record just their
        # arguments, without copying the entire modified cache at each blit.
        if pc in self.callback_addresses:
            name, cb = self.callback_addresses[pc]
            sp = self.reg("ss") * 16 + self.reg("sp") + 4
            args = struct.unpack(f"<{cb.stack_words}H", self.read(sp, 2 * cb.stack_words))
            result = cb.handler(*args)
            if isinstance(result, tuple):
                self.set_reg("ax", result[0])
                self.set_reg("dx", result[1])
            elif result is not None:
                self.set_reg("ax", result)
            self._return_far(cb.pop)
            return
        self.ranges.add((pc, size))
        if pc in self.functions:
            self.calls[self.functions[pc]] += 1
            if self.functions[pc] == "DoCalcTile":
                sp = self.reg("ss") * 16 + self.reg("sp")
                self.current = struct.unpack("<hh", self.read(sp + 4, 4))
        super()._on_block(cpu, pc, size, userdata)

    def report(self):
        executed = {pc + i for pc, size in self.ranges for i in range(size)}
        for name, starts in self.blocks_by_name.items():
            hit = starts & executed
            missed = " ".join(f"+{pc-address(name):04x}" for pc in sorted(starts - hit))
            print(f"{name} {self.calls[name]} calls, {len(hit)}/{len(starts)} blocks"
                  + (f", missed {missed}" if missed else ""))
            assert hit and self.calls[name], name

    def prepare(self, state):
        self._reset()
        for key, data in state.items():
            self.cpu.mem_write(address(key), data)
        self.cpu.mem_write(address("gfx_screen_width_pixels"), b.words(640))
        self.cpu.mem_write(address("map_viewport_rect"), b.words(0, 0, 512, 256))
        self.cpu.mem_write(address("editTileRect"), bytes(8))
        ticks = itertools.count(1000)
        self.cb = {}
        self.ignore("clip_Push clip_Pop clip_SetWin clip_Off clip_SubInclude WinPrintf "
                    "font_SetFont win_SetColorNum mem_Unlock mem_Free")
        self.cb["TickCount"] = b.Callback(0, lambda: (next(ticks), 0))
        self.cb["win_IsWinOpen"] = b.Callback(0, lambda: 1)
        self.cb["ConvColor"] = b.Callback(1, lambda index: index)
        self.events = []
        self.ribbons = []
        self.x, self.y = struct.unpack("<hh", state["MapPnt"])
        self.cols = self.word(address("edit_view_columns_tiles"))
        self.rows = self.word(address("edit_view_rows_tiles"))

    def ignore(self, keys):
        for name in keys.split():
            self.cb[name] = b.Callback(0, lambda: None)

    def hook(self, name, target, words=0, handler=lambda: None):
        target = function_name(target)
        entry = b.symbol(target)
        self.cpu.mem_write(address(name), b.words(entry["off"], entry["seg"]))
        self.cb[target] = b.Callback(words, handler)

    def call(self, name, *args, preserve=False):
        case = b.Case(name, args=list(args), callbacks=self.cb, return_kind="void",
                      max_instructions=3000000, max_blocks=500000)
        self.run(case, original_entry=b.functions.get(name), preserve=preserve)


class Edit(Video):
    def __init__(self):
        super().__init__("edit_render_viewport edit_redraw_changed_tile DoCalcTile "
                         "edit_draw_ground_tile edit_draw_life_and_ground_tile edit_compose_life_tile "
                         "edit_copy_ground_tile edit_prepare_life_tiles edit_map_tile_ems_for_plane "
                         "PreDrawSpider DrawSpider DrawLegs DrawPalps DrawCurBalloons DrawBalloons "
                         "LoadTiles edit_load_terrain_tiles")
        # Observe both selectors and the actual destination bank of each
        # resource copy. No image bytes are needed to resolve a later blit.
        self.banks, self.backgrounds = {}, {}
        self.cb = {}
        self.ignore("ems_save_handle_map ems_restore_handle_map mem_Unlock db_PurgeObject "
                    "gfx_planar_upload_tiles gfx_planar_upload_plane")
        self.cb["res_load_firm_object"] = b.Callback(2, self.terrain_load)
        self.cb["res_load_with_alloc_type"] = b.Callback(3, self.life_load)
        self.cb["mem_Size"] = b.Callback(0, lambda: (0x5000, 0))
        self.cb["mem_handle_above_ems_boundary"] = b.Callback(0, lambda: 0)
        self.cb["mem_Lock"] = b.Callback(0, lambda: (0, 0x8100))
        self.cb["ems_map_multiple_pages"] = b.Callback(4, self.pages)
        self.cb["_fmemcpy"] = b.Callback(5, self.stage)
        self.cpu.mem_write(self.ds + 0x19d0, b.words(1))
        self.cpu.mem_write(self.ds + 0x1a2e, b.words(-1))
        self.cpu.mem_write(address("displayType"), bytes([8]))
        self.cpu.mem_write(address("ems_page_frame_pointer"), b.words(0, 0x8400))
        self.call("LoadTiles")
        self.call("edit_load_terrain_tiles", 1, preserve=True)
        assert len(self.banks) == 6 and len(self.backgrounds) == 2

    def terrain_load(self, ident, kind):
        assert kind == 9
        self.backgrounds[self.word(address("TERRAINset"))] = ident
        self.cpu.mem_write(0x82000, b.words(0, 0x8300))
        return 0, 0x8200

    def life_load(self, ident, kind, alloc):
        assert kind == 9
        self.ident = ident
        return 0, 0x8200

    def stage(self, off, seg, src, data, size):
        assert seg == 0x8400 and size == 0x5000 and off % size == 0
        self.banks[self.page, off // size] = self.ident

    def draw(self, state):
        self.prepare(state)
        for seg, count in messages.values():
            self.cpu.mem_write(seg * 16, struct.pack(f"<{count+1}I", *(seg << 16 | i for i in range(count)), 0))
        self.cpu.mem_write(self.ds + 0x19d0, b.words(1))
        self.cpu.mem_write(address("ems_page_frame_pointer"), b.words(0, 0x8400))
        self.cpu.mem_write(address("edit_tile_renderer_kind"), b.words(1))
        self.cpu.mem_write(address("edit_cached_life_tiles"), b"\xff" * 2400)
        self.ignore("edit_set_viewport_clip GPutPic ems_save_handle_map ems_restore_handle_map "
                    "gfx_buffer_line_target")
        self.hook("gfx_scratch_to_buffer_hook", "DrawEdit")
        self.hook("gfx_buffer_intersection_hook", "DoMapUpdateDraw")
        self.hook("gfx_mask_to_buffer_hook", "SetSimCursor")
        self.hook("gfx_set_attributes_hook", "SetMapTitle", 1,
                  lambda c: self.cpu.mem_write(address("_foreColor"), b.words(c)))
        self.cb["ems_map_multiple_pages"] = b.Callback(4, self.pages)
        self.hook("gfx_put_cached_tile_hook", "DrawEditGraphs", 3, self.ground)
        self.cb["gfx_planar_read_tile_plane"] = b.Callback(2, lambda row, col: self.tile(col, row))
        self.cb["gfx_planar_draw_life_ems"] = b.Callback(6, self.life)
        self.cb["gfx_planar_compose_life_ems"] = b.Callback(4, self.tile)
        self.cb["anim_bitmap_to_buffer"] = b.Callback(5, self.body)
        self.cb["gfx_buffer_line"] = b.Callback(5, self.line)
        self.cb["ui_draw_centered_clipped_text"] = b.Callback(5, self.ribbon)
        self.cb["MakeBalloon"] = b.Callback(2, self.balloon)
        self.cpu.mem_write(0x95000, b.words(0, 0, 0, 0, 16, 16))
        self.cb["mem_Alloc"] = b.Callback(0, lambda: (2, 0))
        self.cb["mem_Lock"] = b.Callback(2, lambda lo, hi: (0, 0x9500 if lo == 1 else 0x9600))

        self.terrain = self.backgrounds[self.word(address("TERRAINset"))]
        self.tiles, self.overlays = {}, []
        self.call("edit_render_viewport")
        # At bottom right the viewport always flushes the spider buffer
        # (even if absent). For a complete rectangle, request that last
        # cell directly from the same invalidated original tile routine.
        last = self.cols - 1, self.rows - 1
        if last not in self.tiles:
            self.call("edit_redraw_changed_tile", *last, preserve=True)
        for y in range(self.rows):
            for x in range(self.cols):
                self.events.extend(self.tiles[x, y])
        # ui_draw_centered_clipped_text excludes its text from all later
        # draws. The logical list puts this overlay on top instead.
        return self.events + self.overlays + self.ribbons

    def pages(self, handle, count, off, seg):
        self.page = self.read(pointer(off, seg), count * 4)

    def save(self, ground, life=None):
        x, y = self.current
        at = self.x + x, self.y + y, 0, 0, "HCEGANT", 9
        draws = [(0, *at, self.terrain, ground)]
        if life is not None:
            draws.append((1, *at, self.banks[self.page, life // 128], life % 128))
        if self.current in self.tiles:
            assert self.tiles[self.current] == draws, self.current
        self.tiles[self.current] = draws

    def ground(self, x, y, offset):
        assert (x, y) == tuple(n * 16 for n in self.current)
        self.save(signed(offset) // 32 + 768)

    def life(self, x, y, *args):
        assert (x, y) == tuple(n * 16 for n in self.current)
        self.tile(*args)

    def tile(self, col, row, off=None, seg=None):
        if off is not None:
            assert seg == 0x8400 and off % 160 == 0
        self.save(row * 64 + signed(col) // 128 + 128, None if off is None else off // 160)

    def body(self, x, y, lo, hi, ident):
        self.anchor = (self.word(address("SpidX")) // 16, self.word(address("SpidY")) // 16)
        self.overlays.append(picture(2, *self.anchor, ident, x - 48, y - 48))

    def line(self, x, y, u, v, colour):
        self.overlays.append((3, *self.anchor, x - 48, y - 48, u - 48, v - 48, colour))

    def ribbon(self, lo, hi, a, b, top):
        self.ribbons.append(text(6, self.x + self.cols // 2, self.y, self.cols % 2 * 8, top, lo, hi))

    def balloon(self, lo, hi):
        x, y = struct.unpack("<hh", self.read(address("CurBalloonPnts"), 4))
        self.overlays.append(text(5, x // 16, y // 16, x % 16, y % 16, lo, hi))
        return 1, 0


class Map(Video):
    def __init__(self):
        super().__init__("map_render_immediate map_generate_surface_colours map_generate_nest_colours "
                         "map_expand_scent_colours DrawMapSpider DrawMapFoot DrawMapCursor")

    def draw(self, state):
        self.prepare(state)
        self.ignore("win_MapChanged")
        self.cpu.mem_write(self.ds + 0x2992, b.words(-1))  # force uncached terrain
        self.cpu.mem_write(address("mapForce"), b.words(1))
        self.cpu.mem_write(address("lastMapMapBuf"), b.words(0, 0x8200))
        for key in ("mapXsize", "mapYsize"):
            self.cpu.mem_write(address(key), b.words(4))
        segments = iter((0x8100, 0x8400))
        self.cb["mem_Alloc"] = b.Callback(0, lambda: (0, next(segments)))
        self.cb["mem_Lock"] = b.Callback(2, lambda lo, hi: (lo, hi))
        self.hook("gfx_fill_rect_hook", "DrawEdit")
        self.hook("gfx_put_picture_hook", "DoMapUpdateDraw", 6, self.scanline)
        self.cb["map_dispatch_scaled_bitmap"] = b.Callback(5, self.convert)
        self.cb["win_DrawBitMap"] = b.Callback(0, self.icon)
        self.cb["GRectInvOutline"] = b.Callback(3, self.outline)
        self.cb["ui_draw_centered_clipped_text"] = b.Callback(5, self.ribbon)
        self.call("map_render_immediate")
        return self.events + self.ribbons

    def ribbon(self, lo, hi, a, b, top):
        x, y, right, _ = struct.unpack("<4h", self.read(pointer(a, b), 8))
        margin = self.word(address("just"))
        self.ribbons.append(text(6, ((right - x) // 2 - margin) // 4, (top - y) // 4, 0, 0, lo, hi))

    def convert(self, off, seg, dst, ds, y):
        self.source = pointer(off, seg)

    def scanline(self, x, y, lo, hi, width, height):
        assert height == 4 and width in (256, 512)
        self.margin = x
        for col, colour in enumerate(self.read(self.source, width // 4)):
            self.events.append((0, col, y // 4, 0, 0, colour))

    def icon(self):
        x, y, ident = (signed(self.reg(k)) for k in ("ax", "dx", "bx"))
        shift = 3 if 1100 <= ident <= 1107 else 0
        assert (x + shift) % 4 == (y + shift) % 4 == 0
        self.events.append(picture(2, (x + shift) // 4, (y + shift) // 4, ident, -4 * shift, -4 * shift))
        return 1

    def outline(self, lo, hi, width):
        x, y, right, bottom = struct.unpack("<hhhh", self.read(pointer(lo, hi), 8))
        assert width == 2
        assert not any(v % 4 for v in (x - self.margin, y, right - x, bottom - y))
        self.events.append((4, (x - self.margin) // 4, y // 4, 0, 0, (right - x) // 4, (bottom - y) // 4))


class Yard(Video):
    def __init__(self):
        super().__init__("win_DrawYardWindow SetYardMode Draw_SimYard DrawDog DrawSwarm DrawSimKid "
                         "DrawMower DrawRain DrawSimCat DrawSimBird DrawSimColonies DrawColonyBars "
                         "DrawYardCursor InvertPatch DrawForSale win_YardClosed hanim_AddAnimObject "
                         "DrawAnimYardMessage yard_update_message PlaceQueenInYard")
        records = formats.database((r / "assets/HCEGANT.NDX").read_bytes(),
                                   (r / "assets/HCEGANT.DAT").read_bytes())
        records = {(a.kind, a.id): a.payload for a in records}
        self.objects = formats.window(records[0, 25])["objects"]
        self.sizes = {i: data[8:12] for (kind, i), data in records.items() if kind == 2}
        for ident in range(7020, 7023):
            data = records[2, ident]
            raw = formats.lzss(data[4:], int.from_bytes(data[2:4], "little"))
            self.sizes[ident] = raw[8:12]

    def draw(self, state, hover=False):
        self.prepare(state)
        self.ignore("win_LockWin win_UnlockWin win_MakeObjVisible win_MakeObjInvisible "
                    "win_MakeObjSelected SetMapTitle win_ObjFormatPrint myBeginSound")
        self.cpu.mem_write(self.ds + 0x2a54, b.words(-1))
        self.cpu.mem_write(address("yardAnimHandle"), bytes(4))
        self.cpu.mem_write(address("BoyMsgs"), b.words(0, 0x9800))
        self.cpu.mem_write(0x98000, struct.pack("<23I", *range(23)))
        # Empty animation set, preallocated for all possible objects.
        # Let DOS insert objects by priority using decoded frame dimensions.
        self.cpu.mem_write(0x81000, b.words(0, 0, 0x8200, 64, 0))
        self.cb["hanim_MakeAnimSet"] = b.Callback(0, lambda: (0, 0x8100))
        self.cb["mem_Lock"] = b.Callback(2, lambda lo, hi: (lo, hi))
        self.cb["mem_Alloc"] = b.Callback(0, lambda: (0, 0x8500))
        self.cb["hanim_RenderAnimSet"] = b.Callback(2, self.render)
        self.cb["MakeBalloon"] = b.Callback(2, self.balloon)
        self.cb["win_SetObjBitmap"] = b.Callback(0, self.bitmap)
        self.cb["win_DrawObjectNum"] = b.Callback(0, self.obj)
        self.cb["win_GetObjRect"] = b.Callback(2, self.rect, pop=4)
        self.cb["win_DrawBitMap"] = b.Callback(0, self.strip)
        self.cb["gr_BitMapSize"] = b.Callback(3, self.size)
        self.cb["TrapFill"] = b.Callback(4, self.patch)
        self.cb["GRectFill"] = b.Callback(3, self.bar)
        self.cb["ui_draw_centered_clipped_text"] = b.Callback(5, self.ribbon)
        self.cb["font_make_display_bitmap"] = b.Callback(2, self.message)
        self.call("SetYardMode", self.word(address("YardMode")))
        if hover:
            # One mouse iteration, then loss of focus. YMapPnt provides
            # the directed input patch, it is not a permanent cursor.
            x, y = struct.unpack("<hh", state["YMapPnt"])
            pos = b.words(169 + 28*x - 10*y, 67 + 10*y)
            front = iter((1, 0))
            self.ignore("EditMessage")
            self.cb["win_GetEvent"] = b.Callback(0, lambda: 0, pop=4)
            self.cb["win_IsWinInFront"] = b.Callback(0, lambda: next(front))
            self.cb["GetMousePos"] = b.Callback(2, lambda a, b: self.cpu.mem_write(pointer(a, b), pos))
            self.call("PlaceQueenInYard", preserve=True)
        return [(*event, 0) if event[0] in (0, 4, 7, 8) else event for event in self.events]

    def ribbon(self, lo, hi, a, b, top):
        x, _, right, _ = struct.unpack("<4h", self.read(pointer(a, b), 8))
        # The second draw is the one still visible after OBJ_YARD_MESSAGE.
        self.ribbons = [(*text(6, (x + right) // 2, top, 0, 0, lo, hi), 0)]

    def message(self, lo, hi):
        self.cpu.mem_write(address("out_buffer"), b.words(16))
        self.token = lo, hi
        return 2, 0

    def bounds(self, i):
        x, y = self.objects[2]["bounds"][:2]
        return tuple(v - d for v, d in zip(self.objects[i]["bounds"], (x+1, y, x+1, y)))

    def bitmap(self):
        assert self.reg("ax") == 0x1903
        self.background = self.reg("dx")

    def obj(self):
        i = self.reg("ax") & 255
        if i in (3, 15):
            ident = self.background if i == 3 else int.from_bytes(self.objects[i]["payload"], "little")
            self.events.append(picture(0, *self.bounds(i)[:2], ident))
        else:
            assert i in (20, 21)

    def rect(self, lo, hi):
        self.cpu.mem_write(pointer(lo, hi), b.words(*self.bounds(self.reg("ax") & 255)))

    def strip(self):
        self.events.append(picture(0, signed(self.reg("ax")), self.reg("dx"), self.reg("bx")))
        return 1

    def size(self, lo, hi, ident):
        data = b.words(16, 16) if ident in (30000, 30001) else self.sizes[ident]
        self.cpu.mem_write(pointer(lo, hi), data)

    def balloon(self, index, seg):
        assert not seg
        self.index = index
        return 1, 0

    def render(self, lo, hi):
        # src/graphics/anim.c AnimSet and AnimObj, in composition order.
        count, off, seg = struct.unpack("<3H", self.read(pointer(lo, hi), 6))
        for i in range(count):
            entry = pointer(off, seg) + 46 * i
            x, y = struct.unpack("<hh", self.read(entry + 22, 4))
            z, ident = struct.unpack("<hh", self.read(entry + 38, 4))
            if ident == 30000:
                self.events.append((5, x, y + 16, 0, 0, "SHARED", 4, 1200, self.index, z))
            elif ident == 30001:
                self.events.append((*text(6, x + 8, y, 0, 0, *self.token), z))
            else:
                layer = {7005: 9, 7006: 10, 7007: 10}.get(ident, 2)
                self.events.append((*picture(layer, x, y, ident), z))

    def patch(self, lo, hi, a, b):
        pts = struct.unpack("<8h", self.read(pointer(lo, hi), 16))
        y = (pts[1] - 67) // 10
        x = (pts[0] - 169 + y * 10) // 28
        origin = (169, 67, 193, 67, 186, 74, 162, 74)
        assert pts == tuple(k + d for k, d in zip(origin, (x * 28 - y * 10, y * 10) * 4))
        if a == 65535:
            self.events.extend(self.ribbons)
            self.ribbons.clear()
        self.events.append((4 if a == 65535 else 7, x, y, 0, 0, signed(a), signed(b)))

    def bar(self, lo, hi, colour):
        left, top, right, bottom = struct.unpack("<4h", self.read(pointer(lo, hi), 8))
        y = (bottom - 71) // 10
        base = 168 if colour == 15 else 180
        x = (left + 10 * y - base) // 28
        dx = left - (169 + x * 28 - y * 10)
        dy = bottom - (67 + y * 10)
        self.events.append((8, x, y, dx, dy, right - left, bottom - top, colour))


class Compare:
    def __init__(self, process):
        self.process = process
        self.schema = {}
        self.count = collections.Counter()
        self.entries = collections.Counter()
        while (line := self.line()) != "-":
            name, code, count = line.split()
            fmt = "<" + "bBhHiI"[int(code)]
            self.schema[name] = fmt, struct.calcsize(fmt) * int(count)
        self.send(" ".join(map(str, [*(n for _, n in messages.values()), *sine])))
        self.views = {"edit": Edit(), "map": Map(), "yard": Yard()}
        self.pictures = {a.id for a in formats.database((r / "assets/HCEGANT.NDX").read_bytes(),
                                                       (r / "assets/HCEGANT.DAT").read_bytes())
                         if a.kind == 2}

    def send(self, command):
        self.process.stdin.write(command + "\n")
        self.process.stdin.flush()

    def line(self):
        line = self.process.stdout.readline()
        if not line:
            raise RuntimeError("native driver exited")
        return line.strip()

    def world(self, game_type=1, steps=0, source="world"):
        self.send(f"{source} {game_type} {steps}")
        data = bytes.fromhex(self.line())
        self.base = {}
        i = 0
        for name, (_, size) in self.schema.items():
            self.base[name] = data[i:i+size]
            i += size
        assert i == len(data)

    def check(self, view, hover=False, **changes):
        vm = self.views[view]
        state = self.base.copy()
        inputs = ["hover" if hover else view]
        for name, value in changes.items():
            fmt, size = self.schema[name]
            buf = bytearray(state[name])
            for i, v in (value.items() if isinstance(value, dict) else [(0, value)]):
                struct.pack_into(fmt, buf, i * struct.calcsize(fmt), v)
                inputs.append(f"{name} {i} {v}")
            state[name] = bytes(buf)
        self.send(" ".join(inputs))
        actual = []
        while not (line := self.line()).startswith("- "):
            actual.append(line)
        expected = vm.draw(state, hover=True) if hover else vm.draw(state)
        for i, (dos, native) in enumerate(itertools.zip_longest(expected, actual)):
            if dos is None or " ".join(map(str, dos)) != native:
                raise AssertionError(f"{view} #{self.count[view]} draw {i}, DOS {dos}, native {native}")
        assert vm.word(address("simulation_lfsr_state")) == int(line[2:]), "redraw S state"
        self.count[view] += 1
        self.entries[view] += len(actual)


def edit_cases(c):
    # Every Life byte and ground byte, including both queen segments, all
    # directions, cargo, fight phases and neutral slots. The 16x16 matrix
    # is transposed into the x-major simulation grids.
    matrix = {x * 64 + y: 16 * y + x for x in range(16) for y in range(16)}
    for plane, suffix in enumerate("AABR"):
        c.check("edit", MapPlane=plane, MapPnt={0: 0, 1: 0},
                edit_view_columns_tiles=16, edit_view_rows_tiles=16, MeType=96, MeDir=4,
                SpidOn=0, TERRAINset=plane % 2, **{"Life" + suffix: matrix, "Map" + suffix: matrix})
        if not plane:
            continue
        for slot in range(128):
            caste, low = slot & ~7, slot & 7
            c.check("edit", MapPlane=plane, MapPnt={0: 8, 1: 8},
                    edit_view_columns_tiles=2, edit_view_rows_tiles=1, SpidOn=0,
                    MeType=caste, MeDir=low if caste else low ^ 7, MeEgg=low ^ 7 if caste else low,
                    **{"Life" + suffix: {520: 255, 584: 254 if caste == 96 else 0}})

    for layer, key in enumerate(("PherMapA", "PherMapBN", "PherMapBT", "PherMapRN", "PherMapRT")):
        for start in (0, 128):
            c.check("edit", MapPlane=1, MapPnt={0: 0, 1: 0}, ELayerMode=layer, SpidOn=0,
                    edit_view_columns_tiles=32, edit_view_rows_tiles=16,
                    **{key: {x * 32 + y: start + 16 * y + x for x in range(16) for y in range(8)}})

    # All orientations, paired gait phases and both palp colour paths.
    # Include both high bits on S inputs to reach all four palp variants.
    spider = dict(MapPlane=1, MapPnt={0: 6, 1: 6}, SpidOn=1, SpidX=168, SpidY=171,
                  edit_view_columns_tiles=9, edit_view_rows_tiles=9,
                  LifeA={650: 255, 651: 254, 652: 244}, MeType=96)
    for d, phase in itertools.product(range(8), repeat=2):
        seed = (1 + phase * 917) | (0x8000 if phase >= 6 else 0)
        c.check("edit", **spider, SpidDir=d, Scycle=phase, MeMode=phase & 1,
                SMode=phase % 3, MeSMode=phase, simulation_lfsr_state=seed)
    for phase in range(4):
        c.check("edit", **spider, SMode=5, Scycle=phase)
    for x, y in ((95, 160), (241, 161), (160, 95), (160, 241), (96, 96), (240, 240)):
        c.check("edit", **(spider | dict(SpidX=x, SpidY=y)))
    c.check("edit", **(spider | dict(MapPnt={0: 6, 1: 55}, SpidY=1023)))

    c.check("edit", **spider, SillySoundsOptionStorage=1, SMode=2, LastSMode=2,
            GamePaused=1, WantSpiderBalloon=1, spider_message_variant=1)
    c.check("edit", **spider, SillySoundsOptionStorage=1, SMode=3, LastSMode=2, GamePaused=0)
    for tool, i in [(-1, 2), (10, 3), (11, 17)]:
        c.check("edit", **spider, CurGameTool=tool, GamePaused=1, editMessage=0x93000000 + i,
                editMessageRemoveTime=1000)
    c.check("edit", **spider, editMessage=0x93700005, editMessageRemoveTime=999)
    for channel in ("BFight", "RFight", "Egg", "Queen", "Rest"):
        target = "Fight" if channel.endswith("Fight") else channel
        c.check("edit", **spider, SillySoundsOptionStorage=1, GamePaused=1,
                **{target + "BalloonCnt": 1, "Cur" + target + "Pnt": {0: 9, 1: 10},
                   "Cur" + target + "Plane": 1, "Want" + channel + "Balloon": 1})
    targets = {}
    for channel in ("Fight", "Egg", "Queen", "Rest"):
        targets["Last" + channel + "Pnt"] = {0: 10, 1: 11}
        targets["Last" + channel + "Plane"] = 1
    for seed in range(1, 13):
        c.check("edit", **spider, **targets, SillySoundsOptionStorage=1, GamePaused=0,
                SMode=1, LastSMode=1, simulation_lfsr_state=seed * 1789)


def map_cases(c):
    for plane, suffix in enumerate("ABR", 1):
        for terrain in range(2 if plane == 1 else 1):
            extent = (208 if terrain else 144) if plane == 1 else 160
            c.check("map", MapMode=plane, MapPlane=plane, TERRAINset=terrain,
                    **{"Life" + suffix: {**dict.fromkeys(range(256), 0),
                                         **{i+256: i for i in range(256)}},
                       "Map" + suffix: {i: i for i in range(extent)}})
    for mode, name in enumerate(("PherMapBN", "PherMapBT", "PherMapRN", "PherMapRT", "PherMapA"), 4):
        c.check("map", MapMode=mode, MapPlane=1, **{name: {i: i for i in range(256)}})
    for d in range(8):
        c.check("map", MapMode=1, MapPlane=1, FootHere=1, FootX=9, FootY=4, MowX=3, MowY=6,
                BoyHere=d % 5, BoyDir=d % 4, SpidOn=1, SpidDir=d, SpidX=168, SpidY=d * 144)
    c.check("map", MapMode=1, MapPlane=1, FootHere=1, SpidOn=1, **{"src/ui/map_window.c::g_2994": 1})


def yard_cases(c):
    # Enumerate shipped frames, including adjacent-table anchor reads.
    for name, base, end in (("Boy", 8000, 8300), ("Dog", 8500, 8700),
                            ("Cat", 1300, 1330), ("Bird", 1250, 1260)):
        for frame in sorted(i - base for i in c.pictures if base <= i < end):
            c.check("yard", YardMode=1, MapMode=0, BoyHere=3, CatOn=1, BirdOn=1,
                    **{name + "Frame": frame})
    # DrawSimKid uses the unadjusted anchor for frames >= 200, including
    # KidF20 and KidF21 in the high bank, beyond the dog and mower pictures.
    for frame in sorted(i - 8000 for i in c.pictures if 8900 <= i < 8906):
        c.check("yard", YardMode=0, MapMode=0, BoyHere=1, BoyFrame=frame)
    c.check("yard", YardMode=0, MapMode=0, BoyHere=4, BoyFrame=109, RainOn=1, GamePaused=1,
            CatOn=1, ForSaleState=1, BirdOn=1, BoyMessOn=1, BoyMsgOffset=3,
            QueenStorageB=17, SwarmCntB=20, QueenStorageR=5, SwarmCntR=12,
            SwarmXB={0: 200}, SwarmYR={0: 45})
    c.check("yard", YardMode=1, MapMode=1, RainOn=1, GamePaused=0, BoyMessOn=1, BoyMsgCnt=0)
    for mode in (2, 3):
        c.check("yard", YardMode=mode, MapMode=0, YMapPnt={0: 7, 1: 2},
                YMapPopB={i: i if i % 4 else 0 for i in range(192)},
                YMapPopR={i: 255 - i if i % 3 else 0 for i in range(32)},
                red_yard_population_tail={i: 223 - i if (i + 32) % 3 else 0 for i in range(160)})
    for x in (2, 3, 6, 9, 10):
        c.check("yard", hover=True, YardMode=1, MapMode=0, CurYardPnt={0: 6, 1: 8},
                YMapPnt={0: x, 1: 8}, QueenStorageB=1)


def ribbons(c):
    token = (messages["AdviceStrs"][0] << 16 | 5) - 2**32
    for deadline in (999, 2000):
        for mode in range(4):
            c.check("yard", YardMode=mode, MapMode=0, mapMessage=token, mapMessageRemoveTime=deadline)
        for mode in range(1, 4):
            c.check("map", MapMode=mode, MapPlane=mode, mapMessage=token, mapMessageRemoveTime=deadline)


def cases(c):
    for kind, steps in [(0, 0), (1, 0), (2, 0), (3, 0), (1, 10), (1, 64)]:
        c.world(kind, steps)
        assert int.from_bytes(c.base["GameTime"], "little") == steps
        c.check("edit")  # untouched player camera from NewGame
        for plane in range(1, 4):
            c.check("edit", MapPlane=plane, MapPnt={0: 8, 1: 7})
            c.check("map", MapPlane=plane, MapMode=plane)
        for mode in range(4):
            c.check("yard", YardMode=mode, MapMode=0)
    c.world(source="house")
    assert c.base["TERRAINset"] == b.words(1)
    for plane in range(1, 4):
        c.check("edit", MapPlane=plane, MapPnt={0: 10, 1: 10})
        c.check("map", MapPlane=plane, MapMode=plane)
    c.world()
    edit_cases(c)
    map_cases(c)
    yard_cases(c)
    ribbons(c)
    for n, vm in c.views.items():
        print(f"{n}: {c.count[n]} cases, {c.entries[n]} draws")
        vm.report()


def compare(exe, suite=cases):
    with subprocess.Popen([Path(exe).resolve()], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True) as process:
        try:
            suite(Compare(process))
        finally:
            process.stdin.close()
        if process.wait():
            raise RuntimeError("native driver failed")


def mutation(c):
    c.world()
    c.check("map", MapMode=1, MapPlane=1, TERRAINset=0, MapA=0, LifeA=0)


if __name__ == "__main__":
    library = Path(sys.argv[1])
    with tempfile.TemporaryDirectory(dir=library.parent) as tmp:
        exe = Path(tmp) / "scene_compare.exe"
        build = ["g++", "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror",
                 "-Icore/include", "-Ireference/include", "-Ireference/src", Path(__file__).with_suffix(".cpp")]
        subprocess.run([*build, Path(library).parent.parent / "reference/libsimant_reference.a", library, "-o", exe], check=True)
        compare(exe)
        compare(exe, mutation)
        # Replace just CTab[0] in a private object linked ahead of the archive.
        original = Path("reference/src/scene_map.cpp").read_text()
        entry = original.index("11,", original.index("auto CTab ="))
        mutant = Path(tmp) / "mutation.cpp"
        mutant.write_text(original[:entry] + "12" + original[entry+2:])
        subprocess.run([*build, mutant, Path(library).parent.parent / "reference/libsimant_reference.a", library, "-o", exe], check=True)
        try:
            compare(exe, mutation)
        except AssertionError as error:
            if not str(error).startswith("map #0 draw 0,"):
                raise
            print("CTab[0] mutation detected:", error)
        else:
            raise AssertionError("undetected CTab mutation")
