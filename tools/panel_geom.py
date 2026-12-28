"""Where everything sits on Keytarz's pages (screen pixels, 1280 x 628). panel_paint.py, render_plates.py and make_skin.py
all read this one file, so the print, the hardware and the touch areas cannot drift apart.

The instrument: a dark warm grey-brown plastic slab. A black glass strip on top (teal maker's block with our mark, the name in
outlined slanted letters, the blue display), the front panel controls under it, the black glass table of numbered parameters,
and the pages' blocks of black glass with teal title bars.
"""
import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0

PAGES = [p[0] for p in panel.PAGES]
SLUG = {p: p.lower().replace(" ", "") for p in PAGES}
TABLE_AT = {t[0]: i for i, t in enumerate(panel.TABLE)}          # number -> index in the table
NUMBER_OF = {panel.params[t[1]][0]: t[0] for t in panel.TABLE}   # parameter id -> printed number
KNOB_R = 25
KNOB_BOX = 60                       # film strip frame
DIGIT = 34                          # the display's digits

# ---- the header: the glass strip on every page -----------------------------------------------------------------------
JOY = (4, 6, 74, 342)               # page 1 only: the joystick's black block


def strip(page):
    return (80, 6, 1272, 62) if page == "KEYTARZ" else (8, 6, 1272, 62)


DISPLAY = {"prog": (790, 10, 910, 44), "sel": (940, 10, 1060, 44), "lcd": (1090, 10, 1260, 44)}       # the digit windows
CAPTION_Y = 54                      # "PROGRAM NO." and the others
GLASS_DISPLAY = (778, 8, 1268, 60)

# ---- page 1: the front panel ------------------------------------------------------------------------------------------
STRIP_Y = (68, 142)
VOLUME_AT = (121, 96)                                         # knob centre
FADERS = {"bend": (176, 68, 224, 124), "speed": (240, 68, 288, 124)}   # touch rectangle of each slider
KEYS1 = {  # front-panel keys: name -> (rect, label)
    "step": ((304, 68, 352, 124), "STEP"), "start": ((360, 68, 408, 124), "START"),
    "poly": ((432, 68, 480, 124), "POLY"), "chord": ((488, 68, 536, 124), "CHORD"), "hold": ((544, 68, 592, 124), "HOLD"),
}
for n in range(8):
    KEYS1["num%d" % (n + 1)] = ((616 + 52 * n, 68, 664 + 52 * n, 124), str(n + 1))
KEYS1["progpara"] = ((1036, 68, 1084, 124), "PROG")
KEYS1["down"] = ((1092, 68, 1140, 124), "DOWN")
KEYS1["up"] = ((1144, 68, 1192, 124), "UP")
KEYS1["write"] = ((1204, 68, 1252, 124), "WRITE")
LABEL_Y = 134
SEGMENTS = [("VOLUME", 80, 162), ("BEND", 168, 232), ("SPEED", 236, 296), ("SEQUENCER", 300, 416), ("KEY ASSIGN", 426, 600),
            ("PROGRAMMER", 612, 1086), ("VALUE", 1092, 1192), ("REC", 1198, 1256)]

# ---- page 1: the table ------------------------------------------------------------------------------------------------
CELL_W = 48
TABLE_X = 78
TABLE_ROWS = (148, 247)             # top of each row
NAME_H, NUM_H, VAL_H, BAR_H = 20, 30, 32, 18


def table_cell(i):
    """(x0, y0) of the table's cell i: row 1 holds 11..48, row 2 51..84."""
    first = sum(1 for t in panel.TABLE if t[0] < 50)
    row, col = (0, i) if i < first else (1, i - first)
    return TABLE_X + CELL_W * col, TABLE_ROWS[row]


def table_touch(i):
    x, y = table_cell(i)
    return (x, y, x + CELL_W, y + NAME_H + NUM_H + VAL_H)


def groups():
    """[(name, x0, x1, row)] of the teal bars under the table."""
    out = []
    for i, t in enumerate(panel.TABLE):
        x, y = table_cell(i)
        row = TABLE_ROWS.index(y)
        g = t[3]
        if out and out[-1][0] == g and out[-1][3] == row:
            out[-1] = (g, out[-1][1], x + CELL_W, row)
        else:
            out.append((g, x, x + CELL_W, row))
    return out


# ---- blocks of controls -----------------------------------------------------------------------------------------------
P1_COLS = (80, 294, 6)              # x of the first column, width, gap (page 1)
P1_TOP, P1_BOT = 350, 624
P1_ROW0, P1_PITCH, P1_CELL = 376, 62, 60
COL_W, COL_GAP, COL_X = 310, 8, 8   # the other pages
COL_TOP, COL_BOT = 70, 622
ROW0, PITCH, CELL = 100, 130, 126


