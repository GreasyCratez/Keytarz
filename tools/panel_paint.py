"""The print on Keytarz's panel, one picture per page, drawn from code (2x screen pixels) plus the list of glass areas.

    python tools/panel_paint.py          writes tools/chassis/print_<page>.png and chassis/glass.json

Dark warm grey-brown plastic, black glass, teal title bars, white names, amber seven-segment numbers, blue display digits.
All lettering original; our own mark only.
"""
import json
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

S = 2
PLASTIC = (80, 74, 68)
PLASTIC_D = (58, 53, 49)
GLASS = (15, 16, 18)
TEAL = (38, 178, 182)
TEAL_D = (20, 110, 116)
WHITE = (230, 228, 220)
SOFT = (176, 172, 162)
AMBER = (246, 164, 52)
WELL = (9, 15, 34)
BLUE = (78, 168, 255)
GREY = (172, 168, 158)
RED = (206, 56, 46)
DARK = (20, 20, 22)
OUT = os.path.join(HERE, "chassis")


def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * S)))


def text(d, x, y, s, size, fill=WHITE, anchor="mm", kind="semi", fit=None):
    """Text at a screen pixel. Too wide for `fit`: the letters are narrowed (never below 0.7), their height stays."""
    f = font(size, kind)
    w = f.getlength(s)
    if not fit or w <= fit * S:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return w / S
    k = fit * S / w
    assert k >= 0.68, (s, w / S, fit)
    asc, desc = f.getmetrics()
    m = Image.new("L", (int(w) + 8, asc + desc + 8), 0)
    ImageDraw.Draw(m).text((4, 4), s, font=f, fill=255)
    m = m.resize((max(1, int(round(m.width * k))), m.height), Image.LANCZOS)
    left = x * S - (m.width / 2 if anchor[0] == "m" else m.width - 4 * k if anchor[0] == "r" else 4 * k)
    top = y * S - (asc + desc) / 2 - 4
    d._image.paste(Image.new("RGB", m.size, fill[:3]), (int(round(left)), int(round(top))), m)
    return fit


def rr(d, box, r, fill=None, outline=None, width=1):
    d.rounded_rectangle([v * S for v in box], radius=r * S, fill=fill, outline=outline, width=int(width * S))


def rect(d, box, fill):
    d.rectangle([v * S for v in box], fill=fill)


def line(d, p, fill, w=1.0):
    d.line([(a * S, b * S) for a, b in p], fill=fill, width=max(1, int(w * S)))


# ---- amber seven-segment digits, as on the original's number table ---------------------------------------------------
SEGS = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd", "6": "afgedc", "7": "abc",
        "8": "abcdefg", "9": "abcdfg"}


def seven(d, x, y, s, h, col, slant=0.07):
    """Digits centred on x, y with height h."""
    w, gap, t = h * 0.50, h * 0.18, max(1.9, h * 0.13)
    total = len(s) * w + (len(s) - 1) * gap
    left = x - total / 2
    for i, ch in enumerate(s):
        ox = left + i * (w + gap)
        top, mid, bot = y - h / 2, y, y + h / 2

        def pt(px, py):
            return (px + (y - py) * slant, py)

        seg = {"a": ((ox, top), (ox + w, top)), "g": ((ox, mid), (ox + w, mid)), "d": ((ox, bot), (ox + w, bot)),
               "f": ((ox, top), (ox, mid)), "b": ((ox + w, top), (ox + w, mid)),
               "e": ((ox, mid), (ox, bot)), "c": ((ox + w, mid), (ox + w, bot))}
        for k in SEGS[ch]:
            (ax, ay), (bx, by) = seg[k]
            dx, dy = bx - ax, by - ay
            L = math.hypot(dx, dy)
            ux, uy = dx / L, dy / L
            ax, ay, bx, by = ax + ux * t * .35, ay + uy * t * .35, bx - ux * t * .35, by - uy * t * .35
            poly = [pt(ax, ay), pt(ax + ux * t * .5 - uy * t * .5, ay + uy * t * .5 + ux * t * .5),
                    pt(bx - ux * t * .5 - uy * t * .5, by - uy * t * .5 + ux * t * .5), pt(bx, by),
                    pt(bx - ux * t * .5 + uy * t * .5, by - uy * t * .5 - ux * t * .5),
                    pt(ax + ux * t * .5 + uy * t * .5, ay + uy * t * .5 - ux * t * .5)]
            d.polygon([(a * S, b * S) for a, b in poly], fill=col)


