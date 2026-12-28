"""Keytarz skin: the live parts on top of the rendered instrument.

    python tools/make_skin.py build/params.json skins --preview docs/skin-preview

The pages are 3D plates baked once with Blender (tools/panel_paint.py, then tools/render_plates.py -> tools/chassis/,
checked in). This script needs only Pillow + NumPy and writes skins/ (TUI.json, Q-Links.json, PNGs):

  knobs     the plate holds the knob; one film strip holds its engraved white pointer (house knob_indent_line.py)
  values    blue digits: Labels on the dark windows, the 47 table cells and the display
  table     an invisible button per cell picks that parameter number for the display
  keys      buttons; the picture is only the "down" or lit look on the rendered key
  curves    48 column film strips per envelope and for the filter; one film strip of the DCO wave

build/show.tsv (tests/probe.cpp "show") gives the previews the values the plugin really shows.
"""
import argparse, json, math, os, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
here = Path(__file__).resolve().parent
sdk = Path(os.getenv("MPC_SDK", here.parents[2]))
sys.path.insert(0, str(sdk / "tools"))
sys.path.insert(0, str(here))
from gen_ui import Obj, obj, entry, component_definition as comp, action, button_data, knob_filmstrip_data, \
    overlay_component, knob_overlay_data, dump_json
import panel
import panel_geom as G
from knob_indent_line import indent_line_strip
from panel_paint import font

ap = argparse.ArgumentParser()
ap.add_argument("params", type=Path); ap.add_argument("out", type=Path); ap.add_argument("--preview", type=Path, required=True)
args = ap.parse_args()
for path in (args.out, args.preview):
    path.mkdir(parents=True, exist_ok=True)
P = json.loads(args.params.read_text(encoding="utf8"))["params"]
assert len(P) == len(panel.params) and all(p["name"] == q[1] for p, q in zip(P, panel.params)), "panel.py and the build disagree"
ID = panel.ID
CHASSIS = here / "chassis"
PTR = json.loads((CHASSIS / "pointer.json").read_text())
SHOW, TEXT = {}, {}
show = args.params.parent / "show.tsv"
if show.exists():
    for row in show.read_text(encoding="utf8").splitlines():
        i, v, t = (row.split("\t") + [""])[:3]
        SHOW[int(i)], TEXT[int(i)] = float(v), t
BLUE = (96, 182, 255)
KNOB_BOX, FRAMES, SWEEP = G.KNOB_BOX, 101, 270


def handle(i): return "Parameter %d" % i
def rect(*v): return " ".join(str(int(round(x))) for x in v)
def argb(c): return "ff%02x%02x%02x" % tuple(c[:3])


def value(i):
    return SHOW.get(i, panel.params[i][2])


def norm(i):
    lo, hi = panel.params[i][3], panel.params[i][4]
    return 0.0 if hi == lo else min(1.0, max(0.0, (value(i) - lo) / float(hi - lo)))


def shown(i):
    return TEXT.get(i, P[i]["display"])


assets = {}
defs = {"knob overlay": overlay_component("KnobOverlay", knob_overlay_data(False), "ff0f1012"),
        "bipolar overlay": overlay_component("KnobOverlay", knob_overlay_data(True), "ff0f1012")}
tabs, links, touch = [], [], []


def acts(over):
    return [action("Mouse Down", "Q-Link", "Data", ""), action("Double Click", "Show Overlay", "Data", over),
            action("Enter Pressed", "Show Overlay", "Data", over)]


def asset(name, make):
    if name not in assets:
        assets[name] = make()
    return name


def frame_of(name, frames, v):
    im = assets[name]
    h = im.height // frames
    f = min(frames - 1, max(0, int(round(v * (frames - 1)))))
    return im.crop((0, f * h, im.width, (f + 1) * h))


