"""The parameter contract of Keytarz: order and ids are permanent once released. Writes src/kz_params.h and plugin.json;
tools/make_skin.py imports it to draw the skin.

    python tools/panel.py
"""
import json
import pathlib

VERSION = "0.1.0"
UID = "Kytz"
DESCRIPTION = ("Strap-on digital-analogue polysynth in the manner of the early 1980s: eight digital oscillators made of "
               "square waves at four footages, six-stage envelopes, one low-pass filter shared by all voices, an LFO, a "
               "chorus, a step-time sequencer and the numbered parameter table of the original panel. 64 programs.")
root = pathlib.Path(__file__).resolve().parents[1]

# (id, name, default, lo, hi, kind, choices, automatable)
params = []


def add(id, name, val, lo=0, hi=1, kind="int", choices=None, auto=True):
    params.append((id, name, val, lo, hi, kind, choices, auto))


def choice(id, name, opts, index=0, auto=True):
    add(id, name, index, 0, len(opts) - 1, "choice", opts, auto)


def onoff(id, name, v=0, auto=True):
    choice(id, name, ["Off", "On"], v, auto)


add("volume", "Volume", 70, 0, 100)                       # parameter 0: the MPC nudges it on every load

# ---- the numbered table, in panel order (numbers 11..84). TABLE below lists (number, index, printed name, group).
TABLE = []


def num(number, id, name, val, lo=0, hi=1, choices=None, label=None, group=""):
    TABLE.append((number, len(params), label or name, group))
    if choices:
        choice(id, name, choices, val)
    else:
        add(id, name, val, lo, hi)


FEET = ("16'", "8'", "4'", "2'")
for d in (1, 2):
    g = "DCO%d" % d
    p = "d%d" % d
    b = 10 * d
    num(b + 1, p + "oct", g + " Octave", 1, choices=["Low", "Mid", "High"], label="OCTAVE", group=g)
    num(b + 2, p + "wave", g + " Wave", 1, choices=["Sqr", "Saw"], label="WAVE", group=g)
    for k, f in enumerate(FEET):
        num(b + 3 + k, "%sf%d" % (p, k), g + " " + f, 1 if (d == 1 and k in (0, 1)) or (d == 2 and k == 1) else 0,
            choices=["Off", "On"], label=f, group=g)
    num(b + 7, p + "level", g + " Level", 31 if d == 1 else 26, 0, 31, label="LEVEL", group=g)
    if d == 1:
        num(18, "mode", "DCO Mode", 0, choices=["Whl", "Dbl"], label="DCO", group="MODE")
num(31, "d2int", "DCO2 Interval", 0, 0, 12, label="INTERVAL", group="DCO2")
num(32, "d2det", "DCO2 Detune", 1, 0, 3, label="DETUNE", group="DCO2")
num(33, "noise", "Noise Level", 0, 0, 15, label="LEVEL", group="NOISE")
num(41, "cutoff", "VCF Cutoff", 60, 0, 99, label="CUTOFF", group="VCF")
num(42, "reso", "VCF Resonance", 3, 0, 15, label="RESO", group="VCF")
num(43, "track", "VCF Kbd Track", 1, choices=["Off", "Half", "Full"], label="TRACK", group="VCF")
num(44, "polar", "VCF Polarity", 0, choices=["Nor", "Inv"], label="POLAR", group="VCF")
num(45, "egint", "VCF EG Int", 7, 0, 15, label="EG INT", group="VCF")
num(46, "trig", "VCF Trigger", 0, choices=["Sgl", "Mlt"], label="TRIG", group="VCF")
num(48, "chorus", "Chorus", 1, choices=["Off", "On"], label="CHORUS", group="CHORUS")

STAGES = (("att", "Attack", "ATTACK"), ("dec", "Decay", "DECAY"), ("bp", "Break Pt", "BREAK P"), ("slp", "Slope", "SLOPE"),
          ("sus", "Sustain", "SUSTAIN"), ("rel", "Release", "RELEASE"))