def wordmark(im, x, y, h):
    """KEYTARZ: outlined slanted letters with chrome lines, the style of the original's name. Returns the right edge."""
    f = ImageFont.truetype(os.path.join(HERE, "fonts", "TitilliumWeb-Black.ttf"), int(h * S))
    word = "KEYTARZ"
    track = 2.4 * S
    widths = [f.getlength(c) for c in word]
    W = int(sum(widths) + track * len(word) + 40 * S)
    H = int(h * S * 1.35)
    m = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(m)
    cx = 8 * S
    for c, w in zip(word, widths):
        d.text((cx, H * 0.5), c, font=f, fill=255, anchor="lm")
        cx += w + track
    k = 0.32
    m = m.transform((W, H), Image.AFFINE, (1, k, -k * H * 0.5, 0, 1, 0), resample=Image.BICUBIC)
    inner = m.filter(ImageFilter.MinFilter(5))
    outline = ImageChops.subtract(m, inner.filter(ImageFilter.MinFilter(3)))
    lines = Image.new("L", (W, H), 0)
    ld = ImageDraw.Draw(lines)
    for yy in range(0, H, 3 * S):
        ld.rectangle((0, yy, W, yy + S - 1), fill=200)
    fill = ImageChops.multiply(inner, lines)
    ink = Image.new("RGBA", (W, H), (226, 230, 236, 255))
    ink.putalpha(ImageChops.lighter(outline, fill))
    im.paste(ink, (int(x * S - 8 * S), int(y * S - H / 2)), ink)
    return x + (cx - 8 * S) / S


def base_plate():
    return Image.new("RGB", (G.W * S, G.H * S), PLASTIC)


def header(im, d, page, glass):
    x0, y0, x1, y1 = G.strip(page)
    rr(d, (x0, y0, x1, y1), 7, GLASS)
    glass.append((x0, y0, x1, y1))
    rr(d, (x0 + 8, y0 + 5, x0 + 118, y1 - 5), 3, TEAL_D)
    gc_mark.stamp(im, int((x0 + 13) * S), int((y0 + 9) * S), 100 * S, (240, 244, 244))
    end = wordmark(im, x0 + 140, (y0 + y1) / 2, 42)
    if page == "KEYTARZ":
        text(d, end + 24, y0 + 20, "8 DCO", 20, SOFT, "lm")
        text(d, end + 24, y0 + 40, "ONE FILTER", 20, SOFT, "lm")
    else:
        text(d, end + 26, y0 + 18, page, 24, TEAL, "lm", "black")
        text(d, end + 26, y0 + 42, G.SUBTITLE[page], 18, SOFT, "lm", "medium", fit=778 - end - 36)
    a, b, c, e = G.DISPLAY["prog"][0], G.DISPLAY["prog"][1], G.DISPLAY["lcd"][2], G.DISPLAY["lcd"][3]
    rr(d, (a, b, c, e), 4, (14, 34, 78), (40, 70, 130), 1)
    for x in (925, 1075):
        line(d, [(x, b + 5), (x, e - 5)], (40, 70, 130), 1)
    for k, cap in (("prog", "PROGRAM NO."), ("sel", "PARAMETER NO."), ("lcd", "VALUE")):
        a, b, c, e = G.DISPLAY[k]
        text(d, (a + c) / 2, G.CAPTION_Y, cap, 17, WHITE, fit=c - a + 22)