def value_label(size, just="horizontallyCentred", col=BLUE):
    return obj(("version", 1), ("textStyle", obj(("version", 1), ("font", obj(("version", 1), ("name", "Titillium Web"),
               ("style", "SemiBold"), ("height", float(size)))), ("colour", argb(col)),
               ("justification", just + " verticallyCentred"), ("case", "Original"))), ("type", "Value"), ("handleName", "Data"))


def focus(w, h):
    return entry("focus", "Focus", obj(("version", 1), ("backgroundColour", "12ffffff"), ("outlineColour", "ff26c8cc"),
                 ("backgroundInset", 1.), ("outlineThickness", 2.)), rect(0, 0, w, h), "No", "Show", "WhenFocussed")


def film(file, frames):
    return Obj([("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", file), ("numFrames", frames), ("handleName", "Data")])


def place(name, key, i, x, y, w, h, accepts="No", invalid="Show"):
    kids.append(entry(name, key, obj(("version", 1), ("handleName", "Data")), rect(x, y, w, h), accepts, invalid, "Always",
                      remap=[("Data", handle(i))]))


def draw_text(x, y, w, h, s, size, col=BLUE, just="horizontallyCentred"):
    """Preview only: roughly what the MPC's own value label will show."""
    ax = x + w / 2.0 if just == "horizontallyCentred" else x
    d = ImageDraw.Draw(fg)
    f = font(size * .72 / 2, "bold")
    d.text((ax, y + h / 2), s, font=f, fill=col, anchor="mm" if just == "horizontallyCentred" else "lm")


def live(i, x, y, w, h, size, just="horizontallyCentred", col=BLUE):
    """A parameter's value as text (no touch)."""
    key = "live %d %d %d %s %02x" % (w, h, size, just, col[0])
    if key not in defs:
        defs[key] = comp([], [entry("value", "Label", value_label(size, just, col), rect(0, 0, w, h), "No", "Show", "Always")],
                         "00000000", ignore_mouse=True)
    place(P[i]["name"] + " text", key, i, x, y, w, h)
    draw_text(x, y, w, h, shown(i), size, col, just)


def picture(name, file, frames, i, x, y):
    """A film strip that shows a parameter (no touch)."""
    im = assets[file]
    w, h = im.width, im.height // frames
    kids.append(entry(name, "Image", film(file, frames), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
    fg.alpha_composite(frame_of(file, frames, norm(i)), (int(x), int(y)))


def pointer_strip(box, rx, ry, dy):
    c = box / 2.0
    return indent_line_strip(box, FRAMES, (c, c + dy), (rx, 0), (0, -ry), sweep=SWEEP, rho=(0.12, 0.95), width=0.19,
                             depth=0.9, paint=(250, 250, 246))


def pointer():
    return asset("pointer.png", lambda: pointer_strip(KNOB_BOX, PTR["rx"], PTR["ry"], PTR["dy"]))


def cell(page, i, q):
    """One knob with its live value: the whole cell selects its Q-Link column, the knob's own box turns it."""
    x0, y0, x1, y1 = q
    w, h = x1 - x0, y1 - y0
    p = G.parts(page, q)
    kx, ky = p["knob"]
    wx0, wy0, wx1, wy1 = p["window"]
    size = 29 if page == "KEYTARZ" else 36
    over = "bipolar overlay" if panel.params[i][3] < 0 else "knob overlay"
    file = pointer()
    box = min(KNOB_BOX, h)
    key = "cell %d %d %s" % (w, h, over[:2])
    if key not in defs:
        defs[key] = comp(acts(over), [focus(w, h),
                                      entry("knob", "Knob", knob_filmstrip_data(file, FRAMES),
                                            rect(kx - x0 - KNOB_BOX / 2, ky - y0 - KNOB_BOX / 2, KNOB_BOX, KNOB_BOX), "No", "Show", "Always"),
                                      entry("value", "Label", value_label(size), rect(wx0 - x0, wy0 - y0, wx1 - wx0, wy1 - wy0),
                                            "No", "Show", "Always")], "00000000")
    place(P[i]["name"], key, i, x0, y0, w, h, "Yes", "Hide")
    touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    draw_text(wx0, wy0, wx1 - wx0, wy1 - wy0, shown(i), size)
    fg.alpha_composite(frame_of(file, FRAMES, norm(i)), (int(kx - KNOB_BOX / 2), int(ky - KNOB_BOX / 2)))


# ---- keys ------------------------------------------------------------------------------------------------------------
def lit(w, h, capw, caph, top, col):
    """The lit / pressed look of a rendered key: its cap shaded, a lamp glow round it."""
    s = 3
    im = Image.new("RGBA", (w * s, h * s))
    glow = Image.new("RGBA", im.size)
    box = [((w - capw) / 2) * s, top * s, ((w + capw) / 2) * s, (top + caph) * s]
    ImageDraw.Draw(glow).rounded_rectangle([box[0] - 3 * s, box[1] - 3 * s, box[2] + 3 * s, box[3] + 3 * s], 7 * s, outline=col + (255,), width=4 * s)
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(3 * s)))
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(s)))
    ImageDraw.Draw(im).rounded_rectangle(box, 4 * s, fill=col + (105,), outline=col + (255,), width=2 * s)
    return im.resize((w, h), Image.LANCZOS)


