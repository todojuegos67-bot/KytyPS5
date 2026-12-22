#!/usr/bin/env python3
# (lanzador-fx) Off-line test of the launcher's ambience shaders: runs the text between //>>>FXBODY and //<<<FXBODY of
# src/port/ds-fog-fx.inc on OpenGL (any driver; llvmpipe is enough) through the same passes as the launcher and writes
# a PNG. The body is the common subset of HLSL and GLSL; only the declarations and the entry points differ.
#   python3 prueba.py <ds-fog-fx.inc> <fondo-launcher.jpg> <out.png> [W H time level intensity]
# (lanzador-fx3) The sky is taken out of the art's copy, and its clouds' tile made, by the launcher's own code
# (ds-fog-fx-cielo.inc, built here with g++ through cielo.cpp). --sin-nubes: KYTY_LANZADOR_NUBES=0. --cielo: also writes
# <out>.frente.png (what stands in front, over flat green and flat white: halos would show). --cielo-fijo=v: a flat sky
# of that grey instead of the clouds. --medir-cielo=t0,dt,n: the sky's optical flow, and what changes outside of it.
# (lanzador-fx2) The fires: the painted flames are taken out of the copy of the art and the fires' atlas is made by the
# launcher's own code (ds-fog-fx-fuego.inc, built here with g++ through fuego.cpp). --sin-fuego: the art as it is, no
# fires. --secuencia=t0,dt,n,dir: n frames from t0, dt apart, written as dir/f0000.png...; --recorte=x,y,w,h[,s]: only
# that part of the window (scaled s times); --fps=N: the frames' times also step the fog and the bloom as the launcher
# would at N Hz (the "every" of the level).
import math, os, re, time, subprocess, sys, tempfile
import moderngl, numpy as np
from PIL import Image

FLAGS = [a for a in sys.argv if a.startswith("--")]
sys.argv = [a for a in sys.argv if not a.startswith("--")]
inc, art_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
W, H = (int(sys.argv[4]), int(sys.argv[5])) if len(sys.argv) > 5 else (1920, 1080)
T = float(sys.argv[6]) if len(sys.argv) > 6 else 12.0
LEVEL = int(sys.argv[7]) if len(sys.argv) > 7 else 3
INTENSITY = float(sys.argv[8]) if len(sys.argv) > 8 else 1.0
body = re.search(r"//>>>FXBODY(.*?)//<<<FXBODY", open(inc, encoding="utf-8").read(), re.S).group(1)
body = body.replace(')HLSL"\nR"HLSL(', "") # (the literal is in pieces)

PRE = """#version 450
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define frac fract
#define lerp mix
#define fmod mod
#define atan2 atan
#define saturate(x) clamp(x, 0.0, 1.0)
#define FX_BRANCH
uniform vec4 res, scr, img, torch[4], par, srcp, cld, fireA[4], fireB[4], fireC[4], fxp, spk, sky2, fgp, dus;
uniform sampler2D tNoise, tArt, tLow, tBloom, tFire, tCloud, tSky, tPlane, tFogA, tFogB;
#define TEXN(uv) textureLod(tNoise, vec2((uv).x, 1.0 - (uv).y), 0.0)
#define TEXA(uv, lod) textureLod(tArt, uv, lod)
#define TEXR(t, uv) textureLod(t, vec2((uv).x, 1.0 - (uv).y), 0.0)
#define TEXF(uv) textureLod(tFire, uv, 0.0)
#define TEXC(uv, lod) textureLod(tCloud, uv, lod)
#define TEXP(uv, lod) textureLod(tPlane, uv, lod).rg
"""
VS_FULL = "#version 450\nvoid main(){ vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); gl_Position = vec4(p * 2.0 - 1.0, 0, 1); }"
def fs(fn):
    return PRE + body + "\nout vec4 o; void main(){ o = %s(vec2(gl_FragCoord.x, res.y - gl_FragCoord.y)); }" % fn