def joystick(d, glass):
    x0, y0, x1, y1 = G.JOY
    rr(d, (x0, y0, x1, y1), 8, (14, 14, 15))
    cx = (x0 + x1) / 2
    text(d, cx, 78, "DCO", 18, WHITE)
    wave(d, cx, 98)
    text(d, cx, 248, "VCF", 18, WHITE)
    wave(d, cx, 268)
    text(d, cx, 294, "PITCH", 17, WHITE)
    text(d, cx, 312, "< BEND >", 17, WHITE, fit=66)
    # the round well the stick stands in
    d.ellipse([(cx - 33) * S, 140 * S, (cx + 33) * S, 206 * S], fill=(5, 5, 6), outline=(60, 58, 55), width=2 * S)


def wave(d, x, y):
    line(d, [(x - 12 + i, y + 5 * math.sin(i / 24 * 2 * math.pi * 1.5)) for i in range(25)], WHITE, 1.2)


def front(d):
    for name, x0, x1 in G.SEGMENTS:
        teal = name == "PROGRAMMER"
        rect(d, (x0, 126, x1, 143), TEAL if teal else GREY)
        text(d, (x0 + x1) / 2, 134.5, name, 17, DARK, fit=x1 - x0 - 2)
    for k, ((a, b, c, e), label) in G.KEYS1.items():
        cx = (a + c) / 2
        col = RED if k == "write" else WHITE
        if k.startswith("num"):
            text(d, cx, 115, label, 20, col, kind="bold")
        else:
            text(d, cx, 115, label, 17, col, fit=c - a + 8)
        if k == "progpara":                                       # the white key in its teal surround
            rr(d, (cx - 22, 68, cx + 22, 111), 5, TEAL)
        rr(d, (cx - (17 if k.startswith("num") else 9), 72, cx + (17 if k.startswith("num") else 9), 104 if k.startswith("num") else 106), 3, (28, 26, 25))
    # volume scale
    vx, vy = G.VOLUME_AT
    for i in range(11):
        a = math.radians(-135 + 27 * i)
        line(d, [(vx + 27 * math.sin(a), vy - 27 * math.cos(a)), (vx + (33 if i % 5 == 0 else 31) * math.sin(a), vy - (33 if i % 5 == 0 else 31) * math.cos(a))],
             SOFT, 1.4)
    for k, (a, b, c, e) in G.FADERS.items():
        cx = (a + c) / 2
        for i in range(9):
            yy = b + 7 + i * (e - b - 14) / 8
            line(d, [(cx + 10, yy), (cx + (18 if i % 4 == 0 else 15), yy)], SOFT, 1.0)
            line(d, [(cx - 10, yy), (cx - (18 if i % 4 == 0 else 15), yy)], SOFT, 1.0)
        rr(d, (cx - 4, b + 4, cx + 4, e - 4), 3, (6, 6, 7))


# the cells are 48 px: short captions, so that neighbours do not run together at 17 px
CELL_LABELS = {"OCTAVE": "OCT", "ATTACK": "ATT", "DECAY": "DEC", "BREAK P": "BRK", "SLOPE": "SLP", "SUSTAIN": "SUS",
               "RELEASE": "REL", "INTERVAL": "INT", "DETUNE": "DET", "CUTOFF": "CUT", "CHORUS": "CHO"}


