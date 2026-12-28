"""The 64 programs (numbered 11..88 like the original's memory). Writes src/kz_bank.h.

    python tools/bank.py            write the header
    python tools/bank.py --level    first set each program's Volume from build/levels.txt (made by tools/probe.py)
"""
import json
import math
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
import panel  # noqa: E402

TARGET_DB, PEAK_MAX = -19.0, 0.84


def F(f):                       # footages 16' 8' 4' 2' as a string of 0 / 1
    return [int(c) for c in f]


def D1(oct, wave, feet, level=31):
    return dict(d1oct=oct, d1wave=wave, d1level=level, **{"d1f%d" % k: v for k, v in enumerate(F(feet))})


def D2(oct, wave, feet, level=26, interval=0, detune=1):
    return dict(mode=1, d2oct=oct, d2wave=wave, d2level=level, d2int=interval, d2det=detune,
                **{"d2f%d" % k: v for k, v in enumerate(F(feet))})


def V(cut, res=2, eg=0, track=1, noise=0, polar=0, trig=0):
    return dict(cutoff=cut, reso=res, egint=eg, track=track, noise=noise, polar=polar, trig=trig)


def E(n, a, d, bp, s, su, r):
    return {"e%datt" % n: a, "e%ddec" % n: d, "e%dbp" % n: bp, "e%dslp" % n: s, "e%dsus" % n: su, "e%drel" % n: r}


def M(freq=8, delay=0, dco=0, vcf=0):
    return dict(mgfreq=freq, mgdly=delay, mgdco=dco, mgvcf=vcf)


def P(name, *parts, **kw):
    v = {}
    for p in parts:
        v.update(p)
    v.update(kw)
    return (name, v)


ORG = E(1, 0, 0, 31, 0, 31, 4)
ORG2 = E(2, 0, 0, 31, 0, 31, 4)
STR = E(1, 14, 10, 31, 10, 28, 18)
STR2 = E(2, 17, 10, 31, 10, 26, 20)
STRF = E(3, 14, 16, 31, 14, 28, 20)
BRS = E(1, 5, 14, 28, 14, 26, 9)
BRS2 = E(2, 6, 14, 28, 14, 26, 9)
BRF = E(3, 9, 17, 22, 17, 14, 10)
BAS = E(1, 0, 17, 18, 15, 12, 7)
BASF = E(3, 0, 15, 10, 15, 2, 8)
PLK = E(1, 0, 18, 8, 17, 0, 14)
PLK2 = E(2, 0, 16, 8, 17, 0, 12)
PLF = E(3, 0, 16, 8, 17, 0, 12)
BEL = E(1, 0, 22, 14, 22, 0, 22)
BEL2 = E(2, 0, 20, 10, 20, 0, 20)
SWP = E(1, 17, 10, 31, 10, 31, 22)
SWF = E(3, 24, 20, 31, 20, 24, 24)
LED = E(1, 1, 10, 31, 10, 30, 9)
LDF = E(3, 1, 14, 20, 16, 16, 9)

