"""The bench: eighteen things to strike, a pegged barrel in its well, and aluminium panels. Original work, of no maker's design.
blender -b --factory-startup -P art/bench.py -- output_folder [quick] [bench|barrel|pegs|lever]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 790, y downwards. A unit here is 100 of those.
W, H = 1100, 790
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
PANELS = [(14, 264, 610, 116), (632, 264, 158, 116), (826, 388, 260, 272), (14, 668, 222, 114), (244, 668, 222, 114), (474, 668, 380, 114), (862, 668, 224, 114)]
IVORY = [(838, 566, 112, 26), (962, 566, 112, 26), (838, 596, 112, 26), (962, 596, 112, 26)]
WELL = (14, 388, 802, 272); MIDDLE = 543; R = 1.14; ENDS = (34, 798)          # the barrel lies across the well: plugin/Editor.h has the same numbers

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); i = t.nodes.new("ShaderNodeObjectInfo"); a = t.nodes.new("ShaderNodeVectorMath"); a.operation = "ADD"; t.links.new(c.outputs["Object"], a.inputs[0]); t.links.new(i.outputs["Location"], a.inputs[1]); t.links.new(a.outputs[0], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m
def lying(name, profile, mat, x, y, z, turn=0, n=128):
    """Turned on a lathe, then laid along x. profile: (radius, how far along from its middle)."""
    o = lathe(name, [(r, a, 0) for r, a in profile], mat, at(x, y, z), n); o.rotation_euler = (0, TAU / 4, math.radians(turn)); return o
def rod(p, q, r, mat):
    p, q = Vector(p), Vector(q); o = lathe("rod", [(r, 0, 0), (r, (q - p).length, 0)], mat, p, 12); o.rotation_euler = (q - p).to_track_quat("Z", "Y").to_euler(); return o
def ring(x, y, z, big, small, mat, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(location=at(x, y, z), major_radius=big, minor_radius=small, major_segments=128, minor_segments=12, rotation=rot); o = C.object; o.data.materials.append(mat); [setattr(q, "use_smooth", True) for q in o.data.polygons]; return o
def ball(x, y, z, size, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=1, location=at(x, y, z), segments=96, ring_count=48); o = C.object; o.scale = size; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); o.data.materials.append(mat); [setattr(q, "use_smooth", True) for q in o.data.polygons]; return o
def cut(o, size, x, y, z, turn=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at(x, y, z)); c = C.object; c.scale = size; c.rotation_euler.z = turn; c.hide_render = True; m = o.modifiers.new("cut", "BOOLEAN"); m.object = c; m.operation = "DIFFERENCE"; m.solver = "EXACT"

def things():
    """In the order in which they are laid out: two rows of nine."""
    place = lambda i: (14 + 119.2 * (i % 9) + 59, 42 + 108 * (i // 9) + 45)
    hide = lambda n, c, s=3: worn(material(n, c, .62), .15, s, .72); shell = wood("shell", (.10, .035, .012), (.24, .10, .035), (4, 4), .3); pale = wood("pale", (.36, .20, .09), (.56, .35, .17), (4, 4), .2); rope = material("rope", (.50, .38, .20), .9); iron = worn(material("iron", (.14, .135, .13), .4, .9), .2, 5, .6); steel = material("steel", (.55, .56, .57), .25, 1); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6); dark = material("dark", (.008, .006, .005), .9); cord = material("cord", (.42, .05, .035), .85)
    def drum(i, skin, body, r=.37, high=.42, hoop=None, knobs=0, tacks=0):
        x, y = place(i); lathe("shell", [(r * .92, 0, 0), (r, .06, 0), (r, high - .03, 0), (r * .985, high, 0), (r * .93, high + .012, 0), (r * .90, high - .01, 0)], body, at(x, y), 192, lid=False); lathe("skin", [(r * .935, high - .02, 0), (r * .92, high + .012, 0), (r * .86, high + .018, 0), (.004, high + .018, 0)], skin, at(x, y), 192)
        if hoop: ring(x, y, high - .05, r * 1.0, .020, hoop)
        for q in range(knobs): a = q * TAU / knobs + .2; o = lathe("peg", [(.030, 0, 0), (.026, .12, 0), (.018, .13, 0), (.004, .13, 0)], pale, (X(x) + r * .97 * math.cos(a), Y(y) + r * .97 * math.sin(a), high - .13), 24); o.rotation_euler = (0, math.radians(62), a)
        for q in range(tacks): a = q * TAU / tacks; ball(x + 100 * r * .962 * math.cos(a), y - 100 * r * .962 * math.sin(a), high + .004, (.012, .012, .008), brass)
    drum(0, hide("hide0", (.50, .36, .21), 4), shell, .36, .55, rope, 12); drum(1, hide("hide1", (.60, .50, .36)), shell, .355, .45, iron, 6); drum(2, hide("hide2", (.66, .56, .42), 2.4), shell, .355, .45, iron, 6); drum(3, hide("hide3", (.70, .62, .49), 3.4), shell, .355, .45, iron, 6); drum(5, hide("hide5", (.74, .67, .54), 2), pale, .37, .16, None, 0, 20)
    # A talking drum, on its side, laced from head to head.
    x, y = place(4); lying("waist", [(.20, -.44), (.17, -.34), (.10, -.12), (.09, 0), (.10, .12), (.17, .34), (.20, .44)], shell, x, y, .27); skin = hide("hide4", (.58, .45, .28))
    for s in (-1, 1): lying("head", [(.20, .40 * s), (.235, .43 * s), (.24, .46 * s), (.20, .485 * s), (.004, .487 * s)][::1 if s > 0 else -1] if s > 0 else [(.004, -.487), (.20, -.485), (.24, -.46), (.235, -.43), (.20, -.40)], skin, x, y, .27); ring(x + 43 * s, y, .27, .235, .016, rope, (0, TAU / 4, 0))
    for q in range(22): a = q * TAU / 22; b = a + TAU / 44 * (1 if q % 2 else -1); rod((X(x) - .43, Y(y) + .235 * math.sin(a), .27 + .235 * math.cos(a)), (X(x) + .43, Y(y) + .235 * math.sin(b), .27 + .235 * math.cos(b)), .008, rope)
    # Claves, a wood block, a slit drum.
    x, y = place(6); rose = wood("rose", (.13, .025, .010), (.30, .075, .028), (1.2, 14), .5, .3)
    for s, z in ((-1, .09), (1, .10)): lying("clave", [(.004, -.49), (.05, -.488), (.074, -.465), (.076, 0), (.074, .465), (.05, .488), (.004, .49)], rose, x + s, y + 9.5 * s, z, 5 * s)
    x, y = place(7); oak = wood("oak", (.30, .15, .055), (.50, .29, .12), (1, 12), .35, .35); o = block((.88, .40, .34), at(x, y, .17), oak, .035); cut(o, (.72, .035, .30), x, y + 9, .30); cut(o, (.72, .035, .30), x, y - 9, .30)
    x, y = place(8); log = wood("log", (.07, .028, .012), (.19, .085, .036), (.8, 10), .15, .5); o = lying("log", [(.004, -.50), (.15, -.50), (.185, -.485), (.19, 0), (.185, .485), (.15, .50), (.004, .50)], log, x, y, .19); o.modifiers.clear(); cut(o, (.58, .026, .4), x, y, .36); [cut(o, (.030, .19, .4), x + 29 * s, y, .36) for s in (-1, 1)]; end = wood("end", (.32, .17, .08), (.50, .30, .15), (8, 8))
    # Five temple blocks, lacquered.
    lacquer = worn(material("lacquer", (.36, .022, .012), .22, coat=.8), .10, 2.5, .7); gold = material("gold", (.72, .48, .14), .3, 1)
    for i, t in ((9, 280), (10, 336), (11, 420), (12, 504), (13, 630)):
        x, y = place(i); w = (92 - 32 * math.log2(t / 280)) / 100; o = ball(x, y, .30 * w / .92 + .02, (w / 2, w * .40, w * .34), lacquer); cut(o, (w * .86, w * .055, 1), x, y + 14 * w, .5); [cut(o, (w * .13, w * .13, 1), x + 37 * w * s, y + 14 * w, .5, .78) for s in (-1, 1)]
        for s in (-1, 1): lathe("eye", [(w * .055, 0, 0), (w * .05, .018, 0), (.004, .024, 0)], gold, at(x + 19 * w * s, y - 13 * w, .30 * w / .92 + .02 + w * .34 * math.sqrt(1 - .38 ** 2 - .325 ** 2) - .006), 32)
    # A piece of a door, with its panels and knob.
    x, y = place(14); paint = worn(material("paint", (.055, .13, .085), .32, coat=.3), .15, 2, .75); block((.84, .68, .10), at(x, y, .05), paint, .012)
    for s in (-1, 1): flat("mould", [box(x + 19 * s - 15, y - 28, 30, 56, 1), box(x + 19 * s - 12, y - 25, 24, 50, 1)], .11, .05, .012, paint); block((.19, .44, .05), at(x + 19 * s, y, .10), paint, .02)
    lathe("knob", [(.05, 0, 0), (.05, .02, 0), (.022, .03, 0), (.022, .08, 0), (.045, .11, 0), (.048, .14, 0), (.03, .165, 0), (.004, .17, 0)], brass, at(x + 38, y + 4, .10), 48)
    # Castanets, two halves of a coconut, and a tin.
    x, y = place(15); ebony = material("ebony", (.022, .012, .009), .22, coat=.7)
    for s in (-1, 1): o = ball(x + 21 * s, y + 3, .09, (.20, .22, .13), ebony); lathe("lip", [(.10, 0, 0), (.09, .02, 0), (.004, .02, 0)], ebony, at(x + 21 * s, y - 17, .06), 32)
    for s in (-1, 1): ring(x + 13 * s, y - 20, .10, .10, .014, cord, (.3 * s, .25, 0))
    rod(at(x - 6, y - 20, .12), at(x + 6, y - 20, .12), .014, cord)
    x, y = place(16); husk = worn(material("husk", (.16, .075, .032), .85), .1, 14, .35); meat = material("meat", (.78, .74, .64), .55)
    lathe("dome", [(.225, 0, 0), (.225, .04, 0), (.205, .12, 0), (.15, .19, 0), (.07, .225, 0), (.004, .23, 0)], husk, at(x - 23, y), 128); lathe("bowl", [(.12, 0, 0), (.20, .08, 0), (.225, .20, 0), (.222, .215, 0), (.205, .215, 0)], husk, at(x + 23, y), 128, lid=False); lathe("meat", [(.207, .213, 0), (.19, .212, 0), (.175, .15, 0), (.11, .07, 0), (.004, .05, 0)], meat, at(x + 23, y), 128)
    x, y = place(17); plate = worn(material("plate", (.60, .61, .62), .28, 1), .2, 3, .6); label = worn(material("label", (.50, .30, .055), .6), .1, 4, .8)
    lying("tin", [(.004, -.40), (.205, -.40), (.21, -.42), (.228, -.42), (.228, -.40), (.215, -.39), (.215, -.31), (.222, -.30), (.215, -.29), (.215, .29), (.222, .30), (.215, .31), (.215, .39), (.228, .40), (.228, .42), (.21, .42), (.205, .40), (.004, .40)], plate, x, y, .23); lying("label", [(.2175, -.24), (.2185, -.24), (.2185, .24), (.2175, .24)], label, x, y, .23); [lying("stripe", [(.2185, a), (.2195, a), (.2195, a + .03), (.2185, a + .03)], material("stripe", (.30, .02, .015), .6), x, y, .23) for a in (-.21, .18)]

def bench():
    """Everything that stays."""
    rnd = random.Random(1968); case = wood("case", (.022, .0055, .002), (.095, .024, .008), (.3, 4.5), .12); table = wood("table", (.042, .019, .009), (.105, .050, .022), (.22, 5), 0, .55)
    alu = worn(material("alu", (.60, .61, .615), .36, 1, grain=(.35, 60)), .10, .8, .86); steel = material("steel", (.46, .47, .48), .28, 1); slot = material("slot", (.012, .011, .01), .9); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6); ivory = worn(material("ivory", (.72, .64, .47), .3, coat=.4), .1, 1.2, .88); F = .25
    def screw(x, y, z, r=.062, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    block((11.4, .43, .5), at(550, 21, .05), case, .04); block((11.4, 2.24, .2), at(550, 151, -.10), table, .01)
    for y in (96, 150, 204): block((11.4, .010, .012), at(550, y, -.002), slot, .001)
    flat("case", [box(-20, 259, 1140, 560, 1), box(*WELL, 4)], .05, .4, .03, case)
    x, y, w, h = WELL; block((w / 100 + .1, h / 100 + .1, .1), at(x + w / 2, y + h / 2, -2.4), material("bottom", (.02, .008, .004), .8), .01)
    # The barrel's own surface is drawn by the plugin: this one is there for its shadows, its hoops and its axle.
    body = wood("body", (.06, .026, .010), (.13, .058, .023), (.22, 5), .2); mid = (ENDS[0] + ENDS[1]) / 2; half = (ENDS[1] - ENDS[0]) / 200
    lying("body", [(.004, -half), (R, -half), (R, half), (.004, half)], body, mid, MIDDLE, -.95, n=256); lying("axle", [(.13, -4.4), (.13, 4.4)], steel, mid, MIDDLE, -.95)
    for s in (-1, 1): lying("hoop", [(R, -.025), (R + .015, -.02), (R + .015, .02), (R, .025)], brass, mid + s * (half * 100 + 2), MIDDLE, -.95, n=256); block((.10, .5, 1.2), at(mid + s * (half * 100 + 13), MIDDLE, -1.2), case, .03)
    # The rail that carries the hammers, with a plate for each name.
    block((8.02, .35, .30), at(415, 407.5, .20), case, .03)
    for i in range(18): flat("plate", [box(70 + 40 * i + 1.5, 393.5, 37, 28, 2)], .36, .03, .008, ivory)
    for x, y, w, h in PANELS:
        flat("panel", [box(x, y, w, h, 3)], F + .03, .06, .012, alu)
        for u in (x + 9, x + w - 9):
            for v in (y + 9, y + h - 9): screw(u, v, F + .06, .045)
    def frame(x, y, w, h, z, r=3, m=2): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, slot)
    frame(252, 9, 230, 24, .30); frame(940, 17, 120, 9, .30)
    for x, y, w, h in IVORY: flat("key", [box(x, y, w, h, 3)], F + .105, .09, .018, ivory)
    for x, y in ((14, 21), (1086, 21)): screw(x, y, .30, .055, brass)

def staves(n):
    """The skin of the barrel, unrolled and evenly lit: sixteen staves, so that it joins on to itself."""
    w, h = (ENDS[1] - ENDS[0]) / 100, TAU * R; reset(w, h, 1528, n)
    for o in [o for o in C.scene.objects if o.type == "LIGHT"]: bpy.data.objects.remove(o)
    b = next(q for q in C.scene.world.node_tree.nodes if q.type == "BACKGROUND"); b.inputs[0].default_value = (1, 1, 1, 1); b.inputs[1].default_value = 1; rnd = random.Random(5); block((w + 1, h + 1, .02), (0, 0, -.06), material("gap", (.01, .005, .003), .9), .001)
    for i in range(16): t = rnd.uniform(.85, 1.2); o = block((w + .4, h / 16 - .008, .05), (0, 0, 0), wood("stave", (.085 * t, .036 * t, .014 * t), (.215 * t, .098 * t, .038 * t), (.22, 5), 0, .7), .004); o.location = (rnd.uniform(-.1, .1), (i + .5) * h / 16 - h / 2, 0)
    shoot("staves", True)

ANGLES = list(range(-105, 106, 3))
def pegs(n):
    """Each kind of peg as the barrel turns it from below, past the front and over the top. With its shadow on the barrel."""
    for kind, (r, long_) in enumerate(((.062, .15), (.046, .075))):
        reset(.48, .48, 96, n); 
        for o in [o for o in C.scene.objects if o.type == "LIGHT"]: bpy.data.objects.remove(o)
        s = bpy.data.lights.new("sun", "SUN"); s.energy = 3.4; s.angle = .12; s.color = (1, .95, .87); l = bpy.data.objects.new("sun", s); C.collection.objects.link(l); l.rotation_euler = (Vector((0, 0, 0)) - Vector((-3.6, 4.4, 9))).to_track_quat("-Z", "Y").to_euler()
        o = lying("barrel", [(R, -2), (R, 2)], material("m", (.2, .1, .05), .8), W / 2, H / 2, 0, n=512); o.is_shadow_catcher = True
        m = wood("boxwood", ((.55, .36, .16), (.42, .20, .07))[kind], ((.80, .60, .32), (.62, .34, .13))[kind], (20, 20), .3, .4); p = lathe("peg", [(r, R - .02, 0), (r, R + long_ - .03, 0), (r * .85, R + long_ - .008, 0), (r * .5, R + long_, 0), (.004, R + long_, 0)], m, (0, 0, 0), 48)
        for i, a in enumerate(ANGLES): t = math.radians(a); p.rotation_euler = (-t, 0, 0); C.scene.camera.location.y = R * math.sin(t); shoot("peg%d_%02d" % (kind, i), True)

def lever(n):
    """A hammer's tail, that the pegs lift. It hangs from the top of the picture."""
    reset(.6, .6, 240, n); floor(); C.object.location.z = -.12; block((.17, .52, .07), (0, .08, .04), wood("tail", (.30, .17, .075), (.52, .33, .16), (12, 1.2), .3), .02); block((.18, .09, .085), (0, -.15, .04), material("leather", (.30, .035, .02), .8), .02); pin(.022, .02, material("brass", (.62, .42, .16), .3, 1), (0, .0, .07))

if __name__ == "__main__":
    q = "quick" in sys.argv; n = 24 if q else 160; some = [a for a in ("bench", "barrel", "pegs", "lever") if a in sys.argv] or ["bench", "barrel", "pegs", "lever"]
    if "bench" in some: reset(W / 100, H / 100, W * (1 if q else 2), n); bench(); things(); shoot("window", True)
    if "barrel" in some: staves(n // 2)
    if "pegs" in some: pegs(n // 2)
    if "lever" in some: lever(n); shoot("lever", True)
