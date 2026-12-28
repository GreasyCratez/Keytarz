"""Art bake (Blender 5.x), after python tools/panel_paint.py:

    blender -b -P tools/render_plates.py -- --page KEYTARZ [--draft]      (one page a run; the pages are panel.PAGES)

Writes tools/chassis/plate_<page>.png (checked in; the normal MPC build never runs Blender) and chassis/pointer.json.
A dark warm grey-brown plastic body, black glass areas, slim keys, small dark knobs, the joystick and strap pin.
Positions from panel_geom.py; orthographic camera tilted G.TILT degrees, so the skin needs no anchors. All geometry original.
"""
import json
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import panel_geom as G  # noqa: E402

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
DRAFT = "--draft" in ARGS
PAGE = ARGS[ARGS.index("--page") + 1]
OUT = TOOLS / "chassis"
T = math.radians(G.TILT)
ST, CT = math.sin(T), math.cos(T)
Z = 0.30

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 40 if DRAFT else 256
scene.cycles.use_denoising = True
prefs = bpy.context.preferences.addons["cycles"].preferences
for backend in ("OPTIX", "CUDA", "HIP", "METAL"):
    try:
        prefs.compute_device_type = backend
        prefs.refresh_devices()
        if any(dev.type == backend for dev in prefs.devices):
            for dev in prefs.devices:
                dev.use = dev.type == backend
            scene.cycles.device = "GPU"
            break
    except (TypeError, RuntimeError):
        continue
scene.render.resolution_x, scene.render.resolution_y = G.W, G.H
scene.render.resolution_percentage = 100
scene.render.image_settings.color_mode = "RGB"
scene.world = bpy.data.worlds.new("Dim studio")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.17, 0.18, 0.20, 1)
scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.55
scene.view_settings.view_transform = "Standard"
scene.view_settings.look = "None"
scene.view_settings.exposure = 0.30


def wx(px):
    return (px - G.W / 2.0) / G.PPU


def wy(py, z):
    return ((G.H / 2.0 - py) / G.PPU - z * ST) / CT


def srgb(c):
    return tuple(((v / 255.0) / 12.92) if v / 255.0 <= 0.04045 else (((v / 255.0) + 0.055) / 1.055) ** 2.4 for v in c)


def material(name, color, metal=0.0, rough=0.4, coat=0.0, spec=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*color, 1)
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rough
    if coat:
        p.inputs["Coat Weight"].default_value = coat
        p.inputs["Coat Roughness"].default_value = 0.10
    if spec is not None:
        p.inputs["Specular IOR Level"].default_value = spec
    return m


def grain(m, scale, strength):
    nt = m.node_tree
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = scale
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = strength
    bump.inputs["Distance"].default_value = 0.01
    nt.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], nt.nodes["Principled BSDF"].inputs["Normal"])
    return m


PANEL = srgb((80, 74, 68))
black = material("Knob black", (0.012, 0.012, 0.014), 0.0, 0.36, 0.25)
captop = material("Knob cap", (0.011, 0.011, 0.013), 0.0, 0.48, 0.0, 0.35)
collar = material("Collar", (0.78, 0.78, 0.76), 1.0, 0.24)
nickel = material("Nickel", (0.74, 0.74, 0.72), 1.0, 0.24)
rim = material("Window rim", (0.006, 0.006, 0.007), 0.0, 0.28, 0.4)
slot = material("Slot", (0.002, 0.002, 0.003), 0.0, 0.8)
glass = material("Read-out glass", (0.007, 0.006, 0.005), 0.0, 0.45, 0.0, 0.10)      # dark, nearly matte: the skin's values are the light
lens = material("Big display glass", (0.006, 0.006, 0.007), 0.0, 0.45, 0.0, 0.05)
steel = material("Screw", (0.55, 0.55, 0.54), 1.0, 0.34)
base = material("Chassis", (0.010, 0.010, 0.011), 0.0, 0.6)
trim = material("Trim", (0.7, 0.7, 0.68), 1.0, 0.30)