AMBER = (255, 176, 56)
RED = (255, 70, 56)


def key_button(name, i, box, bid, group, capw, caph, top, col):
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    on = asset("key_%d_%d_%d_%d_%02x%02x.png" % (w, h, capw, caph, col[0], col[1]), lambda: lit(w, h, capw, caph, top, col))
    off = asset("hit_area.png", lambda: Image.new("RGBA", (8, 8)))
    kids.append(entry(name, "Button", button_data(on, off, bid, group), rect(x0, y0, w, h), "No", "Show", "Always",
                      remap=[("Data", handle(i))]))
    touch.append((len(tabs), name, x0, y0, w, h))
    if (group == 1 and value(i) >= 0.5) or (group > 1 and int(round(value(i))) == bid):
        fg.alpha_composite(assets[on], (x0, y0))


def keys(table, cap_of):
    for k, (box, label) in table.items():
        capw, caph, top = cap_of(k)
        col = RED if k in ("write", "clear") else AMBER
        if k in ("poly", "chord"):
            key_button(label, ID["keymode"], box, 0 if k == "poly" else 1, 2, capw, caph, top, col)
        else:
            key_button(label if not k.startswith("num") else "Number " + label, ID[k], box, 1, 1, capw, caph, top, col)


# ---- pages -----------------------------------------------------------------------------------------------------------
def header():
    for k, pid in (("prog", "prog"), ("sel", "sel"), ("lcd", "lcd")):
        x0, y0, x1, y1 = G.DISPLAY[k]
        live(ID[pid], x0, y0, x1 - x0, y1 - y0, 40)


def slider_data(image):
    return obj(("version", 4), ("sliderType", "TrackAndThumb"), ("direction", "Vertical"), ("thumbImage", image),
               ("thumbTrackVisible", False), ("revealedImage", ""), ("revealType", "Normal"), ("handleName", "Data"))


def thumb():
    s = 4
    im = Image.new("RGBA", (34 * s, 16 * s))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((2 * s, 2 * s, 33 * s, 15 * s), 3 * s, fill=(0, 0, 0, 110))
    d.rounded_rectangle((1 * s, 0, 31 * s, 13 * s), 3 * s, fill=(34, 34, 36, 255), outline=(96, 94, 90, 255), width=s)
    d.rectangle((2 * s, 6 * s, 30 * s, int(7.5 * s)), fill=(240, 238, 230, 255))
    return im.resize((34, 16), Image.LANCZOS)


