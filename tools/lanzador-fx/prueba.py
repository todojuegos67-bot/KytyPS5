#!/usr/bin/env python3
# (lanzador-fx) Off-line test of the launcher's ambience shaders: runs the text between //>>>FXBODY and //<<<FXBODY of
# src/port/ds-fog-fx.inc on OpenGL (any driver; llvmpipe is enough) through the same passes as the launcher and writes
# a PNG. The body is the common subset of HLSL and GLSL; only the declarations and the entry points differ.
#   python3 prueba.py <ds-fog-fx.inc> <fondo-launcher.jpg> <out.png> [W H time level intensity]
# (nubes) The sky's mask is made by the launcher's own code (ds-fog-fx-cielo.inc, built here with g++ through
# cielo.cpp) and put in the art's alpha, as the launcher does. --sin-nubes: KYTY_LANZADOR_NUBES=0. --cielo: writes
# <out>.cielo.png (the mask over the art) and checks, pixel by pixel, that no sample the shader moves can leave the sky.
# (lanzador-fx2) The fires: the painted flames are taken out of the copy of the art and the fires' atlas is made by the
# launcher's own code (ds-fog-fx-fuego.inc, built here with g++ through fuego.cpp). --sin-fuego: the art as it is, no
# fires. --secuencia=t0,dt,n,dir: n frames from t0, dt apart, written as dir/f0000.png...; --recorte=x,y,w,h[,s]: only
# that part of the window (scaled s times); --fps=N: the frames' times also step the fog and the bloom as the launcher
# would at N Hz (the "every" of the level).
import math, os, re, subprocess, sys, tempfile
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
#define saturate(x) clamp(x, 0.0, 1.0)
#define FX_BRANCH
uniform vec4 res, scr, img, torch[4], par, srcp, cld, fireA[4], fireB[4], fireC[4], fxp, spk;
uniform sampler2D tNoise, tArt, tLow, tBloom, tFire;
#define TEXN(uv) textureLod(tNoise, vec2((uv).x, 1.0 - (uv).y), 0.0)
#define TEXA(uv, lod) textureLod(tArt, uv, lod)
#define TEXR(t, uv) textureLod(t, vec2((uv).x, 1.0 - (uv).y), 0.0)
#define TEXF(uv) textureLod(tFire, uv, 0.0)
"""
VS_FULL = "#version 450\nvoid main(){ vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); gl_Position = vec4(p * 2.0 - 1.0, 0, 1); }"
def fs(fn):
    return PRE + body + "\nout vec4 o; void main(){ o = %s(vec2(gl_FragCoord.x, res.y - gl_FragCoord.y)); }" % fn
VS_EMBER = PRE + body + "\nout vec4 vcol; out vec2 vluv; void main(){ emberVS(float(gl_VertexID), gl_Position, vcol, vluv); }"
FS_EMBER = PRE + body + "\nin vec4 vcol; in vec2 vluv; out vec4 o; void main(){ o = emberPS(vcol, vluv); }"
BLIT_FS = "#version 450\nuniform sampler2D t; uniform vec4 r; out vec4 o; void main(){ vec2 px = vec2(gl_FragCoord.x, r.w - gl_FragCoord.y); vec2 uv = (px - r.xy) / vec2(r.z, r.z * %f); o = (uv.y < 0.0 || uv.y > 1.0) ? vec4(14, 16, 22, 255) / 255.0 : texture(t, uv); }"

ctx = moderngl.create_standalone_context(backend="egl")
progs = {n: ctx.program(vertex_shader=VS_FULL, fragment_shader=fs(n + "PS")) for n in ("noise", "fog", "bright", "down", "up", "comp")}
progs["ember"] = ctx.program(vertex_shader=VS_EMBER, fragment_shader=FS_EMBER)
vao = {n: ctx.vertex_array(p, []) for n, p in progs.items()}

art_img = Image.open(art_path).convert("RGBA")
AW, AH = art_img.size
SKY = False
if "--sin-nubes" not in FLAGS:
    here = os.path.dirname(os.path.abspath(__file__))
    with tempfile.TemporaryDirectory() as td:
        exe = os.path.join(td, "cielo")
        subprocess.check_call(["g++", "-O2", "-std=c++20", "-I", os.path.dirname(os.path.abspath(inc)), os.path.join(here, "cielo.cpp"), "-o", exe])
        open(os.path.join(td, "a.rgba"), "wb").write(art_img.tobytes())
        r = subprocess.check_output([exe, os.path.join(td, "a.rgba"), str(AW), str(AH), os.path.join(td, "m"), os.path.join(td, "s")]).split()
        SKY = r[0] == b"1"
        mask = np.fromfile(os.path.join(td, "m"), np.uint8).reshape(AH, AW)
        sky_w, sky_h = int(r[1]), int(r[2])
        sky_cls = np.fromfile(os.path.join(td, "s"), np.uint8).reshape(sky_h, sky_w)
    print("sky", "found" if SKY else "not found", "cover %.1f %%" % (float(r[3]) * 100), "%.1f ms" % float(r[4]))
    if SKY:
        px = np.array(art_img)
        px[:, :, 3] = mask
        art_img = Image.fromarray(px, "RGBA")
    if SKY and "--cielo" in FLAGS:
        # The shader moves a sample by at most its amplitude x 0.5 x 1.36 (|flow|) art heights x mask (compPS). Every px of the mask:
        # is the whole disc of that radius (plus 2 px for the filtering) sky? (exact distances, scipy)
        from scipy import ndimage as ndi
        f = AW // sky_w
        cls = np.kron(sky_cls, np.ones((f, f), np.uint8))
        cls = np.pad(cls, ((0, AH - cls.shape[0]), (0, AW - cls.shape[1])))
        dist = ndi.distance_transform_edt(np.pad(cls, 1))[1:-1, 1:-1]
        amp = float(re.search(r"flow \* \(([0-9.]+) \* m \* \(p1 - 0\.5\)\)", body).group(1)) # (the shader's own number)
        reach = amp * 0.5 * 1.36 * AH * (mask / 255.0)
        slack = dist - reach - 2.0
        bad = (mask > 0) & (slack < 0)
        print("cielo: reach at most %.1f px; px of the mask %d; least slack %.2f px; px whose samples could leave the sky: %d" % (reach.max(), (mask > 0).sum(), slack[mask > 0].min(), bad.sum()))
        rgb = np.array(art_img.convert("RGB")).astype(np.float32)
        mk = mask[:, :, None] / 255.0
        rgb = rgb * (1 - 0.55 * mk) + np.array([255, 40, 160], np.float32) * 0.55 * mk
        rim = (mask > 0) & ~ndi.binary_erosion(mask > 0)
        rgb[rim] = (0, 255, 0)
        Image.fromarray(rgb.astype(np.uint8)).save(out + ".cielo.png")
        Image.fromarray(mask).save(out + ".mascara.png")
        if bad.sum() != 0: sys.exit(1)
FIRE = None
if "--sin-fuego" not in FLAGS:
    here = os.path.dirname(os.path.abspath(__file__))
    with tempfile.TemporaryDirectory() as td:
        exe = os.path.join(td, "fuego")
        subprocess.check_call(["g++", "-O2", "-std=c++20", "-I", os.path.dirname(os.path.abspath(inc)), os.path.join(here, "fuego.cpp"), "-o", exe])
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
# sparks per fire, flames, the fog's extras. And kFogDensity, FogFxFire::kFires.
LEVELS = {1: (270, 4, 2, 180, 60, 2, 5, 1, 0), 2: (360, 5, 3, 270, 100, 1, 10, 2, 0), 3: (540, 7, 4, 360, 140, 1, 16, 2, 1)}
fog_cap, slices, bloom_n, bloom_cap, embers, every, sparks, flames, extra = LEVELS[LEVEL]
FOG_DENSITY = 1.0
SRC = open(inc, encoding="utf-8").read()
FLAME = [float(re.search(n + r" = ([0-9.]+)f", SRC).group(1)) for n in ("kFlameTall",)]
if "--medir" in FLAGS: FOG_DENSITY, embers, sparks = 0.0, 0, 0 # (only the flames: to measure them against the painting)
_n = r"(-?[0-9.]+)f"
FIRES = [tuple(float(v) for v in m) for m in re.findall(r"\{" + ", ".join([_n] * 6) + r"\}", open(os.path.join(os.path.dirname(os.path.abspath(inc)), "ds-fog-fx-fuego.inc"), encoding="utf-8").read())]
assert len(FIRES) == 4
fh = min(max(H // 2, 1), fog_cap); fw = max(1, round(W * fh / H))
bh = min(max(H // 4, 1), bloom_cap); bw = max(1, round(W * bh / H))

noise_t, noise_f = target(256, 256)
noise_t.repeat_x = noise_t.repeat_y = True
fog_t, fog_f = target(fw, fh)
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
    vals = {"res": (w, h, 1.0 / w, 1.0 / h), "scr": (W, H, T, INTENSITY * intensity), "img": (0, iy, iw, ih),
            "par": (slices, lod, (FRAME * 0.61803398875) % 1.0, 0.75 / bloom_n), "srcp": srcp,
            "cld": (1.0 if SKY and INTENSITY > 0 else 0.0, 2.0 if LEVEL >= 2 else 1.0, 0.0, 0.0),
            "fxp": (float(flames) if fires else 0.0, FOG_DENSITY, 1.0 if flames >= 2 else 0.0, 1.0 if fires and flames >= 2 else 0.0),
            "spk": (float(embers), float(sparks) if fires else 0.0, float(extra), gust)}
    for k, v in vals.items():
        if k in p: p[k].value = v
    if "torch" in p: p["torch"].value = [(x, y - 0.45 * fh_, 0.75 * fh_, fire_light(i, T)) for i, (x, y, fh_, fw_, sl_, wi_) in enumerate(FIRES)]
    if "fireA" in p: p["fireA"].value = [(x, y, fh_ * FLAME[0] if fires else 0.0, fw_ * wi_) for (x, y, fh_, fw_, sl_, wi_) in FIRES]
    if "fireB" in p: p["fireB"].value = [(0.173 + 0.291 * i, fire_tall(i, T), fire_lean(i, T, gust), FIRES[i][4]) for i in range(4)]
    if "fireC" in p: p["fireC"].value = BOXES if fires else [(0, 0, 0, 0)] * 4
    for unit, (uname, t) in enumerate(tex):
        if uname in p:
            t.use(unit); p[uname].value = unit
    vao[name].render(moderngl.TRIANGLES, vertices=count)

def lod_for(w):
    return max(0.0, math.log2(AW / max(1.0, iw * w / W)))

FT = [("tFire", fire_t)] if FIRE is not None else []
orig = ctx.texture((AW, AH), 4, Image.open(art_path).convert("RGBA").tobytes()) # (what SDL draws: the picture as it is)
orig.build_mipmaps()
orig.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
orig.repeat_x = orig.repeat_y = False
bp = ctx.program(vertex_shader=VS_FULL, fragment_shader=BLIT_FS % (AH / AW))
bvao = ctx.vertex_array(bp, [])
FRAME = 0
run("noise", noise_f, 256, 256)

def frame(low=True):
    """One frame of the launcher at time T (low: the fog and the bloom are drawn again this frame)."""
    if low:
        run("fog", fog_f, fw, fh, [("tNoise", noise_t)] + FT)
        w0, h0, t0, f0 = bl[0]
        run("bright", f0, w0, h0, [("tNoise", noise_t), ("tArt", art), ("tLow", fog_t)] + FT, lod=lod_for(w0))
        run("ember", f0, w0, h0, blend=True, srcp=(0, 0, max(1.0, 0.5 * H / h0), 0.35), count=6 * (embers + 4 * sparks))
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
        run("comp", final_f, W, H, [("tNoise", noise_t), ("tArt", art), ("tLow", fog_t), ("tBloom", bl[0][2])] + FT, blend=True, lod=lod_for(W), srcp=(1.0 / fw, 1.0 / fh, 0, 0))
        run("ember", final_f, W, H, blend=True, srcp=(0, 0, 1.0, 1.0), count=6 * (embers + 4 * sparks))
    return np.frombuffer(final_f.read(components=3), dtype=np.uint8).reshape(H, W, 3)[::-1]

def crop(img):
    rc = [a for a in FLAGS if a.startswith("--recorte=")]
    if not rc: return Image.fromarray(img)
    v = [float(x) for x in rc[0].split("=", 1)[1].split(",")]
    x, y, w, h = (int(a) for a in v[:4])
    im = Image.fromarray(img[y:y + h, x:x + w])
    return im.resize((int(w * v[4]), int(h * v[4])), Image.LANCZOS) if len(v) > 4 else im

seq = [a for a in FLAGS if a.startswith("--secuencia=")]
if seq:
    t0s, dts, ns, odir = seq[0].split("=", 1)[1].split(",")
    os.makedirs(odir, exist_ok=True)
    for k in range(int(ns)):
        T = float(t0s) + k * float(dts)
        FRAME = k // every
        crop(frame(k % every == 0)).save(os.path.join(odir, "f%04d.png" % k))
    print("ok", odir, ns, "frames", "fog %dx%d" % (fw, fh), "bloom %dx%d x%d" % (bw, bh, bloom_n))
    sys.exit(0)
FRAME = int(round(T * 60.0))
crop(frame()).save(out)
if "--debug" in FLAGS:
    for nm, (t, w, h) in {"noise": (noise_f, 256, 256), "fog": (fog_f, fw, fh)}.items():
        d = np.frombuffer(t.read(components=4), dtype=np.uint8).reshape(h, w, 4)[::-1]
        Image.fromarray(d[:, :, :3]).save(out + "." + nm + ".png"); Image.fromarray(d[:, :, 3]).save(out + "." + nm + "-a.png")
    w, h, t, f = bl[0]
    d = np.frombuffer(f.read(components=3, dtype="f2"), dtype=np.float16).reshape(h, w, 3)[::-1].astype(np.float32)
    Image.fromarray((np.clip(d, 0, 1) * 255).astype(np.uint8)).save(out + ".bloom.png")
print("ok", out, "fog %dx%d" % (fw, fh), "bloom %dx%d x%d" % (bw, bh, bloom_n))