PROGRAMS = [
    # 11-18 strings
    P("Velvet Strings", D1(1, 1, "0110"), D2(1, 1, "0100", 24, 0, 2), V(62, 1, 3, 1), STR, STR2, STRF, M(9, 6, 3, 0), chorus=1),
    P("Night Strings", D1(1, 1, "0100"), D2(2, 1, "0100", 16, 0, 3), V(52, 2, 4, 1), STR, STR2, STRF, M(8, 8, 2, 0)),
    P("Tall Strings", D1(1, 1, "1110"), D2(2, 1, "0010", 14, 0, 2), V(66, 0, 2, 2), STR, STR2, STRF),
    P("Slow Ensemble", D1(1, 1, "0110"), D2(1, 1, "0110", 26, 0, 3), V(48, 3, 6, 1), E(1, 20, 10, 31, 10, 28, 23), E(2, 22, 10, 31, 10, 26, 23),
      E(3, 23, 18, 31, 18, 24, 23)),
    P("Thin Bows", D1(2, 1, "0100"), D2(2, 1, "0010", 20, 0, 1), V(75, 1, 0, 2), STR, STR2, STRF, M(9, 9, 3, 0)),
    P("Low Section", D1(0, 1, "0110"), D2(0, 1, "0100", 28, 0, 2), V(46, 1, 4, 1), STR, STR2, STRF),
    P("Octave Choir", D1(1, 0, "0110"), D2(2, 0, "0100", 20, 0, 2), V(50, 5, 3, 1), STR, STR2, STRF, M(10, 5, 3, 0)),
    P("Silk Machine", D1(1, 1, "0100"), D2(1, 1, "0010", 18, 7, 1), V(56, 3, 5, 1), STR, STR2, STRF),
    # 21-28 brass
    P("Proud Brass", D1(1, 1, "0100"), D2(1, 1, "0100", 28, 0, 1), V(38, 4, 8, 1), BRS, BRS2, BRF, chorus=1),
    P("Horn Stab", D1(1, 1, "0110"), D2(1, 1, "0100", 28, 0, 1), V(30, 4, 11, 1, trig=1), BRS, BRS2, E(3, 3, 14, 12, 14, 8, 8)),
    P("Soft Horns", D1(1, 1, "0100"), D2(1, 1, "0100", 24, 0, 2), V(36, 2, 5, 1), E(1, 11, 10, 31, 10, 26, 13), E(2, 11, 10, 31, 10, 26, 13),
      E(3, 14, 18, 18, 16, 14, 12), M(9, 8, 3, 0)),
    P("Fifth Fanfare", D1(1, 1, "0100"), D2(1, 1, "0100", 26, 7, 1), V(36, 3, 9, 1), BRS, BRS2, BRF),
    P("Low Brass", D1(0, 1, "0100"), D2(0, 1, "0100", 28, 0, 1), V(30, 3, 8, 1), BRS, BRS2, BRF),
    P("Bright Brass", D1(1, 1, "0110"), D2(2, 1, "0100", 22, 0, 1), V(55, 2, 7, 1), BRS, BRS2, BRF),
    P("Reed Section", D1(1, 0, "0100"), D2(1, 1, "0010", 14, 0, 1), V(44, 6, 5, 1), BRS, BRS2, BRF, M(10, 6, 2, 0)),
    P("Swelling Brass", D1(1, 1, "0100"), D2(1, 1, "0100", 26, 0, 2), V(20, 5, 12, 1), E(1, 10, 10, 31, 10, 28, 12), E(2, 10, 10, 31, 10, 28, 12),
      E(3, 18, 18, 26, 18, 18, 12)),
    # 31-38 organs
    P("Full Organ", D1(1, 0, "1111"), V(70, 0), ORG, M(11, 0, 2, 0), chorus=1),
    P("Jazz Organ", D1(1, 0, "1100"), V(64, 0), E(1, 0, 0, 31, 0, 31, 3), M(11, 0, 2, 0)),
    P("Church Pipes", D1(1, 0, "1101"), D2(2, 0, "0101", 14, 7, 0), V(58, 0, 0, 2), E(1, 6, 0, 31, 0, 31, 12), E(2, 6, 0, 31, 0, 31, 12)),
    P("Perc Organ", D1(1, 0, "0110"), D2(2, 0, "0100", 20, 7, 0), V(72, 0), ORG, E(2, 0, 14, 0, 14, 0, 8)),
    P("Drawbar Fizz", D1(1, 1, "1011"), V(68, 2), ORG, chorus=1),
    P("Reed Organ", D1(1, 0, "0101"), D2(1, 1, "0100", 16, 0, 2), V(48, 2, 0, 1), ORG, ORG2, M(10, 0, 1, 0)),
    P("Carnival", D1(2, 0, "0101"), D2(1, 0, "0110", 24, 0, 3), V(66, 0), ORG, ORG2, M(13, 0, 4, 0)),
    P("Soft Flutes", D1(1, 0, "0100"), D2(2, 0, "0100", 10, 0, 1), V(40, 2, 0, 1, noise=3), E(1, 6, 0, 31, 0, 31, 8), E(2, 6, 0, 31, 0, 31, 8),
      E(3, 8, 12, 4, 12, 3, 8), M(10, 7, 3, 0)),
    # 41-48 basses
    P("Solid Bass", D1(0, 1, "0100"), D2(0, 0, "1000", 24, 0, 1), V(28, 5, 9, 1, trig=1), BAS, E(2, 0, 17, 18, 15, 12, 7), BASF, chorus=0),
    P("Square Bass", D1(0, 0, "0100"), V(32, 3, 8, 1, trig=1), BAS, BASF, chorus=0),
    P("Rubber Bass", D1(0, 1, "1100"), V(18, 11, 10, 1, trig=1), BAS, BASF, chorus=0),
    P("Sub Floor", D1(0, 0, "1000"), D2(0, 0, "0100", 14, 0, 0), V(38, 1, 3, 1), BAS, E(2, 0, 16, 12, 14, 6, 7), BASF, chorus=0),
    P("Picked Bass", D1(0, 1, "0110"), V(34, 6, 8, 1, trig=1), PLK, PLF, chorus=1),
    P("Acid Strap", D1(0, 1, "0100"), V(22, 14, 9, 1, trig=1), BAS, E(3, 0, 13, 5, 13, 0, 6), chorus=0),
    P("Octave Bass", D1(0, 1, "1010"), V(32, 6, 8, 1, trig=1), BAS, BASF, chorus=0),
    P("Funk Thumb", D1(0, 0, "0110"), D2(1, 1, "0100", 12, 0, 1), V(30, 9, 11, 1, trig=1), BAS, PLK2, E(3, 0, 11, 6, 12, 2, 6), chorus=0),
    # 51-58 clav and keys
    P("Strap Clav", D1(1, 0, "0101"), D2(1, 1, "0001", 14, 0, 1), V(55, 4, 7, 2, trig=1), PLK, PLK2, E(3, 0, 13, 8, 14, 0, 10), chorus=1),
    P("Wah Clav", D1(1, 0, "0110"), V(36, 12, 10, 1, trig=1), PLK, E(3, 0, 14, 4, 14, 0, 8)),
    P("Harpsi", D1(1, 1, "0111"), V(72, 1, 3, 2, trig=1), E(1, 0, 19, 12, 18, 0, 10), PLF),
    P("Toy Piano", D1(2, 0, "0110"), V(62, 2, 4, 1, trig=1), PLK, PLF),
    P("Digital Piano", D1(1, 1, "0100"), D2(2, 0, "0100", 16, 0, 1), V(46, 1, 7, 2, trig=1), E(1, 0, 22, 16, 21, 0, 12), PLK2,
      E(3, 0, 20, 12, 20, 0, 12)),
    P("Koto Pick", D1(1, 0, "0011"), V(58, 3, 6, 2, trig=1), E(1, 0, 17, 6, 17, 0, 14), PLF),
    P("Marimba Box", D1(1, 0, "1000"), D2(2, 0, "0010", 18, 7, 0), V(50, 3, 5, 2, trig=1), E(1, 0, 15, 4, 15, 0, 12), E(2, 0, 10, 0, 10, 0, 8), PLF, chorus=1),
    P("Pizzicato", D1(1, 1, "0100"), D2(1, 1, "0100", 26, 0, 2), V(34, 2, 9, 2, trig=1), E(1, 0, 13, 0, 13, 0, 10), E(2, 0, 13, 0, 13, 0, 10), E(3, 0, 13, 0, 13, 0, 10)),
    # 61-68 glass and bells
    P("Glass Bells", D1(2, 0, "0100"), D2(2, 0, "0100", 22, 7, 1), V(72, 1, 3, 1), BEL, BEL2, E(3, 0, 20, 10, 20, 0, 20)),
    P("Ice Chimes", D1(2, 0, "0011"), D2(2, 0, "0001", 20, 5, 2), V(80, 0), BEL, BEL2),
    P("Music Box", D1(2, 0, "0110"), D2(2, 1, "0010", 14, 12, 0), V(66, 2, 4, 2), E(1, 0, 19, 6, 19, 0, 17), E(2, 0, 14, 0, 14, 0, 12), PLF),
    P("Crystal Pad", D1(2, 1, "0100"), D2(2, 0, "0010", 18, 0, 3), V(58, 6, 6, 1), SWP, STR2, SWF, M(6, 0, 0, 2), chorus=1),
    P("Tubular", D1(1, 0, "1010"), D2(2, 0, "0100", 22, 6, 1), V(54, 3, 4, 2), BEL, BEL2, E(3, 0, 22, 16, 22, 0, 22)),
    P("Frost Keys", D1(1, 1, "0001"), D2(1, 0, "1000", 18, 0, 0), V(64, 2, 5, 2), E(1, 0, 20, 20, 18, 8, 16), E(2, 2, 18, 18, 18, 6, 16), BRF),
    P("Glass Organ", D1(2, 0, "0101"), D2(2, 0, "0010", 18, 12, 2), V(76, 1), E(1, 3, 0, 31, 0, 31, 14), E(2, 3, 0, 31, 0, 31, 14), M(9, 0, 2, 0)),
    P("Wind Bells", D1(2, 0, "0100"), D2(2, 0, "0001", 16, 11, 3), V(68, 4, 3, 1, noise=2), BEL, BEL2, E(3, 0, 20, 10, 20, 0, 20), M(5, 0, 2, 3)),
    # 71-78 sweeps and pads
    P("Slow Sweep", D1(1, 1, "0110"), D2(1, 1, "0100", 26, 0, 2), V(14, 10, 12, 1), SWP, STR2, SWF, chorus=1),
    P("Falling Glass", D1(1, 1, "0100"), D2(2, 0, "0100", 18, 0, 2), V(74, 10, 9, 1, polar=1), SWP, STR2, E(3, 20, 24, 31, 22, 12, 22)),
    P("Deep Pad", D1(0, 1, "0100"), D2(1, 1, "0100", 22, 0, 3), V(36, 3, 6, 1), SWP, STR2, SWF, M(5, 10, 0, 2)),
    P("Vowel Pad", D1(1, 0, "0110"), D2(1, 0, "0100", 24, 0, 2), V(34, 13, 5, 1), SWP, STR2, SWF, M(4, 0, 0, 3)),
    P("Northern Lights", D1(1, 1, "0100"), D2(2, 1, "0010", 14, 7, 3), V(40, 8, 7, 1), SWP, STR2, SWF, M(3, 0, 0, 4), dmix=22, dtime=410, dfb=45),
    P("Motion Pad", D1(1, 1, "1100"), D2(1, 0, "0100", 22, 0, 2), V(30, 9, 6, 1), SWP, STR2, SWF, M(11, 0, 0, 5)),
    P("Warm Blanket", D1(1, 1, "0100"), D2(1, 1, "1000", 20, 0, 2), V(32, 1, 4, 1), SWP, STR2, SWF),
    P("Reverse Tide", D1(1, 1, "0110"), D2(1, 1, "0100", 26, 0, 2), V(34, 7, 9, 1, polar=1), E(1, 22, 6, 31, 6, 28, 18), STR2, E(3, 26, 10, 31, 10, 20, 18)),
    # 81-88 leads and effects
    P("Strap Lead", D1(1, 1, "0110"), D2(1, 1, "0100", 26, 0, 2), V(52, 5, 6, 2, trig=1), LED, E(2, 1, 10, 31, 10, 30, 9), LDF, M(10, 6, 3, 0), bend=12,
      chorus=1),
    P("Solo Square", D1(1, 0, "0100"), D2(2, 0, "0100", 14, 0, 2), V(56, 4, 4, 2, trig=1), LED, E(2, 1, 10, 31, 10, 30, 9), LDF, M(10, 8, 4, 0)),
    P("Fifth Lead", D1(1, 1, "0100"), D2(1, 1, "0100", 26, 7, 1), V(48, 7, 8, 2, trig=1), LED, E(2, 1, 10, 31, 10, 30, 9), LDF, M(10, 0, 0, 0), dmix=18,
      dtime=330, dfb=35),
    P("Nasal Hero", D1(1, 1, "0001"), D2(1, 1, "0100", 26, 0, 1), V(46, 12, 7, 2, trig=1), LED, E(2, 1, 10, 31, 10, 30, 9), LDF, M(10, 4, 3, 0)),
    P("Arcade Blip", D1(2, 0, "0100"), V(70, 9, 10, 2, trig=1), E(1, 0, 20, 14, 18, 0, 8), E(3, 0, 16, 0, 16, 0, 8), M(13, 0, 0, 6), chorus=0),
    P("Siren Call", D1(1, 1, "0100"), D2(1, 1, "0100", 26, 0, 3), V(56, 6, 3, 1), LED, E(2, 1, 10, 31, 10, 30, 9), M(3, 0, 10, 0)),
    P("Surf Wind", D1(1, 0, "0000", 0), V(58, 8, 8, 0, noise=15), E(1, 14, 10, 31, 10, 26, 24), E(3, 24, 20, 20, 20, 8, 24), M(3, 0, 0, 9), chorus=1),
    P("Radio Static", D1(1, 1, "1001"), D2(2, 1, "0001", 22, 1, 3), V(50, 12, 6, 0, noise=6), LED, E(2, 1, 10, 31, 10, 30, 9), BRF, M(14, 0, 5, 8),
      drive=35),
]
assert len(PROGRAMS) == 64
assert len({n for n, _ in PROGRAMS}) == 64