FS_FOG = PRE + body + "\nlayout(location=0) out vec4 oa; layout(location=1) out vec4 ob; layout(location=2) out vec4 oc; void main(){ fogMarch(vec2(gl_FragCoord.x, res.y - gl_FragCoord.y), oa, ob, oc); }"
VS_EMBER = PRE + body + "\nout vec4 vcol; out vec2 vluv; flat out vec4 vext; void main(){ emberVS(float(gl_VertexID), gl_Position, vcol, vluv, vext); }"
FS_EMBER = PRE + body + "\nin vec4 vcol; in vec2 vluv; flat in vec4 vext; out vec4 o; void main(){ o = emberPS(vec2(gl_FragCoord.x, res.y - gl_FragCoord.y), vcol, vluv, vext); }"
BLIT_FS = "#version 450\nuniform sampler2D t; uniform vec4 r; out vec4 o; void main(){ vec2 px = vec2(gl_FragCoord.x, r.w - gl_FragCoord.y); vec2 uv = (px - r.xy) / vec2(r.z, r.z * %f); o = (uv.y < 0.0 || uv.y > 1.0) ? vec4(14, 16, 22, 255) / 255.0 : texture(t, uv); }"

ctx = moderngl.create_standalone_context(backend="egl")
progs = {n: ctx.program(vertex_shader=VS_FULL, fragment_shader=fs(n + "PS")) for n in ("noise", "bright", "down", "up", "sky", "comp")}
progs["fog"] = ctx.program(vertex_shader=VS_FULL, fragment_shader=FS_FOG)
progs["ember"] = ctx.program(vertex_shader=VS_EMBER, fragment_shader=FS_EMBER)
vao = {n: ctx.vertex_array(p, []) for n, p in progs.items()}

art_img = Image.open(art_path).convert("RGBA")
AW, AH = art_img.size
SKY = False
here = os.path.dirname(os.path.abspath(__file__))
NOSKY = art_img
def build(name, td):
    exe = os.path.join(td, name)
    src = os.path.dirname(os.path.abspath(inc))
    subprocess.check_call(["g++", "-O2", "-std=c++20", "-I", src, "-I", os.path.dirname(src), os.path.join(here, name + ".cpp"), "-o", exe])
    return exe
MATTE = None
if "--sin-nubes" not in FLAGS:
    with tempfile.TemporaryDirectory() as td:
        exe = build("cielo", td)
        P = lambda n: os.path.join(td, n)
        subprocess.check_call([exe, "datos", P("m.png"), P("t.jpg")])
        MATTE = np.array(Image.open(P("m.png")).convert("L"))
        MATTE.tofile(P("m.raw")); np.array(Image.open(P("t.jpg")).convert("L")).tofile(P("t.raw"))
        open(P("a.rgba"), "wb").write(art_img.tobytes())
        r = subprocess.check_output([exe, P("a.rgba"), str(AW), str(AH), P("m.raw"), P("t.raw"), P("c.rgba"), P("u.rgba")]).split()
        SKY = r[0] == b"1"
        print("sky", "found" if SKY else "not found", "cover %.1f %%" % (float(r[1]) * 100), "%.1f ms" % float(r[2]), "signature off by", int(r[3]))
        if SKY:
            art_img = Image.frombytes("RGBA", (AW, AH), open(P("c.rgba"), "rb").read())
            cloud = ctx.texture((int(r[4]), int(r[5])), 4, open(P("u.rgba"), "rb").read())
            cloud.build_mipmaps()
            cloud.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
            LT = subprocess.check_output([exe, "rayos", "700", "0.01"]).decode().split("\n")
            LT = np.array([[float(v) for v in l.split()] for l in LT if l], np.float64)
    if SKY and "--cielo" in FLAGS:
        c = np.array(art_img).astype(np.float32); m = c[:, :, 3:] / 255.0
        Image.fromarray(np.hstack([np.clip(c[:, :, :3] + m * np.array(k, np.float32), 0, 255) for k in ((0, 200, 40), (255, 255, 255))]).astype(np.uint8)).save(out + ".frente.png")