DEG_DEF = ((0, 18, 26, 16, 24, 10), (0, 20, 22, 18, 20, 10), (0, 17, 14, 16, 8, 12))
for e in range(3):
    for k, (sid, sname, label) in enumerate(STAGES):
        num(51 + 10 * e + k, "e%d%s" % (e + 1, sid), "DEG%d %s" % (e + 1, sname), DEG_DEF[e][k], 0, 31, label=label,
            group="DEG%d" % (e + 1))
num(81, "mgfreq", "MG Frequency", 8, 0, 15, label="FREQ", group="MG")
num(82, "mgdly", "MG Delay", 0, 0, 15, label="DELAY", group="MG")
num(83, "mgdco", "MG DCO", 0, 0, 15, label="DCO", group="MG")
num(84, "mgvcf", "MG VCF", 0, 0, 15, label="VCF", group="MG")
assert len(TABLE) == 47, len(TABLE)

# ---- the front panel
add("bend", "Bend", 2, 0, 12)
add("tune", "Tune", 0, -50, 50)
# ---- ours (the later model's delay, the famous modification knobs, and a few extras), all off by default
add("dmix", "Delay Mix", 0, 0, 100)
add("dtime", "Delay Time", 320, 20, 800)
add("dfb", "Delay Feedbk", 35, 0, 90)
add("dtone", "Delay Tone", 55, 0, 100)
add("modcut", "Mod Cutoff", 0, -99, 99)
add("modres", "Mod Reso", 0, 0, 15)
add("fm", "DCO>VCF FM", 0, 0, 100)
onoff("smooth", "Smooth", 0)
add("drift", "Drift", 0, 0, 100)
add("velf", "Vel>Filter", 0, 0, 100)
add("vell", "Vel>Level", 0, 0, 100)
add("spread", "Spread", 0, 0, 100)
add("drive", "Drive", 0, 0, 100)
add("hiss", "Chorus Hiss", 0, 0, 100)
SOUND = len(params)                                       # programs set the parameters up to here

# ---- the program's number: the last thing a program sets, so that picks leave the keys and the sequencer alone
add("prog", "Program No", 0, 0, 63, "int", auto=False)
# ---- the keys and the sequencer: programs leave these alone
choice("keymode", "Key Mode", ["Poly", "Chord"], 0, auto=False)
onoff("hold", "Hold", 0, auto=False)
onoff("start", "Seq Start", 0, auto=False)
onoff("step", "Seq Step", 0, auto=False)
onoff("write", "Seq Write", 0, auto=False)
onoff("clear", "Seq Clear", 0, auto=False)
onoff("down", "Value Down", 0, auto=False)
onoff("up", "Value Up", 0, auto=False)
for n in range(1, 9):
    onoff("num%d" % n, "Number %d" % n, 0, auto=False)
onoff("progpara", "Prog Para", 0, auto=False)       # on: the number keys pick the program, off: the parameter
add("speed", "Seq Speed", 40, 0, 100)
choice("sync", "Seq Clock", ["Speed", "MPC"], 0)

# ---- which number the display shows, the program's number, and display-only values
choice("sel", "Parameter No", [str(t[0]) for t in TABLE], next(i for i, t in enumerate(TABLE) if t[0] == 41), auto=False)
add("lcd", "Value", 0, 0, 47 * 128 - 1, "int", auto=False)
DISPLAY = len(params)
for k in range(32):
    add("s%d" % k, "Seq Cell %d" % (k + 1), 0, 0, 1023, "int", auto=False)
for d in (1, 2):
    add("wpic%d" % d, "Wave Pic %d" % d, 3 if d == 1 else 2, 0, 31, "int", auto=False)
add("seqinfo", "Seq Info", 0, 0, 65535, "int", auto=False)
NCOL = 48
for e in range(3):
    for c in range(NCOL):
        add("g%d_%d" % (e + 1, c), "Curve%d %d" % (e + 1, c), 0, 0, 32, "int", auto=False)
for c in range(NCOL):
    add("flt%d" % c, "Filt %d" % c, 0, 0, 32, "int", auto=False)

ID = {p[0]: i for i, p in enumerate(params)}
assert len({p[1] for p in params}) == len(params), "two parameters share a name"