def main():
    levels_file = root / "tools/bank_levels.json"
    levels = json.loads(levels_file.read_text()) if levels_file.exists() else {}
    if "--level" in sys.argv:
        for line in (root / "build/levels.txt").read_text().splitlines():
            parts = line.split("\t")
            if len(parts) < 4 or parts[0] != "LEVEL":
                continue
            name, rms, peak = parts[1], float(parts[2]), float(parts[3])
            now = levels.get(name, 70)
            db = min(TARGET_DB - rms, 20 * math.log10(PEAK_MAX / max(peak, 1e-6)))
            levels[name] = int(round(max(10, min(100, now * 10 ** (db / 40.0)))))        # volume is a square law
        levels_file.write_text(json.dumps(levels, indent=1) + "\n")
    out = ["// Written by tools/bank.py: do not edit.", "#pragma once", '#include "kz_params.h"', "namespace kz {",
           "struct BankValue { int id; float value; };", "struct BankProgram { const char* name; int count; BankValue values[72]; };",
           "static const BankProgram factoryBank[] = {"]
    for name, v in PROGRAMS:
        v = dict(v)
        if name in levels:
            v["volume"] = levels[name]
        for k, x in v.items():
            _, _, _, lo, hi, _, _, _ = panel.params[panel.ID[k]]
            assert lo <= x <= hi, (name, k, x)
        assert len(v) <= 72 and len(name) <= 24, name
        items = ", ".join("{k%s, %d}" % (k, x) for k, x in v.items())
        out.append('    {"%s", %d, {%s}},' % (name, len(v), items))
    out += ["};", "}"]
    (root / "src/kz_bank.h").write_text("\n".join(out) + "\n", newline="\n")
    print("bank: %d programs%s" % (len(PROGRAMS), "" if levels else " (not levelled yet)"))


if __name__ == "__main__":
    main()