def table(im, d, glass):
    x0 = G.TABLE_X - 2
    x1 = G.TABLE_X + G.CELL_W * 25 + 2
    rr(d, (x0, G.TABLE_ROWS[0] - 4, x1, G.TABLE_ROWS[1] + 100), 6, GLASS)
    glass.append((x0, G.TABLE_ROWS[0] - 4, x1, G.TABLE_ROWS[1] + 100))
    for i, (number, idx, label, group) in enumerate(panel.TABLE):
        x, y = G.table_cell(i)
        rect(d, (x + 0.5, y, x + G.CELL_W - 0.5, y + 0.8), (48, 88, 92))
        line(d, [(x, y), (x, y + 82)], (46, 80, 86), 0.8)
        short = CELL_LABELS.get(label, label)
        text(d, x + G.CELL_W / 2, y + 10, short, 17, WHITE, fit=G.CELL_W - 7)
        line(d, [(x + G.CELL_W, y + 2), (x + G.CELL_W, y + 80)], (104, 134, 140), 1)      # one box per number
        seven(d, x + G.CELL_W / 2, y + 34, str(number), 23, AMBER)
        rr(d, (x + 3, y + 50, x + G.CELL_W - 3, y + 80), 4, WELL, (30, 46, 78), 0.8)
    for g, a, b, row in G.groups():
        y = G.TABLE_ROWS[row] + 82
        rect(d, (a + 1, y, b - 1, y + 17), TEAL)
        label = {"NOISE": "NOI.", "CHORUS": "CHO."}.get(g, g)
        if g == "DCO1" or g == "DCO2":
            label = g
        text(d, (a + b) / 2, y + 8.5, label, 17, DARK, fit=b - a - 2)
    # the three cells the original gave to MIDI
    x, y = G.table_cell(len(panel.TABLE) - 1)
    a, b = x + G.CELL_W, x1 - 2
    text(d, (a + b) / 2, y + 26, "MIDI", 22, SOFT, kind="bold")
    text(d, (a + b) / 2, y + 52, "set on the MPC", 17, SOFT, kind="medium", fit=b - a - 4)
    rect(d, (a + 1, y + 82, b, y + 99), TEAL)
    text(d, (a + b) / 2, y + 90.5, "MIDI", 17, DARK)


def block(d, box, title, glass):
    x0, y0, x1, y1 = box
    rr(d, box, 8, GLASS)
    glass.append(box)
    rr(d, (x0 + 3, y0 + 3, x1 - 3, y0 + 25), 5, TEAL)
    text(d, x0 + 14, y0 + 14, title, 19, DARK, "lm", "bold")


