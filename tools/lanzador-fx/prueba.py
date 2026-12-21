#!/usr/bin/env python3
# (lanzador-fx) Off-line test of the launcher's ambience shaders: runs the text between //>>>FXBODY and //<<<FXBODY of
# src/port/ds-fog-fx.inc on OpenGL (any driver; llvmpipe is enough) through the same passes as the launcher and writes
# a PNG. The body is the common subset of HLSL and GLSL; only the declarations and the entry points differ.
#   python3 prueba.py <ds-fog-fx.inc> <fondo-launcher.jpg> <out.png> [W H time level intensity]
# (nubes) The sky's mask is made by the launcher's own code (ds-fog-fx-cielo.inc, built here with g++ through
# cielo.cpp) and put in the art's alpha, as the launcher does. --sin-nubes: KYTY_LANZADOR_NUBES=0. --cielo: writes
# <out>.cielo.png (the mask over the art) and checks, pixel by pixel, that no sample the shader moves can leave the sky.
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

PRE = """#version 450
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define frac fract
#define lerp mix
#define fmod mod
#define saturate(x) clamp(x, 0.0, 1.0)
#define FX_BRANCH
uniform vec4 res, scr, img, torch[4], par, srcp, cld;
uniform sampler2D tNoise, tArt, tLow, tBloom;
#define TEXN(uv) textureLod(tNoise, vec2((uv).x, 1.0 - (uv).y), 0.0)
#define TEXA(uv, lod) textureLod(tArt, uv, lod)
#define TEXR(t, uv) textureLod(t, vec2((uv).x, 1.0 - (uv).y), 0.0)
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
art = ctx.texture((AW, AH), 4, art_img.tobytes())
art.build_mipmaps()
art.filter = (moderngl.LINEAR_MIPMAP_LINEAR, moderngl.LINEAR)
art.repeat_x = art.repeat_y = False

def target(w, h, dtype="f1"):
    t = ctx.texture((w, h), 4, dtype=dtype)
    t.filter = (moderngl.LINEAR, moderngl.LINEAR)
    t.repeat_x = t.repeat_y = False
    return t, ctx.framebuffer([t])

# The same numbers as FogFx::Levels in ds-fog-fx.inc.
LEVELS = {1: (270, 4, 2, 180, 60), 2: (360, 5, 3, 270, 100), 3: (540, 6, 4, 360, 140)}
fog_cap, slices, bloom_n, bloom_cap, embers = LEVELS[LEVEL]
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
TORCH = [(0.011, 0.497, 0.046), (0.076, 0.592, 0.026), (0.437, 0.662, 0.024), (0.965, 0.690, 0.024)]
def flick(i, t):
    return 0.88 + 0.10 * math.sin(t * 7.3 + i * 1.7) + 0.07 * math.sin(t * 13.1 + i * 4.1) + 0.11 * math.sin(t * 2.1 + i * 2.3) * math.sin(t * 0.83 + i)

def run(name, fbo, w, h, tex=(), blend=False, lod=0.0, srcp=(0, 0, 1, 1), count=3, intensity=1.0):
    p = progs[name]
    fbo.use()
    ctx.viewport = (0, 0, w, h)
    if blend:
        ctx.enable(moderngl.BLEND); ctx.blend_func = (moderngl.ONE, moderngl.ONE_MINUS_SRC_ALPHA)
    else:
        ctx.disable(moderngl.BLEND)
    vals = {"res": (w, h, 1.0 / w, 1.0 / h), "scr": (W, H, T, INTENSITY * intensity), "img": (0, iy, iw, ih),
            "par": (slices, lod, (T * 60.0 * 0.61803) % 1.0, 0.75 / bloom_n), "srcp": srcp,
            "cld": (1.0 if SKY and INTENSITY > 0 else 0.0, 2.0 if LEVEL >= 2 else 1.0, 0.0, 0.0)}
    for k, v in vals.items():
        if k in p: p[k].value = v
    if "torch" in p: p["torch"].value = [(x, y, r, flick(i, T)) for i, (x, y, r) in enumerate(TORCH)]
    for unit, (uname, t) in enumerate(tex):
        if uname in p:
            t.use(unit); p[uname].value = unit
    vao[name].render(moderngl.TRIANGLES, vertices=count)

def lod_for(w):
    return max(0.0, math.log2(AW / max(1.0, iw * w / W)))

run("noise", noise_f, 256, 256)
run("fog", fog_f, fw, fh, [("tNoise", noise_t)])
w0, h0, t0, f0 = bl[0]
run("bright", f0, w0, h0, [("tNoise", noise_t), ("tArt", art), ("tLow", fog_t)], lod=lod_for(w0))
run("ember", f0, w0, h0, blend=True, srcp=(0, 0, max(1.0, 0.5 * H / h0), 0.35), count=6 * embers)
for i in range(1, bloom_n):
    w, h, t, f = bl[i]
    run("down", f, w, h, [("tLow", bl[i - 1][2])], srcp=(1.0 / bl[i - 1][0], 1.0 / bl[i - 1][1], 0, 0))
for i in range(bloom_n - 2, -1, -1):
    w, h, t, f = bl[i]
    run("up", f, w, h, [("tLow", bl[i + 1][2])], blend=True, srcp=(1.0 / bl[i + 1][0], 1.0 / bl[i + 1][1], 0, 0))
# The window: the art as SDL draws it, then the picture and the embers over it.
final_f.use(); ctx.viewport = (0, 0, W, H); ctx.disable(moderngl.BLEND)
bp = ctx.program(vertex_shader=VS_FULL, fragment_shader=BLIT_FS % (AH / AW))
art.use(0); bp["t"].value = 0; bp["r"].value = (0, iy, iw, H)
ctx.vertex_array(bp, []).render(moderngl.TRIANGLES, vertices=3)
if LEVEL > 0 and "--solo-arte" not in FLAGS:
    run("comp", final_f, W, H, [("tNoise", noise_t), ("tArt", art), ("tLow", fog_t), ("tBloom", bl[0][2])], blend=True, lod=lod_for(W), srcp=(1.0 / fw, 1.0 / fh, 0, 0))
    run("ember", final_f, W, H, blend=True, srcp=(0, 0, 1.0, 1.0), count=6 * embers)
data = np.frombuffer(final_f.read(components=3), dtype=np.uint8).reshape(H, W, 3)[::-1]
Image.fromarray(data).save(out)
if "--debug" in FLAGS:
    for nm, (t, w, h) in {"noise": (noise_f, 256, 256), "fog": (fog_f, fw, fh)}.items():
        d = np.frombuffer(t.read(components=4), dtype=np.uint8).reshape(h, w, 4)[::-1]
        Image.fromarray(d[:, :, :3]).save(out + "." + nm + ".png"); Image.fromarray(d[:, :, 3]).save(out + "." + nm + "-a.png")
    w, h, t, f = bl[0]
    d = np.frombuffer(f.read(components=3, dtype="f2"), dtype=np.float16).reshape(h, w, 3)[::-1].astype(np.float32)
    Image.fromarray((np.clip(d, 0, 1) * 255).astype(np.uint8)).save(out + ".bloom.png")
print("ok", out, "fog %dx%d" % (fw, fh), "bloom %dx%d x%d" % (bw, bh, bloom_n))