def front():
    """Page 1's front panel: volume knob, bend and speed faders, the keys."""
    vx, vy = G.VOLUME_AT
    i = ID["volume"]
    file = pointer()
    key = "volume knob"
    defs[key] = comp(acts("knob overlay"), [focus(64, 58), entry("knob", "Knob", knob_filmstrip_data(file, FRAMES),
                     rect(32 - KNOB_BOX / 2, 29 - KNOB_BOX / 2, KNOB_BOX, KNOB_BOX), "No", "Show", "Always")], "00000000")
    place("Volume", key, i, vx - 32, vy - 29, 64, 58)
    touch.append((0, "Volume knob", vx - 32, vy - 29, 64, 58))
    fg.alpha_composite(frame_of(file, FRAMES, norm(i)), (vx - KNOB_BOX // 2, vy - KNOB_BOX // 2))
    cap = asset("thumb.png", thumb)
    for pid, box in G.FADERS.items():
        x0, y0, x1, y1 = box
        key = "fader %s" % pid
        defs[key] = comp(acts("knob overlay"), [focus(x1 - x0, y1 - y0), entry("slider", "Slider", slider_data(cap),
                         rect(0, 0, x1 - x0, y1 - y0), "No", "Show", "Always")], "00000000")
        place(P[ID[pid]]["name"], key, ID[pid], x0, y0, x1 - x0, y1 - y0)
        touch.append((0, pid + " fader", x0, y0, x1 - x0, y1 - y0))
        fg.alpha_composite(assets[cap], (x0 + 7, int(y0 + (1 - norm(ID[pid])) * (y1 - y0 - 16))))
    keys(G.KEYS1, lambda k: (36, 34, 3) if k.startswith("num") else (20, 36, 3))


def table():
    """47 cells: the live value, then (on top) the button that picks the number."""
    w, h = G.CELL_W, G.NAME_H + G.NUM_H + G.VAL_H
    s = 3
    im = Image.new("RGBA", (w * s, h * s))
    glow = Image.new("RGBA", im.size)
    ImageDraw.Draw(glow).rounded_rectangle((2 * s, 20 * s, (w - 2) * s, (h - 1) * s), 5 * s, outline=(255, 176, 56, 255), width=3 * s)
    im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(2 * s)))
    im.alpha_composite(glow)
    ImageDraw.Draw(im).rectangle((4 * s, 20 * s, (w - 4) * s, 48 * s), fill=(255, 170, 60, 52))
    on = asset("cell_lit.png", lambda: im.resize((w, h), Image.LANCZOS))
    off = asset("hit_area.png", lambda: Image.new("RGBA", (8, 8)))
    for i, (number, idx, label, group) in enumerate(panel.TABLE):
        x, y = G.table_cell(i)
        live(idx, x + 1, y + 50, w - 2, 31, 27)
    for i, (number, idx, label, group) in enumerate(panel.TABLE):
        x, y = G.table_cell(i)
        kids.append(entry("Number %d" % number, "Button", button_data(on, off, i, len(panel.TABLE)), rect(x, y, w, h), "No", "Show",
                          "Always", remap=[("Data", handle(ID["sel"]))]))
        touch.append((0, "number %d" % number, x, y, w, h))
        if int(round(value(ID["sel"]))) == i:
            fg.alpha_composite(assets[on], (x, y))


def column_strip(w, h, colour):
    """33 frames of one column of a curve: a bright head at the height, a soft fill under it."""
    strip = Image.new("RGBA", (w, h * 33))
    d = ImageDraw.Draw(strip)
    for f in range(33):
        y = f * h + 3 + (h - 6) * (1 - f / 32.0)
        d.rectangle((0, y, w - 1, (f + 1) * h - 1), fill=colour + (56,))
        d.rectangle((0, y - 2, w - 1, y + 2), fill=colour + (255,))
    return strip


def curve(prefix, box, colour=BLUE):
    x0, y0, x1, y1 = box
    w, h = (x1 - x0) // G.NCOL, y1 - y0
    file = asset("col_%d_%d.png" % (w, h), lambda: column_strip(w, h, colour))
    for k in range(G.NCOL):
        picture("%s %d" % (prefix, k + 1), file, 33, ID["%s_%d" % (prefix, k) if prefix != "flt" else "flt%d" % k], x0 + k * w, y0)