def knob_marks(d, x, y, steps, r=G.KNOB_R, bipolar=False):
    n = steps if 2 <= steps <= 9 else 11
    for i in range(n):
        a = math.radians(-135 + 270 * i / (n - 1))
        big = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or steps
        r0, r1 = r + 2.5, r + (7 if big else 5.5)
        line(d, [(x + r0 * math.sin(a), y - r0 * math.cos(a)), (x + r1 * math.sin(a), y - r1 * math.cos(a))],
             AMBER if bipolar and i == n // 2 else WHITE if big else (160, 156, 146), 2.0 if big else 1.4)


LABELS = {"volume": "VOLUME", "bend": "BEND RANGE", "speed": "SPEED", "sync": "CLOCK", "tune": "TUNE", "chorus": "CHORUS",
          "dmix": "MIX", "dtime": "TIME", "dfb": "FEEDBACK", "dtone": "TONE", "modcut": "CUTOFF", "modres": "RESONANCE",
          "fm": "DCO > VCF FM", "smooth": "SMOOTH", "drift": "DRIFT", "velf": "VEL > FILTER", "vell": "VEL > LEVEL",
          "spread": "SPREAD", "drive": "DRIVE", "hiss": "CHORUS HISS", "noise": "NOISE"}
P1_LABELS = {"d1level": "DCO 1 LEVEL", "d2level": "DCO 2 LEVEL", "d2int": "INTERVAL", "d2det": "DETUNE", "e1att": "ATTACK",
             "e1dec": "DECAY", "e1sus": "SUSTAIN", "e1rel": "RELEASE", "cutoff": "CUTOFF", "reso": "RESONANCE", "egint": "EG INT",
             "noise": "NOISE", "bend": "BEND", "speed": "SPEED", "chorus": "CHORUS", "volume": "VOLUME"}


def label_of(page, pid):
    if page == "KEYTARZ":
        return P1_LABELS[pid]
    if pid in LABELS:
        return LABELS[pid]
    i = G.NUMBER_OF.get(pid)
    if i:
        return panel.TABLE[G.TABLE_AT[i]][2]
    return panel.params[panel.ID[pid]][1].upper()


def cells(d, page):
    for pid, cell, c, r in G.cells(page):
        p = G.parts(page, cell)
        kx, ky = p["knob"]
        par = panel.params[panel.ID[pid]]
        n = len(par[6]) if par[6] else 0
        knob_marks(d, kx, ky, n, bipolar=par[3] < 0)
        name = label_of(page, pid)
        num = G.NUMBER_OF.get(pid)
        x0, y0, x1, y1 = cell
        wx0, wy0, wx1, wy1 = p["window"]
        if page == "KEYTARZ":
            text(d, p["name"][0], p["name"][1], name, 20, WHITE, "lm", fit=x1 - p["name"][0] - (44 if num else 4))
            if num:
                seven(d, x1 - 24, p["num"][1], str(num), 17, AMBER)
        else:
            text(d, p["name"][0], p["name"][1], name, 23, WHITE, "lm", fit=x1 - p["name"][0] - 4)
            if num:
                seven(d, x1 - 26, p["num"][1], str(num), 22, AMBER)
        rr(d, p["window"], 5, WELL, (38, 56, 92), 1)


def curve_box(d, box, title, glass, grid=True):
    x0, y0, x1, y1 = box
    rr(d, (x0 - 8, y0 - 34, x1 + 8, y1 + 8), 8, GLASS)
    glass.append((x0 - 8, y0 - 34, x1 + 8, y1 + 8))
    rr(d, (x0 - 5, y0 - 31, x1 + 5, y0 - 9), 5, TEAL)
    text(d, x0 + 6, y0 - 20, title, 19, DARK, "lm", "bold")
    rect(d, box, WELL)
    if grid:
        for k in range(1, 4):
            y = y0 + (y1 - y0) * k / 4
            line(d, [(x0, y), (x1, y)], (28, 44, 80), 1)
        for k in range(1, 8):
            x = x0 + (x1 - x0) * k / 8
            line(d, [(x, y0), (x, y1)], (24, 38, 70), 1)


def paint(page):
    im = base_plate()
    d = ImageDraw.Draw(im)
    glass = []
    header(im, d, page, glass)
    if page == "KEYTARZ":
        joystick(d, glass)
        front(d)
        table(im, d, glass)
        titles = [c[0] for c in panel.PAGES[0][3]]
        for c, title in enumerate(titles):
            block(d, G.frame(page, c), title, glass)
    else:
        for c, (title, _) in enumerate(next(p for p in panel.PAGES if p[0] == page)[3]):
            box = G.frame(page, c)
            if page in G.WAVE and c == 2:
                box = (box[0], box[1], G.WIDE_RIGHT, G.NOTE_BOT)
            if page.startswith("DEG") and c == 1:
                box = (box[0], box[1], box[2], G.DEG_HOLD_BOT)
            block(d, box, title, glass)
        if page.startswith("DEG"):
            curve_box(d, G.WELL_AT[page], "ENVELOPE SHAPE  (not to scale)", glass)
            x0, y0 = G.COL_X + G.COL_W + G.COL_GAP, G.DEG_HOLD_BOT + 8
            block(d, (x0, y0, x0 + G.COL_W, G.COL_BOT), "THE SIX STAGES", glass)
            cx = x0 + G.COL_W / 2
            for k, (s, col) in enumerate((("attack > decay > break point", WHITE), ("> slope > sustain > release", WHITE),
                                          ("Attack, Decay, Slope and", SOFT), ("Release are speeds.", SOFT),
                                          ("Break Point and Sustain", SOFT), ("are levels.", SOFT), ("Higher number = slower.", AMBER))):
                text(d, cx, y0 + 46 + 28 * k + (8 if k >= 2 else 0) + (8 if k >= 6 else 0), s, 21, col, fit=G.COL_W - 20)
        if page == "FILTER":                                       # the fourth column, as high as the others
            a, b, c, e = G.WELL_AT[page]
            curve_box(d, G.WELL_AT[page], "FILTER RESPONSE", glass)
            rr(d, (a - 8, e - 20, c + 8, G.COL_BOT), 8, GLASS)
            glass[-1] = (a - 8, b - 34, c + 8, G.COL_BOT)
            rect(d, (a, e - 24, c, e), WELL)
            text(d, a + 4, e + 22, "30 Hz", 17, SOFT, "lm")
            text(d, c - 4, e + 22, "18 kHz", 17, SOFT, "rm")
            text(d, (a + c) / 2, e + 48, "24 dB / octave", 17, SOFT)
            text(d, (a + c) / 2, e + 70, "never self-oscillates", 17, SOFT, fit=c - a - 8)
        if page in G.WAVE:
            a, b, c, e = G.WELL_AT[page]
            curve_box(d, G.WELL_AT[page], "ONE PERIOD OF 16'", glass)
            # the panel goes on to the foot of the columns, with its two captions inside
            rr(d, (a - 8, e - 20, c + 8, G.COL_BOT), 8, GLASS)
            glass[-1] = (a - 8, b - 34, c + 8, G.COL_BOT)
            rect(d, (a, e - 24, c, e), WELL)
            text(d, (a + c) / 2, e + 26, "squares of 16', 8', 4' and 2' added together", 22, SOFT, fit=c - a - 20)
            text(d, (a + c) / 2, e + 52, "SQR: equal levels.  SAW: each about half.", 22, SOFT, fit=c - a - 20)
            note = ("Noise goes through the filter", "and follows DEG 3.") if page == "DCO I" else ("DCO 2 sits a little flat.", "Heard in Double mode.")
            for k, s in enumerate(note):
                text(d, 1117, 132 + 34 * k, s, 22, SOFT, fit=290)
        if page == "SEQ":
            rr(d, (326, G.COL_TOP, 1272, G.COL_BOT), 8, GLASS)
            glass.append((326, G.COL_TOP, 1272, G.COL_BOT))
            rr(d, (329, G.COL_TOP + 3, 1269, G.COL_TOP + 25), 5, TEAL)
            text(d, 342, G.COL_TOP + 14, "SEQUENCE  -  32 steps shown, 16th notes, 256 events in all", 19, DARK, "lm", "bold")
            for k in range(32):
                x0, y0, x1, y1 = G.seq_cell(k)
                rr(d, (x0, y0, x1, y1), 6, WELL, (38, 56, 92), 1)
                text(d, x0 + 6, y0 + 11, str(k + 1), 17, SOFT, "lm")
            rr(d, G.SEQ_INFO, 6, WELL, (38, 56, 92), 1)
            for k, ((a, b, c, e), label) in G.SEQ_KEYS.items():
                rr(d, (a + 6, b + 2, c - 6, b + 36), 4, (28, 26, 25))
                text(d, (a + c) / 2, e - 8, label, 18, RED if k in ("write", "clear") else WHITE, fit=c - a)
            text(d, 800, 596, "WRITE records what you play.  STEP: tie while keys are down, rest when they are up.", 19, SOFT, fit=920)
    for x, y in ((14, 614), (1266, 614), (1266, 70)) if page == "KEYTARZ" else ():
        pass
    cells(d, page)
    name = G.SLUG[page]
    im.save(os.path.join(OUT, "print_%s.png" % name))
    return glass


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    out = {G.SLUG[page]: paint(page) for page in G.PAGES}
    open(os.path.join(OUT, "glass.json"), "w").write(json.dumps(out))
    print("print: %d pages" % len(G.PAGES))
