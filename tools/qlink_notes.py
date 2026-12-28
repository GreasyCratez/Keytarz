#!/usr/bin/env python3
"""Turns every Q-Linked parameter of the real library while keys are played (the shared qlink_check plays no notes).
Run after tools/build_all.py:  python tools/qlink_notes.py [parameter name or index ...]"""
import json, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(HERE.parents[1] / "tools"))
import build as sdk_build

exe = HERE / "build" / "qlink_notes.exe"
subprocess.run(sdk_build.find_zig(None) + ["c++", "-O2", "-std=c++17", "-I", str(HERE.parents[1] / "framework"),
               str(HERE / "tools" / "qlink_notes.cpp"), "-o", str(exe)], check=True)
params = json.loads((HERE / "build" / "params.json").read_text(encoding="utf8"))["params"]
by = {p["name"]: p for p in params}
used = {v for page in json.loads((HERE / "skins" / "Q-Links.json").read_text(encoding="utf8"))["Screen Mode Q-Links"]["map"]
        for v in page["Q-Links"].values() if v >= 0}

# the reason a control may not move the sound at every step
ALLOW = {"MG Delay": "delays past the 2 s render sound the same", "Chorus Hiss": "hiss is at most -48 dB, under the render's difference floor",
         "Speed": "an empty sequence plays nothing; probe 'sequencer' times it", "Seq Clock": "same: the sequencer",
         "Smooth": "only changes how a moving control is followed", "VCF Trigger": "heard only with overlapping notes; probe 'triggers' measures it",
         "Mod Cutoff": "an offset on the cutoff: steps past fully open or closed sound the same"}


def value(name, v):
    """'12=0.5' for a parameter: a number from 0 to 1, or the text of a choice."""
    p = by[name]
    return "%d=%.5f" % (p["index"], p["choices"].index(v) / (len(p["choices"]) - 1) if isinstance(v, str) else v)


def around(name):
    """What has to be set before this parameter can be heard."""
    double = {"DCO Mode": "Dbl", "DCO2 Level": 1.0, "DCO2 8'": "On"}
    w = {}
    if name.startswith("DCO2") or name.startswith("DEG2"):
        w.update(double)
    if name.startswith("DEG") or name in ("EG Polarity", "EG Intensity", "Trigger"):
        if name.startswith("DEG3") or not name.startswith("DEG"):
            w.update({"EG Intensity": 1.0, "Cutoff": 0.35})
        m = name[:4] if name.startswith("DEG") else "DEG3"
        w.update({m + " Attack": 0.2, m + " Decay": 0.35, m + " Break Pt": 0.9, m + " Slope": 0.5, m + " Sustain": 0.4, m + " Release": 0.5})
    if name in ("MG Frequency", "MG Delay"):
        w.update({"MG DCO": 0.8, "MG Frequency": 0.6})
    if name in ("MG VCF", "Filter Track", "Resonance", "Noise", "Vel>Filter", "Mod Reso", "Mod Cutoff"):
        w.update({"Cutoff": 0.45})
    if name.startswith("Delay "):
        w.update({"Delay Mix": 0.8, "Delay Feedbk": 0.6})
    if name == "DCO>VCF FM":
        w.update({"Cutoff": 0.4, "Resonance": 0.7})
    w.pop(name, None)
    return {k: v for k, v in w.items() if k in by}


def job(p):
    r = subprocess.run([str(exe), str(HERE / "build" / "native" / "keytarz.dll"), str(p["index"])] +
                       [value(k, v) for k, v in around(p["name"]).items()], capture_output=True, text=True)
    return r.returncode, r.stdout.strip() or "LOOK  %s: no answer (exit %d)" % (p["name"], r.returncode)


todo = [p for p in params if p["index"] in used and (len(sys.argv) < 2 or p["name"] in sys.argv[1:] or str(p["index"]) in sys.argv[1:])]
look = 0
with ThreadPoolExecutor(2) as pool:
    for code, text in pool.map(job, todo):
        why = ALLOW.get(next((k for k in ALLOW if " %s " % k in text), ""))
        print(text + (" (allowed: %s)" % why if code and why else ""), flush=True)
        look += code != 0 and not why
print("qlink_notes: %d of %d to look at" % (look, len(todo)))
sys.exit(1 if look else 0)