# ---- pages: (tab name, function key, sub tab, [(column caption, [parameter ids])])
def deg(e):
    return ("DEG %d" % e, 3, e - 1, [("ATTACK - SLOPE", ["e%datt" % e, "e%ddec" % e, "e%dbp" % e, "e%dslp" % e]),
                                     ("HOLD - END", ["e%dsus" % e, "e%drel" % e])])


def dco(d, sub):
    p = "d%d" % d
    third = ["noise"] if d == 1 else ["d2det"]
    last = "mode" if d == 1 else "d2int"
    return ("DCO %s" % ("I" if d == 1 else "II"), 1, sub,
            [("OSCILLATOR", [p + "oct", p + "wave", p + "level", last]),
             ("FOOTAGE", [p + "f%d" % k for k in range(4)]),
             ("NOISE" if d == 1 else "TUNE", third)])


PAGES = [
    ("KEYTARZ", 0, 0, [("PANEL", ["volume", "bend", "speed", "chorus"]), ("VCF", ["cutoff", "reso", "egint", "noise"]),
                       ("DCO", ["d1level", "d2level", "d2int", "d2det"]), ("DEG 1", ["e1att", "e1dec", "e1sus", "e1rel"])]),
    dco(1, 0), dco(2, 1),
    ("FILTER", 2, 0, [("VCF", ["cutoff", "reso", "egint", "track"]), ("SHAPE", ["polar", "trig", "noise", "chorus"]),
                      ("MG", ["mgfreq", "mgdly", "mgdco", "mgvcf"])]),
    deg(1), deg(2), deg(3),
    ("SEQ", 4, 0, [("SEQUENCER", ["speed", "sync", "bend", "tune"])]),
    ("FX", 5, 0, [("DELAY", ["dmix", "dtime", "dfb", "dtone"]), ("MOD KNOBS", ["modcut", "modres", "fm", "smooth"]),
                  ("FEEL", ["drift", "velf", "vell", "spread"]), ("OUTPUT", ["drive", "hiss", "volume"])]),
]
_on = {i for _, _, _, cols in PAGES for _, ids in cols for i in ids}
_auto = {p[0] for p in params[:SOUND] if p[7]}
assert _auto <= _on, _auto - _on
assert all(len(ids) <= 4 for _, _, _, cols in PAGES for _, ids in cols)


def generate():
    path = root / "plugin.json"
    p = json.loads(path.read_text())
    p.update(version=VERSION, uid=UID, manufacturer="GreasyCratez", category="Synth", author="GreasyCratez",
             url="https://greasy.wtf/cratez", description=DESCRIPTION, license="MIT")
    path.write_text(json.dumps(p, indent=2) + "\n")
    enum = ", ".join("k" + a[0] for a in params)
    src = ["// Written by tools/panel.py: do not edit. The order and the ids are permanent.", "#pragma once",
           '#include "mpc_plugin.h"', "namespace kz {", "enum Param { " + enum + ", Count };",
           "constexpr int kSound = %d, kDisplay = %d, kTableN = %d, kCols = %d;" % (SOUND, DISPLAY, len(TABLE), NCOL),
           "static const int kTable[kTableN] = {%s};" % ", ".join("k" + params[t[1]][0] for t in TABLE),
           "static const int kNumber[kTableN] = {%s};" % ", ".join(str(t[0]) for t in TABLE),
           "inline mpc::Param descriptor(int i) {", "    switch (i) {"]
    for i, (id, name, v, lo, hi, kind, c, auto) in enumerate(params):
        if kind == "choice":
            a = 'mpc::choiceParam("%s","%s",{%s},%s)' % (id, name, ",".join(json.dumps(t) for t in c), v)
        else:
            a = 'mpc::intParam("%s","%s",%d,%d,%d)' % (id, name, lo, hi, v)
        src.append('    case %d: { mpc::Param p = %s; p.automatable = %s; return p; }' % (i, a, "true" if auto else "false"))
    (root / "src/kz_params.h").write_text("\n".join(src + ["    default: return {};", "    }", "}", "}"]) + "\n", newline="\n")
    print("panel: %d parameters (%d sound), %d pages" % (len(params), SOUND, len(PAGES)))


if __name__ == "__main__":
    generate()
