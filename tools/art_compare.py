"""Compare specimens from art_catalogue using the same rows as the resource library."""
from art_mapping import reference, vga_slots
from collections import defaultdict

from PIL import Image, ImageDraw, ImageFont, ImageOps

sources = dict(D=("HCEGANT", 2), W=("WINGANT", 2), S=("SHARED", 2),
               A=("WIN-SHARED", 2), C=("HCEGANT", 8), U=("WIN-SHARED", 8),
               T=("HCEGANT", 9), L=("WINGANT", 9), H=("SIMANT.HLP", 6),
               R=("SIMANTW", 1), I=("SIMANTW", 3), F=("FONT", 11),
               B=("BIOS", 11), G=("FONTRES", 8), M=("MWINNT", 2),
               V=("HCEGANT", 15), J=("WIN16", 15))


def compare(out, index, records, mapping):
    folder = out / "compare"
    folder.mkdir(exist_ok=True)
    for old in folder.glob("pair-*.png"):
        old.unlink()
    files = {(e["database"], e["kind"], e["id"], e.get("variant", "")): out / e["file"]
             for e in index if e["file"]}
    rects, cards = {}, defaultdict(list)
    for line in records:
        if line.startswith(("rect ", "card ")):
            kind, side, n, j, *values = line.split()
            if kind == "rect":
                rects[side, int(n), int(j)] = tuple(map(int, values))
            else:
                cards[side, int(n)].append((int(j), *map(int, values)))

    def load(db, kind, n, variant=""):
        with Image.open(files[db, kind, n, variant]) as image:
            return image.convert("RGBA")

    vga = list(load("HCEGANT", 15, 0).getdata())
    win16 = list(load("WIN16", 15, 0).getdata())
    conversion = {ink: vga[slot] for ink, slot in zip(win16, vga_slots)}

    # The shell icon I8 carries one private magenta in addition to the system inks.
    # This is a preview only. The app keeps the original shell palette.
    conversion[191, 0, 191, 255] = vga[4]

    def recolour(pic):
        result = pic.copy()
        result.putdata([conversion[p] if p[3] else p for p in pic.getdata()])
        return result

    def page(side, n, remap):
        pic = Image.new("RGBA", (320, 201), "white")
        for j, x, y in cards[side, n]:
            db = ("D" if side == "D" else "W") if j >= 21004 else ("S" if side == "D" else "A")
            if side == "D" and (*sources[db], j, "") not in files:
                # Missing DOS pictures are itemised by cards() in records.log.
                continue
            piece = load(*sources[db], j)
            pic.alpha_composite(recolour(piece) if remap else piece, (x, y))
        return pic

    def specimen(ref, remap=False):
        code, number, win, obj, stamp, inv = reference.fullmatch(ref).groups()
        pic = load(*sources[code], int(number))
        if win:
            window = int(win)
            base = {0: 3, 1: 4, 18: 2, 19: 2, 21: 2, 25: 4}.get(window, 1)
            x, y, _, _ = rects[code, window, base]
            a, b, c, d = rects[code, window, int(obj)]
            box = (a-x, b-y, c-x, d-y)
            if min(box) < 0 or box[2] > pic.width or box[3] > pic.height:
                raise ValueError(f"{ref} outside picture {box} {pic.size}")
            pic = pic.crop(box)
        if stamp:
            tool = load(*sources["D"], int(stamp))
            pic.alpha_composite(tool, ((pic.width-tool.width)//2, (pic.height-tool.height)//2))
        if remap and ref == "M17014":
            # Lesson 11 uses surface Map symbols over the original lettering.
            for y in range(pic.height):
                for x in range(pic.width):
                    if 1 <= x <= 4 and 7 <= y <= 10:
                        pic.putpixel((x, y), vga[1])
                    elif pic.getpixel((x, y))[0]:
                        pic.putpixel((x, y), vga[11])
                    elif x >= 110:
                        pic.putpixel((x, y), vga[9])
        elif remap:
            pic = recolour(pic)
        if inv:
            if code == "D" and inv == "!":
                inverse = dict(zip(vga, reversed(vga)))
                pic.putdata([inverse[p] for p in pic.getdata()])
            else:
                pic = ImageOps.invert(pic.convert("RGB")).convert("RGBA")
        return pic

    font = ImageFont.truetype("consola.ttf", 12)
    heading = ImageFont.truetype("segoeuib.ttf", 14)
    width, limit = 2190, 1490
    count = 0

    def save():
        nonlocal count
        count += 1
        canvas.crop((0, 0, width, top+height+6)).save(folder / f"pair-{count:02}.png")

    def start():
        sheet = Image.new("RGB", (width, limit), "#edf1f4")
        d = ImageDraw.Draw(sheet)
        d.rectangle((0, 0, width, 25), fill="#1e3343")
        d.text((8, 3), f"{count+1:02}    DOS   |   Windows   |   Windows/VGA       Green line = chosen artwork     /     ! inverted     /     ~ RGB highlight     /     -- absent     /     states in reading order", fill="white", font=heading)
        return sheet, 4, 30, 0

    canvas, left, top, height = start()

    def add(name, sides, scale=None, choice=None):
        nonlocal canvas, left, top, height
        if len(sides) == 2:
            sides.append([(ref, recolour(pic)) for ref, pic in sides[1]])
        size = max(max(pic.size) for items in sides for _, pic in items)
        scale = scale or (3 if size <= 42 else 2 if size <= 120 else 1)
        widths = []
        stacks = []
        for items in sides:
            block = []
            for label, pic in items:
                text = f"{label} {pic.width}x{pic.height}"
                w = max(int(font.getlength(text))+8, pic.width*scale+6)
                block.append((text, pic, w))
            if not block:
                block = [("--", None, 45)]
            vertical = sum(w for _, _, w in block) > 708
            widths.append(max(w for _, _, w in block) if vertical else sum(w for _, _, w in block))
            stacks.append((vertical, block))
        w = max(sum(widths)+7, int(heading.getlength(name))+60)
        h = max((sum if v else max)((p.height*scale if p else 0)+21 for _, p, _ in block)
                for v, block in stacks)+23
        if w+10 > width or h+40 > limit:
            raise ValueError((name, w, h))
        if left+w+4 > width:
            left, top, height = 4, top+height+5, 0
        if top+max(h, height)+4 > limit:
            save()
            canvas, left, top, height = start()
        d = ImageDraw.Draw(canvas)
        d.rectangle((left, top, left+w, top+h), fill="white")
        d.text((left+4, top), f"{name}   {scale}x", font=heading, fill="#192c40")
        x = left
        for side, (v, block) in enumerate(stacks):
            if side == choice:
                d.rectangle((x, top+18, x+widths[side]-1, top+20), fill="#00854a")
            y = top+21
            for label, p, cell in block:
                cw = widths[side] if v else cell
                ch = (p.height*scale if p else 0)+21 if v else h-21
                d.rectangle((x, y, x+cw-1, y+ch-1), fill=("#e6dfd3", "#d0dce5", "#cce5d8")[side])
                if p:
                    image = p.resize((scale*p.width, scale*p.height), Image.Resampling.NEAREST)
                    canvas.paste(image, (x+(cw-image.width)//2, y+(ch-image.height-17)//2), image)
                d.text((x+3, y+ch-16), label, font=font, fill="#16293a")
                if v:
                    y += ch
                else:
                    x += cw
            x = left+sum(widths[:side+1])+3*(side+1)
        left += w+5
        height = max(height, h)

    def classify(a, b, c):
        if not a or not b:
            return "unpaired"
        if a.size != b.size:
            return "size"
        if a.tobytes() == c.tobytes():
            return "exact"
        pairs = set(zip(a.getdata(), b.getdata()))
        if not any(x[3] != y[3] for x, y in pairs):
            if len({y for x, y in pairs}) == len(pairs):
                return "local LUT"
            if len({x for x, y in pairs}) == len(pairs):
                return "merged inks"
        return "different"

    report = ["identity\tDOS\tWindows\tcomparison\tchoice"]
    for name, dos, win, _, policy in mapping:
        if name == "palette.world":
            save()
            canvas, left, top, height = start()
        sides = []
        for col, side in enumerate((dos, win, win)):
            items = []
            for word in side:
                ref, dimensions = word.split(":")
                if ref[0] in "KP":
                    pic = page("D" if ref[0] == "K" else "W", int(ref[1:]), col == 2)
                else:
                    pic = specimen(ref, col == 2)
                if "*" not in dimensions and dimensions.split("@")[0] != "%dx%d" % pic.size:
                    raise ValueError(f"{name}: {word} disagrees with {pic.size}")
                items.append((ref, pic))
            sides.append(items)
        labels = []
        for j in range(max(map(len, sides))):
            (dr, a), (wr, b), (_, c) = [items[j] if j < len(items) else ("-", None) for items in sides]
            verdict = classify(a, b, c)
            report.append("\t".join((name, dr, wr, verdict, policy)))
            if verdict not in labels:
                labels.append(verdict)
        choice = {"dos": 0, "native": 1, "vga": 2}[policy]
        add(f"{name}   [{('DOS', 'Windows', 'Windows/VGA')[choice]}]   {', '.join(labels)}", sides,
            24 if name == "palette.world" else None, choice)
    (folder / "pixels.tsv").write_text("\n".join(report) + "\n", encoding="utf8")
    add("cursor.inspect / destination invert", [[], [("R1 xor", load("SIMANTW", 1, 1, "xor"))]])
    save()
    canvas, left, top, height = start()
    for n, other in [(7003,7003), (7500,None), (14000,14000), (15000,15000), (17014,None), (28002,28000)]:
        add("Windows monochrome", [[(f"D{other}", specimen(f"D{other}"))] if other else [],
                                   [(f"M{n}", specimen(f"M{n}"))]])
    for n in range(100,114):
        add("Window furniture", [[(f"D{n}", specimen(f"D{n}"))], []])
    for n in range(2, 4):
        add("Unused SHARED font", [[(f"S11/{n}", load("SHARED", 11, n))], []])
    for n in (20, 21):
        add("Fixed face", [[(f"B{21-n}", specimen(f"B{21-n}"))],
                           [(f"M9/{n}", load("MWINNT", 9, n))]])
    save()
    print(count, "comparison sheets")