def projected(m, picture, x0, y0, w, h, z, top_only=None, emit=0.0):
    """Project a screen-pixel picture straight down onto a top face at height z. picture covers screen x0, y0, w, h."""
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (G.PPU / w, G.PPU * CT / h, 1)
    mp.inputs["Location"].default_value = ((G.W / 2.0 - x0) / w, 1.0 - (G.H / 2.0 - y0) / h + z * ST * G.PPU / h, 0)
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(str(OUT / picture))
    tex.extension = "EXTEND"
    tex.interpolation = "Cubic"
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], tex.inputs["Vector"])
    out = tex.outputs["Color"]
    if top_only is not None:                       # the walls stay the plain colour
        sep = nt.nodes.new("ShaderNodeSeparateXYZ")
        top = nt.nodes.new("ShaderNodeMapRange")
        top.inputs["From Min"].default_value, top.inputs["From Max"].default_value = 0.55, 0.90
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.inputs["A"].default_value = (*top_only, 1)
        nt.links.new(geo.outputs["Normal"], sep.inputs["Vector"])
        nt.links.new(sep.outputs["Z"], top.inputs["Value"])
        nt.links.new(top.outputs["Result"], mix.inputs["Factor"])
        nt.links.new(out, mix.inputs["B"])
        out = mix.outputs["Result"]
    nt.links.new(out, bsdf.inputs["Base Color"])
    if emit:
        nt.links.new(out, bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = emit
    return m


def finish(o, name, mat, bevel=0.0, segments=4):
    o.name = name
    o.data.materials.append(mat)
    if bevel:
        mod = o.modifiers.new("Rolled edge", "BEVEL")
        mod.width, mod.segments = bevel, segments
        normal = o.modifiers.new("Machined normals", "WEIGHTED_NORMAL")
        normal.keep_sharp = True
    return o


def box(name, loc, dims, mat, bevel=0.03, segments=4):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.object
    o.dimensions = dims
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(o, name, mat, bevel, segments)


def slab(name, x0, y0, x1, y1, z1, h, mat, bevel=0.03, segments=4):
    """A box whose TOP face covers the screen rectangle x0 y0 x1 y1 when its top is at height z1."""
    ya, yb = wy(y0, z1), wy(y1, z1)
    return box(name, (wx((x0 + x1) / 2.0), (ya + yb) / 2.0, z1 - h / 2.0), ((x1 - x0) / G.PPU, ya - yb, h), mat, bevel, segments)


def lathe(name, x, y, z0, profile, mat, flutes=0, depth=0.0, seg=240):
    """A turned part from (z, r, flute weight) rings; flutes > 0 cuts that many grooves where the weight is 1."""
    bm = bmesh.new()
    loops = []
    for zf, rf, kw in profile:
        loop = []
        for i in range(seg):
            a = i * math.tau / seg
            g = (0.5 - 0.5 * math.cos(flutes * a)) ** 1.6 if flutes else 0.0
            r = rf * (1.0 - depth * kw * g)
            loop.append(bm.verts.new((r * math.cos(a), r * math.sin(a), zf)))
        loops.append(loop)
    for la, lb in zip(loops, loops[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            bm.faces.new((la[i], la[j], lb[j], lb[i]))
    bm.faces.new(loops[-1])
    bm.faces.new(list(reversed(loops[0])))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for f in me.polygons:
        f.use_smooth = len(f.vertices) == 4
    o = bpy.data.objects.new(name, me)
    o.location = (x, y, z0)
    scene.collection.objects.link(o)
    me.materials.append(mat)
    return o


def area(name, loc, power, color, size, height, aim=(0, 0, 0.3)):
    bpy.ops.object.light_add(type="AREA", location=loc)
    o = bpy.context.object
    o.name = name
    o.rotation_euler = (Vector(aim) - o.location).to_track_quat("-Z", "Y").to_euler()
    o.data.energy, o.data.color = power, color
    o.data.shape = "RECTANGLE"
    o.data.size, o.data.size_y = size, height


R, KH = G.KNOB_R / G.PPU, 0.24
ZG = Z + 0.045                 # top of a black glass area


def knob(px, py, z, r=R, h=KH):
    x, y = wx(px), wy(py, z)
    lathe("Knob skirt", x, y, z, [(0, 0.97 * r, 0), (0.03 * h, r, 0), (0.12 * h, r, 0), (0.18 * h, 0.90 * r, 0), (0.22 * h, 0.84 * r, 0)], black)
    lathe("Knob grip", x, y, z, [(0.20 * h, 0.82 * r, 0), (0.25 * h, 0.82 * r, 1), (0.90 * h, 0.76 * r, 1), (0.95 * h, 0.75 * r, 0)],
          black, flutes=26, depth=0.07, seg=312)
    lathe("Knob cap", x, y, z, [(0.94 * h, 0.75 * r, 0), (1.0 * h, 0.71 * r, 0), (1.02 * h, 0.55 * r, 0), (1.0 * h, 0.02 * r, 0)], captop)


def window(q, z, rimw=3):
    x0, y0, x1, y1 = q
    w = rimw
    for a in ((x0 - w, y0 - w, x1 + w, y0), (x0 - w, y1, x1 + w, y1 + w), (x0 - w, y0 - w, x0, y1 + w), (x1, y0 - w, x1 + w, y1 + w)):
        slab("Rim", *a, z + 0.030, 0.05, rim, 0.010, 3)


def cap(q, z, mat, h=0.09):
    slab("Key", *q, z + h, h + 0.02, mat, 0.028, 4)


def joystick():
    cx = (G.JOY[0] + G.JOY[2]) / 2
    x, y = wx(cx), wy(173, ZG)
    r = 0.31
    lathe("Boot", x, y, ZG, [(0, r, 0), (0.03, r, 0), (0.07, 0.86 * r, 0), (0.09, 0.62 * r, 0), (0.13, 0.55 * r, 0), (0.16, 0.34 * r, 0)], black)
    lathe("Stick", x, y, ZG, [(0.14, 0.09, 0), (0.42, 0.075, 0)], nickel, seg=48)
    lathe("Grip", x, y, ZG, [(0.38, 0.10, 0), (0.41, 0.19, 0), (0.49, 0.21, 1), (0.55, 0.19, 1), (0.585, 0.12, 0), (0.60, 0.02, 0)],
          black, flutes=18, depth=0.05, seg=216)
    lathe("Strap pin", wx(cx), wy(592, ZG), ZG, [(0, 0.12, 0), (0.03, 0.12, 0), (0.05, 0.06, 0), (0.11, 0.055, 0), (0.13, 0.13, 0), (0.17, 0.12, 0), (0.19, 0.02, 0)], nickel, seg=64)


# ---- the instrument -------------------------------------------------------------------------------------------------
NAME = G.SLUG[PAGE]
glass_rects = json.loads((OUT / "glass.json").read_text())[NAME]
slab("Chassis", -120, -120, G.W + 120, G.H + 160, 0.10, 0.4, base, 0)
plastic = grain(projected(material("Plastic", PANEL, 0.0, 0.50, 0.0, 0.30), "print_%s.png" % NAME, 0, 0, G.W, G.H, Z, top_only=PANEL), 260.0, 0.16)
slab("Body", 1, 1, G.W - 1, G.H - 1, Z, 0.30, plastic, 0.09, 6)
gm = projected(material("Black glass", (0.006, 0.006, 0.007), 0.0, 0.30, 0.0, 0.14), "print_%s.png" % NAME, 0, 0, G.W, G.H, ZG, top_only=(0.004, 0.004, 0.005))
rects = list(glass_rects) + ([G.JOY] if PAGE == "KEYTARZ" else [])
for q in rects:
    slab("Glass", *q, ZG, 0.07, gm, 0.022, 4)

offwhite = material("Key white", srgb((226, 220, 204)), 0.0, 0.36, 0.2)
teal = material("Key teal", srgb((30, 156, 162)), 0.0, 0.38, 0.2)
keyblack = material("Key black", (0.012, 0.012, 0.013), 0.0, 0.34, 0.25)
red = material("Key red", srgb((190, 42, 34)), 0.0, 0.34, 0.2)


def keycap(name, q, z):
    a, b, c, e = q
    cx = (a + c) / 2
    half = 17 if name.startswith("num") else 9
    mat = red if name == "write" else teal if name == "start" or name.startswith("num") else offwhite
    cap((cx - half, b + 4, cx + half, b + (36 if name.startswith("num") else 38)), z, mat)


if PAGE == "KEYTARZ":
    joystick()
    for k, (q, _) in G.KEYS1.items():
        keycap(k, q, Z)
    vx, vy = G.VOLUME_AT
    knob(vx, vy, Z, 0.24, 0.30)
for pid, cell, c, r in G.cells(PAGE):
    p = G.parts(PAGE, cell)
    knob(*p["knob"], ZG)
    window(p["window"], ZG, 2)
window((G.DISPLAY["prog"][0], G.DISPLAY["prog"][1], G.DISPLAY["lcd"][2], G.DISPLAY["lcd"][3]), ZG, 4)
if PAGE in G.WELL_AT:
    window(G.WELL_AT[PAGE], ZG, 4)
if PAGE == "SEQ":
    for k, ((a, b, c, e), _) in G.SEQ_KEYS.items():
        cap(((a + c) / 2 - 26, b + 5, (a + c) / 2 + 26, b + 33), ZG, red if k in ("write", "clear") else teal if k == "start" else offwhite)

area("Key softbox", (-8, 6, 15), 1150, (1.0, 0.98, 0.95), 9, 6)
area("Front fill", (2, -12, 9), 420, (1.0, 0.99, 0.97), 14, 4)
area("Right edge", (12, 2, 7), 380, (0.80, 0.90, 1.0), 4, 8)
area("Back strip", (0, 10, 7), 340, (1.0, 0.95, 0.88), 13, 1.2)

bpy.ops.object.camera_add(location=(0, -ST * 40, CT * 40), rotation=(T, 0, 0))
cam = bpy.context.object
cam.data.type = "ORTHO"
cam.data.ortho_scale = G.W / G.PPU
cam.data.clip_end = 500
scene.camera = cam

(OUT / "pointer.json").write_text(json.dumps(dict(dy=round(-KH * 1.02 * ST * G.PPU, 2), rx=round(R * 0.72 * G.PPU, 2),
                                                  ry=round(R * 0.72 * CT * G.PPU, 2)), indent=1) + "\n")
scene.render.filepath = str(OUT / (("draft_%s.png" if DRAFT else "plate_%s.png") % NAME))
bpy.ops.render.render(write_still=True)