FIRE = None
if "--sin-fuego" not in FLAGS:
    with tempfile.TemporaryDirectory() as td:
        exe = build("fuego", td)
        open(os.path.join(td, "a.rgba"), "wb").write(art_img.tobytes())
        r = subprocess.check_output([exe, os.path.join(td, "a.rgba"), str(AW), str(AH), os.path.join(td, "b.rgba"), os.path.join(td, "f.rgba")]).split()
        art_img = Image.frombytes("RGBA", (AW, AH), open(os.path.join(td, "b.rgba"), "rb").read())
        FIRE = open(os.path.join(td, "f.rgba"), "rb").read()
        BOXES = [tuple(float(v) for v in r[2 + 4 * i: 6 + 4 * i]) for i in range(4)]
    print("fires: %s px of painted flame taken out, %s ms" % (r[0].decode(), r[1].decode()))
    if "--debug" in FLAGS: art_img.save(out + ".sin-llamas.png")
art = ctx.texture((AW, AH), 4, art_img.tobytes())
art.build_mipmaps()
art.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
art.repeat_x = art.repeat_y = False

if FIRE is not None:
    fire_t = ctx.texture((512, 128), 4, FIRE)
    fire_t.filter = (moderngl.LINEAR, moderngl.LINEAR)
    fire_t.repeat_x = fire_t.repeat_y = False

def target(w, h, dtype="f1"):
    t = ctx.texture((w, h), 4, dtype=dtype)
    t.filter = (moderngl.LINEAR, moderngl.LINEAR)
    t.repeat_x = t.repeat_y = False
    return t, ctx.framebuffer([t])