def wave_strip(w, h):
    """32 frames: bit 4 = saw, bits 0..3 = 16', 8', 4', 2' on."""
    strip = Image.new("RGBA", (w, h * 32))
    for f in range(32):
        saw = f >> 4
        weights = (1.0, 0.52, 0.30, 0.16) if saw else (0.5, 0.5, 0.5, 0.5)
        top = 2.0
        pts = []
        for x in range(w * 2):
            ph = x / float(w * 2 - 1) * 0.9999
            v = sum(weights[k] * (1.0 if (ph * (1 << k)) % 1.0 < 0.5 else -1.0) for k in range(4) if f & (1 << k))
            pts.append((x, h - v / top * (h - 8)))
        im = Image.new("RGBA", (w * 2, h * 2))
        d = ImageDraw.Draw(im)
        d.line([(0, h), (w * 2, h)], fill=BLUE + (80,), width=2)
        d.line(pts, fill=BLUE + (255,), width=5, joint="curve")
        strip.paste(im.resize((w, h), Image.LANCZOS), (0, f * h))
    return strip


def screen(name):
    if name in G.CURVE:
        curve("g%s" % name[-1] if name.startswith("DEG") else "flt", G.CURVE[name])
    if name in G.WAVE:
        x0, y0, x1, y1 = G.WAVE[name]
        file = asset("wave.png", lambda: wave_strip(x1 - x0, y1 - y0))
        picture("wave", file, 32, ID["wpic1" if name == "DCO I" else "wpic2"], x0, y0)
    if name == "SEQ":
        for k in range(32):
            x0, y0, x1, y1 = G.seq_cell(k)
            live(ID["s%d" % k], x0 + 2, y0 + 24, x1 - x0 - 4, 38, 34)
        a, b, c, e = G.SEQ_INFO
        live(ID["seqinfo"], a + 8, b, c - a - 16, e - b, 30)
        keys(G.SEQ_KEYS, lambda k: (52, 30, 4))


def badge(w, h, words, size):
    """2 frames of the Mode parameter: Whole = the note, Double = nothing."""
    strip = Image.new("RGBA", (w, h * 2))
    d = ImageDraw.Draw(strip)
    d.rounded_rectangle((0, 0, w - 1, h - 1), 4, fill=(46, 30, 8, 255), outline=(255, 176, 56, 255), width=1)
    f = font(size / 2.0, "bold")
    assert f.getlength(words) <= w - 4, (words, f.getlength(words), w)
    d.text((w / 2.0, h / 2.0), words, font=f, fill=(255, 190, 90, 255), anchor="mm")
    return strip


def whole_notes(name):
    spots = []
    if name == "KEYTARZ":
        _, a, b, row = next(g for g in G.groups() if g[0] == "DCO2")
        spots.append((a + 1, G.TABLE_ROWS[row] + 82, b - a - 2, 18, "DCO2 OFF: MODE IS WHOLE", 17))
        x0, y0, x1, y1 = G.frame(name, 2)
        spots.append((x0 + 76, y0 + 4, x1 - x0 - 82, 21, "DCO 2 OFF IN WHOLE", 17))
    elif name in ("DCO II", "DEG 2"):
        spots.append((560, 16, 200, 36, "OFF: MODE IS WHOLE", 19))
    for n, (x, y, w, h, words, size) in enumerate(spots):
        file = asset("whole_%d_%d_%d.png" % (w, h, len(words)), lambda: badge(w, h, words, size))
        picture("whole note %d" % (n + 1), file, 2, ID["mode"], x, y)


def qmap(groups):
    q = {13 + c - 4 * r: v for c, col in enumerate(groups) for r, v in enumerate(col)}
    return Obj(("Q-Link %d" % n, q.get(n, -1)) for n in range(1, 17))