def cells(page):
    """[(parameter id, cell rect, column, row)] of a page's Q-Link columns."""
    cols = next(p for p in panel.PAGES if p[0] == page)[3]
    out = []
    for c, (_, ids) in enumerate(cols):
        for r, pid in enumerate(ids):
            if page == "KEYTARZ":
                x = P1_COLS[0] + c * (P1_COLS[1] + P1_COLS[2])
                y = P1_ROW0 + r * P1_PITCH
                out.append((pid, (x + 4, y, x + P1_COLS[1] - 4, y + P1_CELL), c, r))
            else:
                x = COL_X + c * (COL_W + COL_GAP)
                y = ROW0 + r * PITCH
                out.append((pid, (x + 4, y, x + COL_W - 4, y + CELL), c, r))
    return out


def parts(page, cell):
    """knob centre, name's left-middle point, number's right-middle point, value window."""
    x0, y0, x1, y1 = cell
    if page == "KEYTARZ":
        return dict(knob=(x0 + 32, y0 + 30), name=(x0 + 68, y0 + 13), num=(x1 - 8, y0 + 13), window=(x0 + 66, y0 + 26, x1 - 6, y0 + 58))
    return dict(knob=(x0 + 52, y0 + 66), name=(x0 + 106, y0 + 46), num=(x1 - 10, y0 + 20), window=(x0 + 102, y0 + 66, x1 - 8, y0 + 108))


def frame(page, c):
    """The painted block of column c: (x0, y0, x1, y1)."""
    if page == "KEYTARZ":
        x = P1_COLS[0] + c * (P1_COLS[1] + P1_COLS[2])
        return (x, P1_TOP, x + P1_COLS[1], P1_BOT)
    x = COL_X + c * (COL_W + COL_GAP)
    return (x, COL_TOP, x + COL_W, COL_BOT)


# ---- live pictures ----------------------------------------------------------------------------------------------------
NCOL = panel.NCOL
CURVE = {"DEG 1": (670, 108, 1246, 604), "DEG 2": (670, 108, 1246, 604), "DEG 3": (670, 108, 1246, 604),      # where the columns are drawn
         "FILTER": (973, 108, 1261, 536)}
WAVE = {"DCO I": (702, 322, 1214, 502), "DCO II": (702, 322, 1214, 502)}            # 512 x 180 x 32 frames: under 12 MB decoded
# the dark wells round them: on the other pages they end on the block grid (columns 3 and 4, right margin 8)
WELL_AT = {"DEG 1": (652, 104, 1264, 614), "DEG 2": (652, 104, 1264, 614), "DEG 3": (652, 104, 1264, 614), "FILTER": (970, 104, 1264, 540),
           "DCO I": (652, 274, 1264, 550), "DCO II": (652, 274, 1264, 550)}
WIDE_RIGHT = 1272                    # right edge of the last column
NOTE_BOT = 232                       # DCO pages: the noise / tune block is this high, two columns wide
DEG_HOLD_BOT = 362                   # DEG pages: the "hold - end" block ends here, the stages' note starts below

# the sequence: 8 x 4 cells
SEQ_X, SEQ_Y, SEQ_W, SEQ_H = 344, 122, 114, 68


def seq_cell(k):
    x, y = SEQ_X + (k % 8) * SEQ_W, SEQ_Y + (k // 8) * (SEQ_H + 8)
    return (x + 2, y, x + SEQ_W - 4, y + SEQ_H)


SEQ_KEYS = {"write": ((344, 496, 444, 560), "WRITE"), "step": ((454, 496, 554, 560), "STEP"), "clear": ((564, 496, 664, 560), "CLEAR"),
            "start": ((674, 496, 794, 560), "START/STOP"), "poly": ((854, 496, 954, 560), "POLY"), "chord": ((964, 496, 1064, 560), "CHORD"),
            "hold": ((1074, 496, 1174, 560), "HOLD")}
SEQ_INFO = (344, 440, 1256, 474)

SUBTITLE = {"KEYTARZ": "strap-on synth", "DCO I": "oscillator 1", "DCO II": "oscillator 2  (in Double)", "FILTER": "one filter for all voices",
            "DEG 1": "envelope of oscillator 1", "DEG 2": "envelope of oscillator 2", "DEG 3": "envelope of the filter and noise",
            "SEQ": "step-time sequencer", "FX": "extras the original never had"}
TITLE = {"seqtape": "THE SEQUENCE", "noisepic": "WAVE", "curve": "ENVELOPE SHAPE", "filtercurve": "FILTER RESPONSE"}