# The same numbers as FogFx::Levels in ds-fog-fx.inc: fog lines, slices, bloom levels, bloom lines, embers, every,
# sparks per fire, flames, the fog's extras, the sky's lines and layers. And kFogDensity, FogFxFire::kFires.
LEVELS = {1: (200, (1, 1, 1), 2, 180, (80, 44, 30, 4), 2, 5, 1, 0, 480, 1), 2: (256, (1, 1, 2), 3, 270, (180, 100, 60, 8), 2, 10, 2, 0, 640, 2), 3: (432, (2, 2, 4), 4, 360, (330, 180, 110, 14), 1, 16, 2, 1, 768, 3)}
fog_cap, slices, bloom_n, bloom_cap, embers, every, sparks, flames, extra, sky_cap, sky_layers = LEVELS[LEVEL]
FOG_DENSITY = 1.0
SRC = open(inc, encoding="utf-8").read()
FLAME = [float(re.search(n + r" = ([0-9.]+)f", SRC).group(1)) for n in ("kFlameTall",)]
if "--medir" in FLAGS: FOG_DENSITY, embers, sparks = 0.0, (0, 0, 0, 0), 0 # (only the flames: to measure them against the painting)
_n = r"(-?[0-9.]+)f"
FIRES = [tuple(float(v) for v in m) for m in re.findall(r"\{" + ", ".join([_n] * 6) + r"\}", open(os.path.join(os.path.dirname(os.path.abspath(inc)), "ds-fog-fx-fuego.inc"), encoding="utf-8").read())]
assert len(FIRES) == 4
fh = min(max(H // 2, 1), fog_cap); fw = max(1, round(W * fh / H))
bh = min(max(H // 4, 1), bloom_cap); bw = max(1, round(W * bh / H))

noise_t, noise_f = target(256, 256)
noise_t.repeat_x = noise_t.repeat_y = True
FOG = []
for _ in range(2):
    ts = [ctx.texture((fw, fh), 4) for _ in range(3)]
    for t_ in ts: t_.filter = (moderngl.LINEAR, moderngl.LINEAR); t_.repeat_x = t_.repeat_y = False
    FOG.append((ts, ctx.framebuffer(ts)))
def planes():
    src = open(os.path.join(os.path.dirname(os.path.abspath(inc)), "ds-fog-fx-planos-datos.inc")).read()
    import io
    ch = [np.array(Image.open(io.BytesIO(bytes(int(v) for v in re.search("k%s\\[\\] = \\{(.*?)\\};" % n, src, re.S).group(1).replace("\n", "").split(",") if v))).convert("L")) for n in ("Knight", "Giant")]
    h, w = ch[0].shape
    t = ctx.texture((w, h), 2, np.dstack(ch).tobytes(), alignment=1)
    t.build_mipmaps(); t.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR); t.repeat_x = t.repeat_y = False
    return t
plane_t = planes()
KEEP = KEPT_N = 0; KEPT = None # (which of the two fogs is the last one; the time it was drawn for)
skh = min(H, sky_cap); skw = max(1, round(W * skh / H))
sky_t, sky_f = target(skw, skh)
bl = []
for i in range(bloom_n):
    bl.append((max(1, bw >> i), max(1, bh >> i)) + target(max(1, bw >> i), max(1, bh >> i), "f2"))
final_t, final_f = target(W, H)

iw, ih = W, AH * (W / AW)
iy = 0.0 if ih >= H else (H - ih) * 0.5
# FogFx::Noise1, FireTall, FireLightNow, Gust, FireLean.
def noise1(x):
    def h(n):
        v = math.sin(n * 127.1 + 311.7) * 43758.5453
        return (v - math.floor(v)) * 2.0 - 1.0
    i = math.floor(x); f = x - i
    u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0)
    return h(i) + (h(i + 1.0) - h(i)) * u
def fire_tall(i, t): return 1.0 + 0.16 * noise1(t * 1.7 + 11.0 * i) + 0.09 * noise1(t * 4.3 + 7.1 * i + 3.0) + 0.05 * noise1(t * 9.7 + 2.3 * i + 5.0)
def fire_light(i, t): return 1.0 + 0.55 * (fire_tall(i, t) - 1.0) + 0.06 * noise1(t * 7.9 + 4.4 * i + 9.0)
def gust_at(t):
    g = 0.5 * noise1(t * 0.13 + 2.0) + 0.3 * noise1(t * 0.37 + 5.0)
    u = min(max((g - 0.05) / 0.55, 0.0), 1.0)
    return u * u * (3.0 - 2.0 * u)
def fire_lean(i, t, gust): return 0.03 + 0.15 * gust * (0.85 + 0.1 * i) + 0.03 * noise1(t * 0.9 + 3.3 * i)

TIMES = None
def run(name, fbo, w, h, tex=(), blend=False, lod=0.0, srcp=(0, 0, 1, 1), count=3, intensity=1.0):
    p = progs[name]
    fbo.use()
    ctx.viewport = (0, 0, w, h)
    if blend:
        ctx.enable(moderngl.BLEND); ctx.blend_func = (moderngl.ONE, moderngl.ONE_MINUS_SRC_ALPHA)
    else:
        ctx.disable(moderngl.BLEND)
    fires = FIRE is not None
    gust = gust_at(T)
    lit = LT[min(int(round(T * 100)), len(LT) - 1)] if SKY else (0, 0, 0, 0)
    vals = {"res": (w, h, 1.0 / w, 1.0 / h), "scr": (W, H, T, INTENSITY * intensity), "img": (0, iy, iw, ih),
            "par": (sum(slices), lod, (FRAME * 0.61803398875) % 1.0, (0.0 if NOBLOOM else 0.75 / bloom_n)), "srcp": srcp,
            "cld": (1.0, float(sky_layers), lit[1], lit[2]) if SKY and INTENSITY > 0 else (0.0, 0.0, 0.0, 0.0),
            "sky2": (lit[3], 1.0 + 0.05 * noise1(T * 0.11 + 9.0) + 0.10 * lit[1] if SKY else 1.0, 0.0, 0.0),
            "fxp": (float(flames) if fires else 0.0, FOG_DENSITY, 1.0 if flames >= 2 else 0.0, 1.0 if fires and flames >= 2 else 0.0),
            "fgp": slices + (EMA,), "dus": tuple(float(v) for v in embers),
            "spk": (0.0 if NODUST else float(sum(embers)), float(sparks) if fires else 0.0, float(extra), gust)}
    for k, v in vals.items():
        if k in p: p[k].value = v
    if "torch" in p: p["torch"].value = [(x, y - 0.45 * fh_, 0.75 * fh_, fire_light(i, T)) for i, (x, y, fh_, fw_, sl_, wi_) in enumerate(FIRES)]
    if "fireA" in p: p["fireA"].value = [(x, y, fh_ * FLAME[0] if fires else 0.0, fw_ * wi_) for (x, y, fh_, fw_, sl_, wi_) in FIRES]
    if "fireB" in p: p["fireB"].value = [(0.173 + 0.291 * i, fire_tall(i, T), fire_lean(i, T, gust), FIRES[i][4]) for i in range(4)]
    if "fireC" in p: p["fireC"].value = BOXES if fires else [(0, 0, 0, 0)] * 4
    for unit, (uname, t) in enumerate(tex):
        if uname in p:
            t.use(unit); p[uname].value = unit
    if TIMES is not None: ctx.finish(); t0 = time.process_time()
    vao[name].render(moderngl.TRIANGLES, vertices=count)
    if TIMES is not None: ctx.finish(); TIMES.setdefault(name, []).append(time.process_time() - t0)

EMA = 1.0
def fog_pass():
    global KEEP, KEPT, KEPT_N, EMA
    fresh = KEPT is None or T <= KEPT or T - KEPT > 0.5
    KEPT_N = 0 if fresh else KEPT_N + 1 # (the first ones: a plain average, so that the very first weighs no more than the rest)
    EMA = 1.0 if fresh else max(1.0 - math.exp(-(T - KEPT) * 4.5), 1.0 / (KEPT_N + 1))
    old, KEEP, KEPT = FOG[KEEP][0], 1 - KEEP, T
    run("fog", FOG[KEEP][1], fw, fh, [("tNoise", noise_t), ("tPlane", plane_t), ("tFogA", old[0]), ("tFogB", old[1]), ("tLow", old[2])] + FT)

def lod_for(w):
    return max(0.0, math.log2(AW / max(1.0, iw * w / W)))

FT = ([("tFire", fire_t)] if FIRE is not None else []) + ([("tSky", sky_t)] if SKY else [])
FLAT = [float(a.split("=")[1]) for a in FLAGS if a.startswith("--cielo-fijo=")]
orig = ctx.texture((AW, AH), 4, Image.open(art_path).convert("RGBA").tobytes()) # (what SDL draws: the picture as it is)
orig.build_mipmaps()
orig.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
orig.repeat_x = orig.repeat_y = False
bp = ctx.program(vertex_shader=VS_FULL, fragment_shader=BLIT_FS % (AH / AW))
bvao = ctx.vertex_array(bp, [])
FRAME = 0
NOBLOOM = NODUST = False
run("noise", noise_f, 256, 256)

def frame(low=True):
    """One frame of the launcher at time T (low: the fog and the bloom are drawn again this frame)."""
    global NODUST
    if SKY:
        run("sky", sky_f, skw, skh, [("tNoise", noise_t), ("tArt", art), ("tCloud", cloud)], lod=lod_for(skw))
        if FLAT: sky_f.clear(FLAT[0], FLAT[0], FLAT[0], 1.0)
    if low:
        fog_pass()
        w0, h0, t0, f0 = bl[0]
        run("bright", f0, w0, h0, [("tNoise", noise_t), ("tArt", art), ("tLow", FOG[KEEP][0][2])] + FT, lod=lod_for(w0))
        NODUST = True # (only the sparks shine)
        run("ember", f0, w0, h0, blend=True, srcp=(0, 0, max(1.0, 0.5 * H / h0), 0.35), count=6 * 4 * sparks)
        NODUST = False
        for i in range(1, bloom_n):
            w, h, t, f = bl[i]
            run("down", f, w, h, [("tLow", bl[i - 1][2])], srcp=(1.0 / bl[i - 1][0], 1.0 / bl[i - 1][1], 0, 0))
        for i in range(bloom_n - 2, -1, -1):
            w, h, t, f = bl[i]
            run("up", f, w, h, [("tLow", bl[i + 1][2])], blend=True, srcp=(1.0 / bl[i + 1][0], 1.0 / bl[i + 1][1], 0, 0))
    # The window: the art as SDL draws it, then the picture and the embers over it.
    final_f.use(); ctx.viewport = (0, 0, W, H); ctx.disable(moderngl.BLEND)
    orig.use(0); bp["t"].value = 0; bp["r"].value = (0, iy, iw, H)
    bvao.render(moderngl.TRIANGLES, vertices=3)
    if LEVEL > 0 and "--solo-arte" not in FLAGS:
        run("comp", final_f, W, H, [("tNoise", noise_t), ("tArt", art), ("tLow", FOG[KEEP][0][2]), ("tFogA", FOG[KEEP][0][0]), ("tFogB", FOG[KEEP][0][1]), ("tPlane", plane_t), ("tBloom", bl[0][2])] + FT, blend=True, lod=lod_for(W), srcp=(1.0 / fw, 1.0 / fh, 0, 0))
        run("ember", final_f, W, H, [("tPlane", plane_t)], blend=True, srcp=(0, 0, 1.0, 1.0), count=6 * (sum(embers) + 4 * sparks))
    return np.frombuffer(final_f.read(components=3), dtype=np.uint8).reshape(H, W, 3)[::-1]

def crop(img):
    rc = [a for a in FLAGS if a.startswith("--recorte=")]
    if not rc: return Image.fromarray(img)
    v = [float(x) for x in rc[0].split("=", 1)[1].split(",")]
    x, y, w, h = (int(a) for a in v[:4])
    im = Image.fromarray(img[y:y + h, x:x + w])
    return im.resize((int(w * v[4]), int(h * v[4])), Image.LANCZOS) if len(v) > 4 else im

ms = [a for a in FLAGS if a.startswith("--medir-cielo=")]
if ms:
    # The sky's motion as it is seen (the final picture, no fog, bloom, sparks or fires): Farneback flow between frames dt apart.
    import cv2
    t0s, dts, ns = (float(v) for v in ms[0].split("=", 1)[1].split(","))
    FOG_DENSITY, embers, sparks, NOBLOOM = 0.0, 0, 0, True
    M = np.array(Image.open(ms[0] and os.environ["MATTE"]).convert("L").resize((W, H), Image.BILINEAR)) if MATTE is None else np.array(Image.fromarray(MATTE).resize((W, H), Image.BILINEAR))
    inside = cv2.erode((M > 250).astype(np.uint8), np.ones((9, 9))) > 0
    meds, p95, mov, outd, chg = [], [], [], 0, []
    for k in range(int(ns)):
        T = t0s + k * 3.1; A = frame(); T += dts; B = frame(); T += 2.0 - dts; C = frame()
        ga, gb = (cv2.cvtColor(v, cv2.COLOR_RGB2GRAY) for v in (A, B))
        eq = cv2.createCLAHE(4.0, (16, 16))
        f = cv2.calcOpticalFlowFarneback(eq.apply(ga), eq.apply(gb), None, 0.5, 5, 41, 5, 7, 1.5, 0)
        v = np.hypot(f[..., 0], f[..., 1])[inside] / dts
        meds.append(np.median(v)); p95.append(np.percentile(v, 99)); mov.append((v > 2.0).mean())
        d = np.abs(A.astype(int) - C.astype(int)).max(2)
        chg.append(d[inside].mean())
        if "--sin-fuego" in FLAGS: outd = max(outd, int(d[cv2.dilate(M, np.ones((7, 7))) == 0].max()))
    print("cielo %dx%d: speed median %.2f px/s, p99 %.1f px/s; moving faster than 2 px/s: %.1f %% of the sky; mean change over 2 s %.1f /255; outside the sky and 3 px of its edge, worst change %d /255" % (W, H, np.mean(meds), np.max(p95), 100 * np.mean(mov), np.mean(chg), outd))
    sys.exit(0)
# --tiempos: each pass' cost on this machine's own renderer (a software one: only to compare two versions of the shaders).
if "--tiempos" in FLAGS:
    for k in range(3): T += 1 / 60; frame()
    TIMES, n = {}, 24
    for k in range(n): T += 1 / 60; FRAME = k // every; frame(k % every == 0)
    # (the quickest of each pass' runs, times its runs per frame)
    TIMES = {a: float(np.percentile(b, 10)) * len(b) for a, b in TIMES.items()}
    tot = sum(TIMES.values()) / n * 1000
    print("level %d %dx%d: %.1f ms per frame:" % (LEVEL, W, H, tot), ", ".join("%s %.1f" % (a, b / n * 1000) for a, b in TIMES.items()))
    sys.exit(0)
seq = [a for a in FLAGS if a.startswith("--secuencia=")]
if seq:
    t0s, dts, ns, odir = seq[0].split("=", 1)[1].split(",")
    raw = open(odir, "wb") if odir.endswith(".rgb") else None # (one file of raw frames: for tools/lanzador-ui, ffmpeg)
    if not raw: os.makedirs(odir, exist_ok=True)
    for k in range(24, 0, -1): T = float(t0s) - k / 60.0; FRAME = -k; fog_pass() # (the fog is an average of the frames before)
    for k in range(int(ns)):
        T = float(t0s) + k * float(dts)
        FRAME = k // every
        im = crop(frame(k % every == 0))
        raw.write(im.tobytes()) if raw else im.save(os.path.join(odir, "f%04d.png" % k))
    print("ok", odir, ns, "frames", "fog %dx%d" % (fw, fh), "bloom %dx%d x%d" % (bw, bh, bloom_n))
    sys.exit(0)
T_end = T
for k in range(28, 0, -1): # (the frames before: the fog is an average of them)
    T = T_end - k / 60.0; FRAME = int(round(T * 60.0))
    if SKY or True: fog_pass()
T = T_end; FRAME = int(round(T * 60.0))
crop(frame()).save(out)
if "--debug" in FLAGS:
    for nm, (t, w, h) in {"noise": (noise_f, 256, 256)}.items():
        d = np.frombuffer(t.read(components=4), dtype=np.uint8).reshape(h, w, 4)[::-1]
        Image.fromarray(d[:, :, :3]).save(out + "." + nm + ".png"); Image.fromarray(d[:, :, 3]).save(out + "." + nm + "-a.png")
    for nm, t in zip("ABC", FOG[KEEP][0]):
        d = np.frombuffer(t.read(), dtype=np.uint8).reshape(fh, fw, 4)[::-1].astype(np.float32) / 255
        Image.fromarray((np.clip(d[:, :, :3], 0, 1) * 255).astype(np.uint8)).save(out + ".fog%s.png" % nm)
    w, h, t, f = bl[0]
    d = np.frombuffer(f.read(components=3, dtype="f2"), dtype=np.float16).reshape(h, w, 3)[::-1].astype(np.float32)
    Image.fromarray((np.clip(d, 0, 1) * 255).astype(np.uint8)).save(out + ".bloom.png")
print("ok", out, "fog %dx%d" % (fw, fh), "bloom %dx%d x%d" % (bw, bh, bloom_n))