first_page = None
for num, (name, key, sub, columns) in enumerate(panel.PAGES):
    bg = Image.open(CHASSIS / ("plate_%s.png" % G.SLUG[name])).convert("RGBA")
    assert bg.size == (G.W, G.H)
    fg = Image.new("RGBA", bg.size)
    kids = []
    header()
    screen(name)
    if name == "KEYTARZ":
        front()
    groups, boxes = [], []
    cells = G.cells(name)
    for c in range(len(columns)):
        col = [(ID[pid], q) for pid, q, cc, r in cells if cc == c]
        for i, q in col:
            cell(name, i, q)
        groups.append([i for i, _ in col])
        fx = G.frame(name, c)[0]
        fw = G.frame(name, c)[2] - fx
        top, bottom = col[0][1][1], col[-1][1][3]
        boxes.append(rect(fx + 3, top - 1, fw - 6, bottom - top + 2))
    if name == "KEYTARZ":
        table()
    whole_notes(name)
    file = "page_%d.png" % num
    assets[file] = bg.convert("RGB")
    tabs.append(obj(("version", 1), ("tabName", name), ("fnKeyIndex", key), ("fnKeySubIndex", sub),
                    ("componentDefinition", comp([], kids, "ff504a44", bg_image=file)), ("qlinkBoundsData", boxes)))
    links.append(obj(("Tab", key + 1), ("SubTab", sub + 1), ("Bank Direction", "Column"), ("Q-Links", qmap(groups))))
    first_page = first_page or groups
    im = bg.copy(); im.alpha_composite(fg)
    im.convert("RGB").save(args.preview / ("%02d-%s.png" % (num + 1, name)))
    if num == 0:
        im.convert("RGB").save(args.params.parent / "page1.png")
    d = ImageDraw.Draw(im)
    for b in boxes:
        x, y, w, h = map(int, b.split())
        d.rounded_rectangle((x, y, x + w, y + h), 6, outline=(60, 220, 120), width=2)
    im.convert("RGB").save(args.preview / ("%02d-%s (Q-Link frames).png" % (num + 1, name)))

# ---- checks ----------------------------------------------------------------------------------------------------------
for a in range(len(touch)):
    for b in range(a + 1, len(touch)):
        ta, na, ax, ay, aw, ah = touch[a]; tb, nb, bx, by, bw, bh = touch[b]
        if ta == tb and ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
            sys.exit("touch areas overlap on page %d: %s / %s" % (ta + 1, na, nb))
placed = {n for _, n, *_ in touch}
missing = [p[1] for p in panel.params[:panel.SOUND] if p[1] not in placed]
assert not missing, "not on any page: %s" % missing

total = 0
for name, im in assets.items():
    im.save(args.out / name, optimize=True)
    if not name.startswith("page_"):
        total += im.width * im.height * 4
print("skin: %d images, film strips and pictures unpack to %.1f MB (pages %.1f MB)" %
      (len(assets), total / 1e6, len(tabs) * 1280 * 628 * 4 / 1e6))
strings = [obj(("key", handle(p["index"])), ("value", p["choices"])) for p in P if p["choices"] and panel.params[p["index"]][5] == "choice"]
info = obj(("version", 1), ("type", "CompleteDescription"))
tui = obj(("version", 1), ("componentDefinitions", obj(("version", 2), ("importFiles", []), ("localComponentDefinitions",
          [obj(("key", k), ("value", v)) for k, v in defs.items()]))), ("replacementStrings", strings), ("info", info), ("tabs", tabs))
q = obj(("version", 4), ("info", info), ("Screen Mode Q-Links", obj(("version", 4), ("map", links))),
        ("Program Mode Q-Links", qmap(first_page)))
for fn, data in (("TUI", obj(("pageData", tui))), ("Q-Links", q)):
    (args.out / (fn + ".json")).write_text(dump_json(data) + "\n", encoding="utf8")

# the Sounds tile's background: the maker's glass and the numbered table of page 1
page1 = Image.open(args.params.parent / "page1.png")
page1.crop((76, 146, 76 + 481, 146 + 196)).resize((540, 220), Image.LANCZOS).save(args.params.parent / "tile_art.png")
