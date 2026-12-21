// (lanzador-fx) The launcher's ambience, second generation: cheaper and better looking than ds-fog.inc's single
// full-screen shader. Included by ds-menu.cpp after ds-fog.inc (Windows only). KYTY_LANZADOR_FX=0: none of this is
// used and the launcher draws exactly as before (ds-fog.inc's shader); 1 / 2 / 3 force the low / medium / high level;
// unset: automatic (the level drops by itself when the passes cost too much GPU time).
//
// What ds-fog.inc did each frame, at the full size of the window: 39 evaluations of 3D gradient noise per pixel for
// the fog (three layers of 4 + 4 + 5 octaves, 8 hashes each) and 27 ember cells per pixel (each with 4 exp for the
// torches): about 5 000 arithmetic operations per pixel, 8.3 million pixels at 4K.
//
// What this does:
//  - a 256 x 256 tileable noise texture, made once on the GPU (the fog and the fire read it: no noise is computed
//    per pixel any more);
//  - the fog at a low internal size (at most 540 lines): a short march through a 3D field (4 to 6 slices, front to
//    back, their depth dithered per pixel), each slice lit cold by the sky and warm by the fires of the key art, more
//    tightly at the fires' own depth (the light scatters in the fog); upsampled bilinearly, dithered;
//  - the fires of the key art, animated: the picture's own flames are resampled through a rising noise (they lick and
//    sway), brightened by a flicker computed once per frame, with procedural tongues added over them;
//  - the embers as small quads placed by the vertex shader (a pure function of the time): only the pixels a spark
//    covers are shaded;
//  - bloom: the bright parts of the art (fire first), the flames and the embers, down a chain of 2 to 4 halvings and
//    back up, added over the picture;
//  - the same flicker drives the flames, the fog's warm light and the bloom;
//  - (nubes) the sky of the key art drifts with the wind, the way the fog goes: the picture's own clouds are resampled
//    along a slow flow (two phases half a cycle apart, cross-faded, so the flow never visibly starts again), with
//    faint wisps passing over them and patches of light that come and go (the medium and high levels). Only inside the
//    sky, which is found in the picture itself, once (ds-fog-fx-cielo.inc): the mask is the alpha of this file's copy
//    of the art, so it costs no texture and no fetch. KYTY_LANZADOR_NUBES=0: the sky stays still, the rest as it is.
// Everything is freed in Shutdown (before the game starts): about 11 MB of VRAM while the launcher is open, none after.
#if defined(_WIN32)
#include "port/ds-fog-fx-cielo.inc"

namespace FogFx {

// ---- the shaders. kBody is the common part; tools/lanzador-fx/prueba.py runs this very text on OpenGL (llvmpipe).
const char* kHeader = R"HLSL(
cbuffer P : register(b0) {
	float4 res;      // this pass' target: w, h, 1/w, 1/h
	float4 scr;      // the window: w, h (pixels), time (s), intensity
	float4 img;      // the key art's rectangle in the window: x, y, w, h (pixels)
	float4 torch[4]; // each fire: xy in the art (0..1), z radius (art heights), w its flicker now
	float4 par;      // x fog slices, y the art's mip level for this pass, z the frame's dither offset, w bloom gain
	float4 srcp;     // xy the source's texel (blur passes), z ember radius scale, w ember gain
	float4 cld;      // the sky: x how much of the drifting clouds is shown (0: none, the art's alpha is not a mask), y 1 the flow only, 2 wisps and light too
};
Texture2D tNoise : register(t0);
Texture2D tArt   : register(t1);
Texture2D tLow   : register(t2);
Texture2D tBloom : register(t3);
SamplerState sWrap  : register(s0);
SamplerState sClamp : register(s1);
#define TEXN(uv) tNoise.SampleLevel(sWrap, uv, 0)
#define TEXA(uv, lod) tArt.SampleLevel(sClamp, uv, lod)
#define TEXR(t, uv) t.SampleLevel(sClamp, uv, 0)
#define FX_BRANCH [branch]
)HLSL";

const char* kBody = R"HLSL(
//>>>FXBODY
float h12(float2 p) { float3 p3 = frac(p.xyx * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return frac((p3.x + p3.y) * p3.z); }
float2 h22(float2 p) { float3 p3 = frac(p.xyx * float3(0.1031, 0.1030, 0.0973)); p3 += dot(p3, p3.yzx + 33.33); return frac((p3.xx + p3.yz) * p3.zy); }
float ign(float2 p) { return frac(52.9829189 * frac(dot(p, float2(0.06711056, 0.00583715)))); }
float lum(float3 c) { return dot(c, float3(0.299, 0.587, 0.114)); }

// ---- the noise texture (once): tileable value-noise fBm. G is R moved by (37, 17) texels and A is B moved the same,
// so one fetch gives two neighbouring slices of a 3D field (n3 below).
float vnoise(float2 p, float period, float seed) {
	float2 i0 = floor(p), f = frac(p);
	float2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
	float2 i1 = fmod(i0 + 1.0, period);
	i0 = fmod(i0, period);
	float a = h12(i0 + seed), b = h12(float2(i1.x, i0.y) + seed), c = h12(float2(i0.x, i1.y) + seed), d = h12(i1 + seed);
	return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}
float tfbm(float2 uv, float seed) {
	float s = 0.0, a = 0.5, per = 4.0;
	for (int o = 0; o < 5; o++) { s += a * vnoise(uv * per, per, seed + float(o) * 17.0); a *= 0.5; per *= 2.0; }
	return saturate((s / 0.96875 - 0.5) * 1.9 + 0.5);
}
float4 noisePS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 sh = float2(37.0, 17.0) * res.zw;
	return float4(tfbm(uv, 11.0), tfbm(frac(uv + sh), 11.0), tfbm(uv, 59.0), tfbm(frac(uv + sh), 59.0));
}
// The 3D field: p.xy in texture periods, p.z in slices.
float n3(float3 p) {
	float zi = floor(p.z), zf = frac(p.z);
	zf = zf * zf * (3.0 - 2.0 * zf);
	float2 rg = TEXN(p.xy + float2(37.0, 17.0) / 256.0 * zi).rg;
	return lerp(rg.x, rg.y, zf);
}

float2 artUv(float2 uv) { return (uv * scr.xy - img.xy) / max(img.zw, float2(1.0, 1.0)); }
float artAspect() { return img.z / max(img.w, 1.0); }
float artInside(float2 iuv) { return step(0.0, iuv.x) * step(iuv.x, 1.0) * step(0.0, iuv.y) * step(iuv.y, 1.0); }

// ---- the fog (low size): a march from the near slice to the far one.
float4 fogPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float t = scr.z;
	float2 p = float2(uv.x * scr.x / scr.y, uv.y);
	float2 iuv = artUv(uv);
	float ia = artAspect();
	int n = int(par.x + 0.5);
	float fn = float(n);
	float jit = frac(ign(fragpx) + par.z);
	float g = smoothstep(0.36, 1.0, uv.y); // the ground
	float3 acc = float3(0.0, 0.0, 0.0);
	float tr = 1.0;
	for (int k = 0; k < n; k++) {
		float zk = (float(k) + 0.5) / fn;          // 0 near .. 1 far (the slice: its scale and wind)
		float zj = (float(k) + 0.2 + 0.6 * jit) / fn; // the dithered depth inside it
		float sc = lerp(0.42, 1.05, zk);           // near: larger shapes
		float2 wind = float2(lerp(0.034, 0.010, zk), 0.0015);
		float2 q = p * sc + wind * t + float2(zk * 0.61, zk * 0.37);
		float2 w = TEXN(q * 0.45 + float2(0.006 * t, zk * 0.71)).ba - 0.5;
		float d = n3(float3(q + w * 0.22, zj * 1.9 + t * 0.045));
		float hgt = (0.07 + 0.95 * g) * lerp(1.0, 0.75, zk) + 0.05 * zk;      // far: thinner and higher haze
		float dens = smoothstep(0.44, 0.90, d) * hgt;
		float ak = 1.0 - exp(-dens * 2.1 * scr.w / fn);
		// The light this slice scatters: the sky, and the fires (tighter at their own depth, broad away from it).
		float sep = abs(zj - 0.55);
		float spread = lerp(70.0, 18.0, saturate(sep * 2.2));
		float tl = 0.0;
		for (int i = 0; i < 4; i++) {
			float2 dd = (iuv - torch[i].xy) * float2(ia, 1.0);
			tl += exp(-dot(dd, dd) * spread) * torch[i].w * step(0.0001, torch[i].z);
		}
		tl *= lerp(1.0, 0.45, saturate(sep * 2.0));
		float3 cool = float3(0.56, 0.61, 0.69) * (0.74 + 0.36 * d) * (0.85 + 0.25 * (1.0 - uv.y)) * lerp(0.84, 1.06, zk);
		float3 warm = float3(1.0, 0.52, 0.22);
		float3 col = lerp(cool, warm * 0.92, saturate(tl * 0.95)) + warm * tl * 0.22;
		acc += tr * ak * col;
		tr *= 1.0 - ak;
	}
	// The logo (top left) stays clean.
	float keep = 1.0 - 0.75 * smoothstep(0.42, 0.05, uv.y) * smoothstep(0.34, 0.02, uv.x);
	float dth = (ign(fragpx + 13.7) - 0.5) / 255.0;
	return saturate(float4(acc * keep + dth, (1.0 - tr) * keep + dth));
}

// ---- the fires of the key art.
float fireness(float3 c) { return smoothstep(0.22, 0.55, lum(c)) * saturate((c.r - c.b) * 3.0); }
// x: how much of a fire is here (0..1); y: the flicker of the fires around.
float2 fireMask(float2 iuv, float ia) {
	float m = 0.0, fw = 0.0;
	for (int i = 0; i < 4; i++) {
		float2 dd = (iuv - torch[i].xy) * float2(ia, 1.0);
		dd.y = dd.y + torch[i].z * 0.45; // (the flames stand above the fire's centre)
		float e = exp(-dot(dd, dd) / max(torch[i].z * torch[i].z * 1.6, 0.000001)) * step(0.0001, torch[i].z);
		m += e;
		fw += e * torch[i].w;
	}
	return float2(saturate(m), fw / max(m, 0.0001));
}
// Procedural tongues over the nearest fire (additive, pre-multiplied by their own strength).
float3 flameAt(float2 iuv, float ia, float t) {
	float4 tc = torch[0];
	float best = 1000000.0;
	float sd = 0.0;
	for (int i = 0; i < 4; i++) {
		float2 dd = (iuv - torch[i].xy) * float2(ia, 1.0);
		float d2 = dot(dd, dd) / max(torch[i].z * torch[i].z, 0.000001) + (1.0 - step(0.0001, torch[i].z)) * 1000000.0;
		if (d2 < best) { best = d2; tc = torch[i]; sd = float(i) * 0.37; }
	}
	float2 q = (iuv - tc.xy) * float2(ia, 1.0) / max(tc.z, 0.0001); // one unit: the fire's radius; y grows downwards
	float up = 0.35 - q.y;                                           // 0 at the fire's base
	float n1 = TEXN(float2(q.x * 0.050 + sd, q.y * 0.040 + t * 0.21)).r;         // the sway, rising
	float n2 = TEXN(float2(q.x * 0.170 + sd * 1.7, q.y * 0.110 + t * 0.52)).b;   // the licks, rising faster
	float sway = (n1 - 0.5) * 1.1 * saturate(up * 0.7);
	float wid = lerp(0.60, 0.07, saturate(up / 2.3));
	float body = saturate(1.0 - abs(q.x + sway) / wid);
	float top = (1.15 + 1.5 * n2) * (0.55 + 0.45 * tc.w);
	float v = body * smoothstep(-0.30, 0.15, up) * saturate(1.0 - up / top);
	v = saturate(v * (0.45 + 1.1 * n2));
	float3 col = lerp(float3(0.90, 0.17, 0.02), float3(1.0, 0.55, 0.13), saturate(v * 1.7));
	col = lerp(col, float3(1.0, 0.90, 0.64), saturate(v * 1.6 - 0.55));
	return col * v * v * step(best, 30.0);
}

// ---- bloom: what shines (quarter size), then the chain.
float4 brightPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 iuv = artUv(uv);
	float ia = artAspect();
	float3 c = TEXA(iuv, par.y).rgb * artInside(iuv);
	float2 fm = fireMask(iuv, ia);
	float warm = saturate((c.r - c.b) * 2.2);
	float th = lerp(0.90, 0.42, warm);
	float wgt = smoothstep(th, th + 0.24, lum(c));
	float3 e = c * wgt * lerp(0.45, 0.85 * fm.y, saturate(fm.x * 1.5 + warm * 0.5));
	FX_BRANCH if (fm.x > 0.001) e += flameAt(iuv, ia, scr.z) * 0.35 * scr.w; // (only around a fire)
	e *= 1.0 - 0.5 * TEXR(tLow, uv).a;
	return float4(e, 1.0);
}
float4 downPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 o = srcp.xy;
	float3 s = TEXR(tLow, uv).rgb * 4.0 + TEXR(tLow, uv + o).rgb + TEXR(tLow, uv - o).rgb + TEXR(tLow, uv + float2(o.x, -o.y)).rgb +
	           TEXR(tLow, uv + float2(-o.x, o.y)).rgb;
	return float4(s / 8.0, 1.0);
}
float4 upPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 o = srcp.xy * 0.5;
	float3 s = TEXR(tLow, uv + float2(2.0 * o.x, 0.0)).rgb + TEXR(tLow, uv - float2(2.0 * o.x, 0.0)).rgb + TEXR(tLow, uv + float2(0.0, 2.0 * o.y)).rgb +
	           TEXR(tLow, uv - float2(0.0, 2.0 * o.y)).rgb;
	s += (TEXR(tLow, uv + o).rgb + TEXR(tLow, uv - o).rgb + TEXR(tLow, uv + float2(o.x, -o.y)).rgb + TEXR(tLow, uv + float2(-o.x, o.y)).rgb) * 2.0;
	return float4(s / 12.0, 0.0); // (alpha 0: added over the level it is drawn on)
}

// ---- the picture (full size): fog, the animated fires and the bloom, pre-multiplied over the art SDL drew.
float4 compPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 iuv = artUv(uv);
	float ia = artAspect();
	float t = scr.z;
	float k = scr.w;
	// (four taps half a fog texel apart: the bilinear upsample plus a 2 x 2 box, which hides the depth dither)
	float2 fo = srcp.xy * 0.5;
	float4 fg = (TEXR(tLow, uv + fo) + TEXR(tLow, uv - fo) + TEXR(tLow, uv + float2(fo.x, -fo.y)) + TEXR(tLow, uv + float2(-fo.x, fo.y))) * 0.25;
	float2 fm = fireMask(iuv, ia);
	// The sky (the art's alpha says where and how much, ds-fog-fx-cielo.inc): the picture's own clouds, read a little
	// upwind along a flow that changes slowly from place to place. Two phases half a cycle apart, each shown while it
	// is far from its jump back. Every offset is at most 0.0208 art heights x the mask: inside the sky by construction.
	float3 sky = float3(0.0, 0.0, 0.0);
	float ca = 0.0;
	FX_BRANCH if (cld.x > 0.0) {
		float m = TEXA(iuv, par.y).a * artInside(iuv);
		FX_BRANCH if (m > 0.004) {
			float2 sp = float2(iuv.x * ia, iuv.y); // (art heights)
			float4 nz = TEXN(sp * 0.23 + float2(t * 0.0030, t * 0.0007));
			float2 flow = float2(1.0, 0.36 * (nz.b - 0.5)) * (0.62 + 0.70 * nz.r); // (to the left, as the fog; |flow| < 1.36)
			float ph = t * 0.125 + nz.a * 0.45;
			float p1 = frac(ph), p2 = frac(ph + 0.5);
			float2 o1 = flow * (0.0305 * m * (p1 - 0.5)), o2 = flow * (0.0305 * m * (p2 - 0.5));
			o1.x /= ia;
			o2.x /= ia;
			float3 c = lerp(TEXA(iuv + o1, par.y).rgb, TEXA(iuv + o2, par.y).rgb, abs(1.0 - 2.0 * p1));
			FX_BRANCH if (cld.y > 1.5) {
				// Wisps of a nearer, faster layer: towards a blue-grey that follows the clouds' own brightness
				// (lighter over the dark ones, darker over the bright ones).
				float2 wq = sp * float2(0.50, 0.92) + float2(t * 0.0050, t * 0.0007);
				float w1 = TEXN(wq).r;
				float w2 = TEXN(wq * 2.3 + float2(t * 0.0060, 0.37) + (w1 - 0.5) * 0.06).b;
				float wisp = smoothstep(0.46, 0.92, w1 * 0.62 + w2 * 0.46);
				c = lerp(c, float3(0.60, 0.64, 0.72) * (0.50 + 0.62 * lum(c)), wisp * 0.26 * m);
				c *= 1.0 + 0.14 * (nz.g - 0.5) * m; // (the light through the clouds comes and goes)
			}
			ca = saturate(m * 6.0) * cld.x;
			sky = c * ca;
		}
	}
	// The art's own flames, resampled through a rising noise: they lick upwards and sway. Only around a fire (the
	// rest of the window skips these fetches).
	float3 fire = float3(0.0, 0.0, 0.0);
	float am = 0.0;
	FX_BRANCH if (fm.x > 0.001) {
		float2 nn = TEXN(float2(iuv.x * ia * 2.3, iuv.y * 2.3 + t * 0.30)).rg - 0.5;
		float2 n2 = TEXN(float2(iuv.x * ia * 5.9 + 0.31, iuv.y * 5.9 + t * 0.62)).ba - 0.5;
		float2 off = (nn * float2(0.011, 0.016) + n2 * float2(0.005, 0.007)) * fm.x * k;
		off.y += 0.006 * fm.x * k * (nn.x + 0.5) * (fm.y - 0.80); // (the flames stretch and shrink with the flicker)
		off.x /= ia;
		float3 c0 = TEXA(iuv, par.y).rgb;
		float3 c1 = TEXA(iuv + off, par.y).rgb;
		am = saturate(fm.x * 1.7) * max(fireness(c0), fireness(c1)) * artInside(iuv) * saturate(k * 2.0);
		fire = c1 * lerp(1.0, 0.66 + 0.40 * fm.y, saturate(fm.x * 1.4)) * am + flameAt(iuv, ia, t) * 0.26 * k * artInside(iuv);
	}
	float3 bloom = TEXR(tBloom, uv).rgb * par.w;
	float3 rgb = fg.rgb + (1.0 - fg.a) * (fire + sky * (1.0 - am)) + bloom;
	float a = 1.0 - (1.0 - fg.a) * (1.0 - am) * (1.0 - ca);
	float dth = (h12(fragpx + frac(t) * 61.0) + h12(fragpx * 1.37 + 17.0) - 1.0) / 255.0;
	return float4(rgb + dth, saturate(a + dth));
}

// ---- the embers: six vertices per spark, everything from its number and the time.
void emberVS(float vid, out float4 opos, out float4 ocol, out float2 oluv) {
	float id = floor(vid / 6.0 + 0.01);
	float corner = vid - id * 6.0;
	float cx = (corner > 0.5 && corner < 1.5) || corner > 3.5 ? 1.0 : -1.0;
	float cy = (corner > 1.5 && corner < 3.5) || corner > 4.5 ? 1.0 : -1.0;
	float2 h = h22(float2(id, 3.7));
	float h3 = h12(float2(id, 9.1)), h4 = h12(float2(id, 21.3)), h5 = h12(float2(id, 33.9));
	float t = scr.z, unit = scr.y / 1080.0;
	float kd = h3;                                   // 0 far .. 1 near
	float per = 4.5 + 6.0 * h4;                      // seconds per life
	float cyc = t / per + h.x * 9.0;
	float life = frac(cyc), gen = floor(cyc);        // a new spark each life
	float2 g = h22(float2(id + 0.5, gen + 1.5));
	float g3 = h12(float2(gen + 4.5, id + 7.5));
	float2 born = float2(g.x, 0.52 + 0.55 * g.y) * scr.xy;
	int ti = int(min(g3 * 4.0, 3.5));
	float4 tc = torch[ti];
	if (h5 < 0.34 && tc.z > 0.0001) // a third of them leave a fire
		born = img.xy + (tc.xy + float2((g.x - 0.5) * 3.2 * tc.z / artAspect(), (g.y - 0.8) * 1.2 * tc.z)) * img.zw;
	float rise = lerp(26.0, 75.0, kd) * unit * (0.55 + 0.9 * g.y);
	float drift = rise * (0.08 + 0.50 * g3);
	float age = life * per;
	float wsp = 0.7 + 0.9 * h4;
	float wob = age * wsp + g.x * 6.2831;
	float amp = lerp(7.0, 24.0, kd) * unit;
	float2 pos = born + float2(drift * age + (sin(wob) + sin(wob * 2.7 + 1.3) * 0.3) * amp, -rise * age + cos(wob * 0.8) * amp * 0.4);
	float2 vel = float2(drift + (cos(wob) + cos(wob * 2.7 + 1.3) * 0.81) * amp * wsp, -rise - sin(wob * 0.8) * amp * 0.32 * wsp);
	float2 dir = normalize(vel);
	float rad = lerp(0.8, 2.0, kd) * unit * (0.8 + 0.4 * h.y) * srcp.z;
	float tail = lerp(2.5, 9.0, kd) * unit * (0.6 + 0.8 * h.x);
	float ext = rad * 7.0;
	float along = cx > 0.0 ? ext : -(tail + ext);
	float across = cy * ext;
	float2 px = pos + dir * along + float2(-dir.y, dir.x) * across;
	opos = float4(px.x / scr.x * 2.0 - 1.0, 1.0 - px.y / scr.y * 2.0, 0.0, 1.0);
	oluv = float2(along, across) / rad;
	float fade = smoothstep(0.0, 0.08, life) * (1.0 - smoothstep(0.45, 1.0, life));
	float fk = 0.65 + 0.35 * sin(t * (9.0 + 13.0 * h.x) + h.y * 40.0) * sin(t * (4.3 + 5.0 * h.y) + h3 * 9.0);
	float hot = 1.0 - life;
	float3 col = lerp(float3(0.75, 0.10, 0.02), float3(1.0, 0.50, 0.12), saturate(hot * 1.4));
	col = lerp(col, float3(1.0, 0.88, 0.62), saturate(hot - 0.6) * 2.5);
	float b = fade * fk * (0.55 + 0.9 * h4) * lerp(0.7, 1.0, kd) * (1.0 - 0.25 * kd) * saturate(scr.w * 1.4) * srcp.w;
	ocol = float4(col * b, tail / rad);
}
float4 emberPS(float4 col, float2 luv) {
	float back = luv.x - clamp(luv.x, -col.a, 0.0);
	float d2 = back * back + luv.y * luv.y;
	float taper = 1.0 - 0.6 * saturate(-luv.x / max(col.a, 0.001));
	float core = exp(-d2) * taper;
	float glow = exp(-d2 / 16.0) * 0.22;
	return float4(col.rgb * (core * 1.8 + glow) * smoothstep(49.0, 25.0, d2), 0.0);
}
//<<<FXBODY
)HLSL";

const char* kEntry = R"HLSL(
float4 vs_full(uint id : SV_VertexID) : SV_Position {
	float2 p = float2((id << 1) & 2, id & 2);
	return float4(p * float2(2, -2) + float2(-1, 1), 0, 1);
}
float4 ps_noise(float4 pos : SV_Position) : SV_Target { return noisePS(pos.xy); }
float4 ps_fog(float4 pos : SV_Position) : SV_Target { return fogPS(pos.xy); }
float4 ps_bright(float4 pos : SV_Position) : SV_Target { return brightPS(pos.xy); }
float4 ps_down(float4 pos : SV_Position) : SV_Target { return downPS(pos.xy); }
float4 ps_up(float4 pos : SV_Position) : SV_Target { return upPS(pos.xy); }
float4 ps_comp(float4 pos : SV_Position) : SV_Target { return compPS(pos.xy); }
struct EmberV { float4 pos : SV_Position; float4 col : COLOR0; float2 luv : TEXCOORD0; };
EmberV vs_ember(uint id : SV_VertexID) {
	EmberV o;
	emberVS(float(id), o.pos, o.col, o.luv);
	return o;
}
float4 ps_ember(EmberV v) : SV_Target { return emberPS(v.col, v.luv); }
)HLSL";

// ---- the levels (tools/lanzador-fx/prueba.py has the same numbers).
struct Level {
	int fog_lines;   // the fog's height, at most (and never more than half the window's)
	int slices;      // the march
	int bloom_n;     // levels of the bloom chain
	int bloom_lines; // the first one's height, at most (and never more than a quarter of the window's)
	int embers;
	int every;       // the fog and the bloom are redrawn every n-th frame (the picture every frame)
};
constexpr Level kLevels[4] = {{0, 0, 0, 0, 0, 1}, {270, 4, 2, 180, 60, 2}, {360, 5, 3, 270, 100, 1}, {540, 6, 4, 360, 140, 1}};
// The fires of fondo-launcher.jpg: x, y in the art (0..1) and their radius in art heights.
constexpr float kTorch[4][3] = {{0.011f, 0.497f, 0.046f}, {0.076f, 0.592f, 0.026f}, {0.437f, 0.662f, 0.024f}, {0.965f, 0.690f, 0.024f}};
constexpr double kBudgetMs = 3.0; // more GPU time than this per frame, averaged: one level down
constexpr double kOffMs    = 8.0; // the low level above this: nothing is drawn (the plain art)

struct Tex {
	ID3D11Texture2D*          tex = nullptr;
	ID3D11RenderTargetView*   rtv = nullptr;
	ID3D11ShaderResourceView* srv = nullptr;
	int                       w = 0, h = 0;
};
struct alignas(16) Params {
	float res[4];
	float scr[4];
	float img[4];
	float torch[4][4];
	float par[4];
	float srcp[4];
	float cld[4];
};
enum { kVsFull, kVsEmber, kPsNoise, kPsFog, kPsBright, kPsDown, kPsUp, kPsComp, kPsEmber, kShaders };
const char* const kEntryName[kShaders] = {"vs_full", "vs_ember", "ps_noise", "ps_fog", "ps_bright", "ps_down", "ps_up", "ps_comp", "ps_ember"};

int                      g_mode    = -1;    // -1 not read; 0 off (KYTY_LANZADOR_FX=0); 1 on
int                      g_forced  = 0;     // 1..3: the level asked for (no automatic change)
int                      g_level   = 3;
bool                     g_failed  = false; // something could not be made: the launcher uses ds-fog.inc again
std::atomic<int>         g_compile {0};     // 0 not started, 1 running, 2 done, 3 failed
ID3DBlob*                g_blob[kShaders] {};
ID3D11Device*            g_dev = nullptr;   // (SDL's)
ID3D11VertexShader*      g_vs[2] {};
ID3D11PixelShader*       g_ps[kShaders] {};
ID3D11Buffer*            g_cb      = nullptr;
ID3D11BlendState*        g_blend   = nullptr; // pre-multiplied (and plain adding, with alpha 0)
ID3D11RasterizerState*   g_rs      = nullptr;
ID3D11DepthStencilState* g_dss     = nullptr;
ID3D11SamplerState*      g_wrap    = nullptr;
ID3D11SamplerState*      g_clamp   = nullptr;
ID3D11Query*             g_q_dis   = nullptr; // the passes' GPU time
ID3D11Query*             g_q_a     = nullptr;
ID3D11Query*             g_q_b     = nullptr;
bool                     g_q_wait  = false;
Tex                      g_noise, g_art, g_fog, g_bloom[4];
DXGI_FORMAT              g_bloom_fmt = DXGI_FORMAT_R11G11B10_FLOAT;
int                      g_made_level = -1, g_made_w = 0, g_made_h = 0;
const unsigned char*     g_art_px = nullptr; // the launcher's illustration (RGBA, kept by ImGui)
int                      g_art_w = 0, g_art_h = 0;
const unsigned char*     g_art_made = nullptr;
int                      g_clouds   = -1;    // (nubes) -1 not read; 0 KYTY_LANZADOR_NUBES=0 (the sky stays still); 1 on
bool                     g_sky      = false; // the art's texture carries the sky's mask in its alpha
float                    g_img[4] {};
float                    g_intensity = 1.0f;
double                   g_time      = -1.0; // seconds, set by the launcher's loop (even steps); < 0: the clock
bool                     g_paused    = false; // minimized: no pass is drawn
double                   g_ready_at  = -1.0; // when the first picture was drawn (everything fades in from there)
Uint64                   g_t0        = 0;
unsigned                 g_frame     = 0;
double                   g_t_drawn   = -1.0; // the time the fog and the bloom were last drawn for
double                   g_ms_sum    = 0.0;
int                      g_ms_n = 0, g_ms_skip = 0, g_reports = 0;
double                   g_ms_last   = -1.0; // the last average (for the log and the report)
int                      g_late = 0, g_late_n = 0;

template <class T>
void Release(T*& p) {
	if (p != nullptr) p->Release();
	p = nullptr;
}
void Free(Tex& t) {
	Release(t.srv);
	Release(t.rtv);
	Release(t.tex);
	t.w = t.h = 0;
}

// KYTY_LANZADOR_FX: 0 the old ambience exactly; 1 / 2 / 3 this one at that level; anything else or unset: automatic.
bool Enabled() {
	if (g_mode < 0) {
		g_mode   = 1;
		g_forced = 0;
		if (const char* v = std::getenv("KYTY_LANZADOR_FX"); v != nullptr && v[0] != 0 && v[1] == 0) {
			if (v[0] == '0') g_mode = 0;
			if (v[0] >= '1' && v[0] <= '3') g_forced = v[0] - '0';
		}
		std::printf("[port] launcher fx: %s\n", g_mode == 0 ? "KYTY_LANZADOR_FX=0, the old ambience" : g_forced != 0 ? "level forced" : "automatic level");
	}
	return g_mode == 1;
}

// (nubes) KYTY_LANZADOR_NUBES=0: the sky of the illustration stays still (no mask is made; everything else as it is).
bool Clouds() {
	if (g_clouds < 0) {
		const char* v = std::getenv("KYTY_LANZADOR_NUBES");
		g_clouds      = v != nullptr && v[0] == '0' && v[1] == 0 ? 0 : 1;
		if (g_clouds == 0) std::printf("[port] launcher fx: KYTY_LANZADOR_NUBES=0, the sky stays still\n");
	}
	return g_clouds == 1;
}

// The shaders, compiled on a worker thread as soon as the launcher's window exists.
void Start() {
	if (!Enabled() || g_compile.load() != 0) return;
	g_compile = 1;
	// (detached: compiled off the launcher's thread, so the first frame is never late; Shutdown waits for it)
	std::thread([] {
		HMODULE dll     = LoadLibraryW(L"d3dcompiler_47.dll");
		auto*   compile = dll != nullptr ? reinterpret_cast<pD3DCompile>(GetProcAddress(dll, "D3DCompile")) : nullptr;
		if (compile == nullptr) {
			std::printf("[port] launcher fx: d3dcompiler_47.dll not found\n");
			g_compile = 3;
			return;
		}
		const std::string src = std::string(kHeader) + kBody + kEntry;
		const auto        t0  = std::chrono::steady_clock::now();
		for (int i = 0; i < kShaders; i++) {
			ID3DBlob*     err = nullptr;
			const HRESULT hr  = compile(src.data(), src.size(), "lanzador-fx", nullptr, nullptr, kEntryName[i], i <= kVsEmber ? "vs_4_0" : "ps_4_0", 0, 0,
			                            &g_blob[i], &err);
			if (FAILED(hr)) {
				std::printf("[port] launcher fx: %s not compiled (0x%08lx): %s\n", kEntryName[i], static_cast<unsigned long>(hr),
				            err != nullptr ? static_cast<const char*>(err->GetBufferPointer()) : "");
				Release(err);
				g_compile = 3;
				return;
			}
			Release(err);
		}
		std::printf("[port] launcher fx: %d shaders compiled in %.0f ms (worker thread)\n", static_cast<int>(kShaders),
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
		g_compile = 2;
	}).detach();
}

void FreeTargets() {
	Free(g_fog);
	for (Tex& t: g_bloom) Free(t);
	g_made_level = -1;
	g_made_w = g_made_h = 0;
}
// The device's objects (the launcher's renderer was reset or is going away); the compiled shaders are kept.
void FreeDevice() {
	FreeTargets();
	Free(g_noise);
	Free(g_art);
	g_art_made = nullptr;
	g_sky      = false;
	for (auto*& p: g_vs) Release(p);
	for (auto*& p: g_ps) Release(p);
	Release(g_cb);
	Release(g_blend);
	Release(g_rs);
	Release(g_dss);
	Release(g_wrap);
	Release(g_clamp);
	Release(g_q_dis);
	Release(g_q_a);
	Release(g_q_b);
	g_q_wait = false;
	g_dev    = nullptr; // (SDL's: not ours to release)
}
// Everything, before the game starts: no VRAM and no thread left.
void Shutdown() {
	while (g_compile.load() == 1) SDL_Delay(1); // (the compiler's thread: well under a second)
	FreeDevice();
	for (auto*& b: g_blob) Release(b);
	g_compile  = 0;
	g_failed   = false;
	g_ready_at = -1.0;
	g_time     = -1.0;
	g_paused   = false;
	g_ms_sum   = 0.0;
	g_ms_n = g_ms_skip = g_reports = g_late = g_late_n = 0;
}

bool MakeTex(Tex* t, int w, int h, DXGI_FORMAT fmt, bool mips, const void* pixels) {
	Free(*t);
	D3D11_TEXTURE2D_DESC td {};
	td.Width            = static_cast<UINT>(w);
	td.Height           = static_cast<UINT>(h);
	td.MipLevels        = mips ? 0 : 1;
	td.ArraySize        = 1;
	td.Format           = fmt;
	td.SampleDesc.Count = 1;
	td.Usage            = D3D11_USAGE_DEFAULT;
	td.BindFlags        = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	td.MiscFlags        = mips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0;
	HRESULT hr          = g_dev->CreateTexture2D(&td, nullptr, &t->tex);
	if (SUCCEEDED(hr)) hr = g_dev->CreateRenderTargetView(t->tex, nullptr, &t->rtv);
	if (SUCCEEDED(hr)) hr = g_dev->CreateShaderResourceView(t->tex, nullptr, &t->srv);
	if (FAILED(hr)) {
		Free(*t);
		return false;
	}
	t->w = w;
	t->h = h;
	if (pixels != nullptr) {
		ID3D11DeviceContext* ctx = nullptr;
		g_dev->GetImmediateContext(&ctx);
		if (ctx != nullptr) {
			ctx->UpdateSubresource(t->tex, 0, nullptr, pixels, static_cast<UINT>(w) * 4, 0);
			if (mips) ctx->GenerateMips(t->srv);
			ctx->Release();
		}
	}
	return true;
}

bool MakeDevice() {
	if (g_dev != nullptr) return true;
	ID3D11Device* dev = SDL_RenderGetD3D11Device(FogGpu::g_renderer);
	if (dev == nullptr) {
		std::printf("[port] launcher fx: the renderer is not Direct3D 11\n");
		return false;
	}
	dev->Release(); // (SDL_RenderGetD3D11Device adds a reference; SDL keeps the device alive)
	g_dev      = dev;
	HRESULT hr = S_OK;
	for (int i = 0; i < kShaders && SUCCEEDED(hr); i++) {
		if (i <= kVsEmber) hr = dev->CreateVertexShader(g_blob[i]->GetBufferPointer(), g_blob[i]->GetBufferSize(), nullptr, &g_vs[i]);
		else hr = dev->CreatePixelShader(g_blob[i]->GetBufferPointer(), g_blob[i]->GetBufferSize(), nullptr, &g_ps[i]);
	}
	D3D11_BUFFER_DESC bd {};
	bd.ByteWidth      = sizeof(Params);
	bd.Usage          = D3D11_USAGE_DYNAMIC;
	bd.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	if (SUCCEEDED(hr)) hr = dev->CreateBuffer(&bd, nullptr, &g_cb);
	D3D11_BLEND_DESC bl {};
	bl.RenderTarget[0].BlendEnable           = TRUE;
	bl.RenderTarget[0].SrcBlend              = D3D11_BLEND_ONE;
	bl.RenderTarget[0].DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
	bl.RenderTarget[0].BlendOp               = D3D11_BLEND_OP_ADD;
	bl.RenderTarget[0].SrcBlendAlpha         = D3D11_BLEND_ZERO;
	bl.RenderTarget[0].DestBlendAlpha        = D3D11_BLEND_ONE;
	bl.RenderTarget[0].BlendOpAlpha          = D3D11_BLEND_OP_ADD;
	bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	if (SUCCEEDED(hr)) hr = dev->CreateBlendState(&bl, &g_blend);
	D3D11_RASTERIZER_DESC rd {};
	rd.FillMode        = D3D11_FILL_SOLID;
	rd.CullMode        = D3D11_CULL_NONE;
	rd.DepthClipEnable = TRUE;
	if (SUCCEEDED(hr)) hr = dev->CreateRasterizerState(&rd, &g_rs);
	D3D11_DEPTH_STENCIL_DESC dd {};
	if (SUCCEEDED(hr)) hr = dev->CreateDepthStencilState(&dd, &g_dss);
	D3D11_SAMPLER_DESC sd {};
	sd.Filter         = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sd.MaxLOD         = D3D11_FLOAT32_MAX;
	if (SUCCEEDED(hr)) hr = dev->CreateSamplerState(&sd, &g_wrap);
	sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	if (SUCCEEDED(hr)) hr = dev->CreateSamplerState(&sd, &g_clamp);
	if (SUCCEEDED(hr) && !MakeTex(&g_noise, 256, 256, DXGI_FORMAT_R8G8B8A8_UNORM, false, nullptr)) hr = E_FAIL;
	if (FAILED(hr)) {
		std::printf("[port] launcher fx: Direct3D objects not made (0x%08lx)\n", static_cast<unsigned long>(hr));
		return false;
	}
	// The bloom's format: HDR where the card renders to it (every Direct3D 10 card does), else 8 bits.
	g_bloom_fmt = DXGI_FORMAT_R8G8B8A8_UNORM;
	for (DXGI_FORMAT f: {DXGI_FORMAT_R11G11B10_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT}) {
		UINT sup = 0;
		if (SUCCEEDED(dev->CheckFormatSupport(f, &sup)) && (sup & D3D11_FORMAT_SUPPORT_RENDER_TARGET) != 0 && (sup & D3D11_FORMAT_SUPPORT_BLENDABLE) != 0) {
			g_bloom_fmt = f;
			break;
		}
	}
	// The passes' GPU time (optional: without the queries the level follows the frames' lateness, Frame below).
	D3D11_QUERY_DESC qd {};
	qd.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
	if (FAILED(dev->CreateQuery(&qd, &g_q_dis))) g_q_dis = nullptr;
	qd.Query = D3D11_QUERY_TIMESTAMP;
	if (g_q_dis == nullptr || FAILED(dev->CreateQuery(&qd, &g_q_a)) || FAILED(dev->CreateQuery(&qd, &g_q_b))) {
		Release(g_q_dis);
		Release(g_q_a);
		Release(g_q_b);
	}
	// The card: integrated Intel starts one level down; a software renderer draws nothing.
	g_level = g_forced != 0 ? g_forced : 3;
	IDXGIDevice* xd = nullptr;
	if (SUCCEEDED(dev->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&xd))) && xd != nullptr) {
		IDXGIAdapter* ad = nullptr;
		if (SUCCEEDED(xd->GetAdapter(&ad)) && ad != nullptr) {
			DXGI_ADAPTER_DESC desc {};
			if (SUCCEEDED(ad->GetDesc(&desc))) {
				const auto mb = static_cast<unsigned>(desc.DedicatedVideoMemory >> 20);
				if (g_forced == 0 && desc.VendorId == 0x8086 && mb < 2048) g_level = 2;
				if (g_forced == 0 && desc.VendorId == 0x1414) g_level = 0; // Microsoft Basic Render Driver / WARP
				std::printf("[port] launcher fx: card %04x:%04x, %u MB, level %d%s, bloom format %d, GPU timer %s\n", desc.VendorId, desc.DeviceId, mb, g_level,
				            g_forced != 0 ? " (forced)" : "", static_cast<int>(g_bloom_fmt), g_q_dis != nullptr ? "yes" : "no");
			}
			ad->Release();
		}
		xd->Release();
	}
	g_t0      = SDL_GetPerformanceCounter();
	g_ms_skip = 30;
	return true;
}

bool MakeTargets(int w, int h) {
	if (g_made_level == g_level && g_made_w == w && g_made_h == h) return true;
	FreeTargets();
	const Level& lv = kLevels[g_level];
	const int    fh = std::clamp(std::min(h / 2, lv.fog_lines), 1, 2160), fw = std::max(1, static_cast<int>(std::lround(static_cast<double>(w) * fh / h)));
	const int    bh = std::clamp(std::min(h / 4, lv.bloom_lines), 1, 2160), bw = std::max(1, static_cast<int>(std::lround(static_cast<double>(w) * bh / h)));
	bool         ok = MakeTex(&g_fog, fw, fh, DXGI_FORMAT_R8G8B8A8_UNORM, false, nullptr);
	for (int i = 0; i < lv.bloom_n && ok; i++) ok = MakeTex(&g_bloom[i], std::max(1, bw >> i), std::max(1, bh >> i), g_bloom_fmt, false, nullptr);
	if (!ok) {
		FreeTargets();
		return false;
	}
	g_made_level = g_level;
	g_made_w     = w;
	g_made_h     = h;
	g_frame      = 0;
	std::printf("[port] launcher fx: level %d: window %dx%d, fog %dx%d x%d slices, bloom %dx%d x%d, %d embers%s\n", g_level, w, h, fw, fh, lv.slices, bw, bh,
	            lv.bloom_n, lv.embers, lv.every > 1 ? ", fog and bloom every 2nd frame" : "");
	std::fflush(stdout);
	return true;
}

// One level down (the automatic mode only): the passes cost too much on this card.
void LevelDown(const char* why, double value) {
	if (g_forced != 0 || g_level <= 0) return;
	g_level--;
	g_ms_skip = 30;
	g_ms_sum  = 0.0;
	g_ms_n = g_late = g_late_n = 0;
	std::printf("[port] launcher fx: %s %.2f: level %d -> %d%s\n", why, value, g_level + 1, g_level, g_level == 0 ? " (nothing drawn: the plain art)" : "");
	std::fflush(stdout);
}

// The launcher's loop, once per frame it showed: the time of the ambience (even steps, stopped while the launcher is
// not in front), whether it is minimized, and how late the frame came (used only when the card has no GPU timer).
void Frame(double time, bool paused, double frame_s, double nominal_s) {
	g_time   = time;
	g_paused = paused;
	if (g_q_dis != nullptr || g_forced != 0 || g_level <= 0 || paused || g_ready_at < 0.0 || nominal_s <= 0.0) return;
	if (g_ms_skip > 0) {
		g_ms_skip--;
		return;
	}
	g_late_n++;
	if (frame_s > nominal_s * 1.6) g_late++;
	if (g_late_n >= 120) {
		if (g_late * 100 >= g_late_n * 40) LevelDown("late frames, %", 100.0 * g_late / g_late_n);
		g_late = g_late_n = 0;
	}
}

float Flicker(int i, double t) {
	return static_cast<float>(0.88 + 0.10 * std::sin(t * 7.3 + i * 1.7) + 0.07 * std::sin(t * 13.1 + i * 4.1) +
	                          0.11 * std::sin(t * 2.1 + i * 2.3) * std::sin(t * 0.83 + i));
}

// The ImGui draw callback: SDL's queued draws first, then the passes, with every state SDL relies on put back.
void Callback(const ImDrawList* /*list*/, const ImDrawCmd* /*cmd*/) {
	if (g_failed || g_paused || g_compile.load() != 2) return;
	if (!MakeDevice()) {
		FreeDevice();
		g_failed = true;
		return;
	}
	if (g_level <= 0) { // (too slow even at the low level, or a software renderer: the plain art, nothing held)
		FreeTargets();
		Free(g_art);
		g_art_made = nullptr;
		g_sky      = false;
		return;
	}
	SDL_RenderFlush(FogGpu::g_renderer);
	ID3D11DeviceContext* ctx = nullptr;
	g_dev->GetImmediateContext(&ctx);
	if (ctx == nullptr) return;
	ID3D11RenderTargetView* rtv = nullptr;
	ID3D11DepthStencilView* dsv = nullptr;
	ctx->OMGetRenderTargets(1, &rtv, &dsv);
	int W = 0, H = 0;
	if (rtv != nullptr) {
		ID3D11Resource* r = nullptr;
		rtv->GetResource(&r);
		ID3D11Texture2D* tex = nullptr;
		if (r != nullptr && SUCCEEDED(r->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex)))) {
			D3D11_TEXTURE2D_DESC td {};
			tex->GetDesc(&td);
			W = static_cast<int>(td.Width);
			H = static_cast<int>(td.Height);
			tex->Release();
		}
		Release(r);
	}
	if (W < 16 || H < 16 || !MakeTargets(W, H)) {
		if (W >= 16 && H >= 16) {
			std::printf("[port] launcher fx: targets not made\n");
			FreeDevice();
			g_failed = true;
		}
		Release(rtv);
		Release(dsv);
		ctx->Release();
		return;
	}
	// The illustration, as a texture of ours (the fires are resampled from it; the bloom reads it small, through its mips).
	if (g_art_px != g_art_made || (g_art_px != nullptr && (g_art.w != g_art_w || g_art.h != g_art_h))) {
		Free(g_art);
		g_art_made = g_art_px;
		g_sky      = false;
		if (g_art_px != nullptr && g_art_w > 0 && g_art_h > 0 && g_art_w <= 16384 && g_art_h <= 16384) {
			// (nubes) The sky's mask, found in the picture once, goes in the alpha of this copy (only while it is
			// uploaded: nothing is kept in RAM).
			const unsigned char*       px = g_art_px;
			std::vector<unsigned char> with_mask;
			if (Clouds()) {
				const auto       t0 = std::chrono::steady_clock::now();
				FogFxSky::Result sk;
				const bool       found = FogFxSky::Mask(g_art_px, g_art_w, g_art_h, &sk);
				if (found) {
					const size_t n = static_cast<size_t>(g_art_w) * static_cast<size_t>(g_art_h);
					with_mask.assign(g_art_px, g_art_px + n * 4);
					for (size_t i = 0; i < n; i++) with_mask[i * 4 + 3] = sk.mask[i];
					px = with_mask.data();
				}
				std::printf("[port] launcher fx: sky %s: %.1f %% of the art %dx%d (worked at %dx%d), %.1f ms\n", found ? "found, its clouds drift" : "not found, it stays still",
				            sk.cover * 100.0, g_art_w, g_art_h, sk.ww, sk.wh, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
				std::fflush(stdout);
				g_sky = found;
			}
			if (!MakeTex(&g_art, g_art_w, g_art_h, DXGI_FORMAT_R8G8B8A8_UNORM, true, px)) g_sky = false;
		}
	}
	const bool   have_art = g_art.srv != nullptr;
	const Level& lv       = kLevels[g_level];
	const double now      = g_time >= 0.0 ? g_time : static_cast<double>(SDL_GetPerformanceCounter() - g_t0) / static_cast<double>(SDL_GetPerformanceFrequency());
	if (g_ready_at < 0.0) g_ready_at = now;
	const double t = std::fmod(now, 3600.0);
	// Everything rises in 0.9 s from the first picture (the shaders arrive from their thread a moment after the art).
	float fade = static_cast<float>(std::clamp((now - g_ready_at) / 0.9, 0.0, 1.0));
	fade       = fade * fade * (3.0f - 2.0f * fade);

	// The GPU time of the last measured frame.
	if (g_q_dis != nullptr && g_q_wait) {
		D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj {};
		UINT64                              a = 0, b = 0;
		if (ctx->GetData(g_q_dis, &dj, sizeof(dj), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK && ctx->GetData(g_q_a, &a, sizeof(a), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK &&
		    ctx->GetData(g_q_b, &b, sizeof(b), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK) {
			g_q_wait = false;
			if (dj.Disjoint == FALSE && dj.Frequency > 0 && b >= a) {
				if (g_ms_skip > 0) g_ms_skip--;
				else {
					g_ms_sum += static_cast<double>(b - a) * 1000.0 / static_cast<double>(dj.Frequency);
					g_ms_n++;
				}
			}
		}
	}
	if (g_ms_n >= 120) {
		g_ms_last = g_ms_sum / g_ms_n;
		g_ms_sum  = 0.0;
		g_ms_n    = 0;
		if (g_reports < 3) {
			g_reports++;
			std::printf("[port] launcher fx: GPU %.2f ms per frame (level %d, window %dx%d)\n", g_ms_last, g_level, W, H);
			std::fflush(stdout);
		}
		if (g_ms_last > (g_level == 1 ? kOffMs : kBudgetMs)) {
			g_reports = 0;
			LevelDown("GPU ms per frame", g_ms_last);
		}
	}
	const bool timed = g_q_dis != nullptr && !g_q_wait;
	if (timed) {
		ctx->Begin(g_q_dis);
		ctx->End(g_q_a);
	}

	// Save.
	D3D11_VIEWPORT            vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] {};
	UINT                      nvp = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_RECT                sc[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] {};
	UINT                      nsc = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	ID3D11RasterizerState*    old_rs = nullptr;
	ID3D11BlendState*         old_bs = nullptr;
	FLOAT                     old_bf[4] {};
	UINT                      old_mask = 0;
	ID3D11DepthStencilState*  old_ds   = nullptr;
	UINT                      old_sref = 0;
	ID3D11VertexShader*       old_vs   = nullptr;
	ID3D11PixelShader*        old_ps   = nullptr;
	ID3D11GeometryShader*     old_gs   = nullptr;
	ID3D11Buffer*             old_vcb  = nullptr;
	ID3D11Buffer*             old_pcb  = nullptr;
	ID3D11InputLayout*        old_il   = nullptr;
	ID3D11ShaderResourceView* old_srv[4] {};
	ID3D11SamplerState*       old_smp[2] {};
	D3D11_PRIMITIVE_TOPOLOGY  old_topo {};
	ctx->RSGetViewports(&nvp, vp);
	ctx->RSGetScissorRects(&nsc, sc);
	ctx->RSGetState(&old_rs);
	ctx->OMGetBlendState(&old_bs, old_bf, &old_mask);
	ctx->OMGetDepthStencilState(&old_ds, &old_sref);
	ctx->VSGetShader(&old_vs, nullptr, nullptr);
	ctx->PSGetShader(&old_ps, nullptr, nullptr);
	ctx->GSGetShader(&old_gs, nullptr, nullptr);
	ctx->VSGetConstantBuffers(0, 1, &old_vcb);
	ctx->PSGetConstantBuffers(0, 1, &old_pcb);
	ctx->IAGetInputLayout(&old_il);
	ctx->IAGetPrimitiveTopology(&old_topo);
	ctx->PSGetShaderResources(0, 4, old_srv);
	ctx->PSGetSamplers(0, 2, old_smp);

	// The constants every pass shares.
	Params pm {};
	pm.scr[0] = static_cast<float>(W);
	pm.scr[1] = static_cast<float>(H);
	pm.scr[2] = static_cast<float>(t);
	pm.scr[3] = g_intensity * fade;
	std::memcpy(pm.img, g_img, sizeof(pm.img));
	for (int i = 0; i < 4; i++) {
		pm.torch[i][0] = kTorch[i][0];
		pm.torch[i][1] = kTorch[i][1];
		pm.torch[i][2] = have_art ? kTorch[i][2] : 0.0f; // (no illustration: no fires)
		pm.torch[i][3] = Flicker(i, t);
	}
	const float art_px_w = std::max(1.0f, g_img[2]);
	const auto  art_lod  = [&](int target_w) {
        return have_art ? std::max(0.0f, std::log2(static_cast<float>(g_art.w) / std::max(1.0f, art_px_w * static_cast<float>(target_w) / static_cast<float>(W)))) : 0.0f;
	};
	ID3D11ShaderResourceView* const none[4] {};
	const FLOAT                     zero[4] {};
	ctx->RSSetState(g_rs);
	ctx->OMSetDepthStencilState(g_dss, 0);
	ctx->IASetInputLayout(nullptr);
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	ctx->GSSetShader(nullptr, nullptr, 0);
	ctx->VSSetConstantBuffers(0, 1, &g_cb);
	ctx->PSSetConstantBuffers(0, 1, &g_cb);
	ID3D11SamplerState* const smp[2] = {g_wrap, g_clamp};
	ctx->PSSetSamplers(0, 2, smp);
	// One pass: target, its size, shaders, blending, the four textures (noise, art, low, bloom), vertices.
	const auto pass = [&](ID3D11RenderTargetView* to, ID3D11DepthStencilView* depth, int w, int h, int vs, int ps, bool blend, ID3D11ShaderResourceView* low,
	                      ID3D11ShaderResourceView* bloom, int vertices) {
		pm.res[0] = static_cast<float>(w);
		pm.res[1] = static_cast<float>(h);
		pm.res[2] = 1.0f / static_cast<float>(w);
		pm.res[3] = 1.0f / static_cast<float>(h);
		D3D11_MAPPED_SUBRESOURCE m {};
		if (SUCCEEDED(ctx->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
			std::memcpy(m.pData, &pm, sizeof(pm));
			ctx->Unmap(g_cb, 0);
		}
		ctx->PSSetShaderResources(0, 4, none); // (a target of this pass may still be bound as a texture)
		ctx->OMSetRenderTargets(1, &to, depth);
		D3D11_VIEWPORT v {};
		v.Width    = static_cast<float>(w);
		v.Height   = static_cast<float>(h);
		v.MaxDepth = 1.0f;
		ctx->RSSetViewports(1, &v);
		ctx->OMSetBlendState(blend ? g_blend : nullptr, zero, 0xffffffffu);
		ID3D11ShaderResourceView* const srv[4] = {to == g_noise.rtv ? nullptr : g_noise.srv, g_art.srv, low, bloom};
		ctx->PSSetShaderResources(0, 4, srv);
		ctx->VSSetShader(g_vs[vs], nullptr, 0);
		ctx->PSSetShader(g_ps[ps], nullptr, 0);
		ctx->Draw(static_cast<UINT>(vertices), 0);
	};
	if (g_frame == 0) pass(g_noise.rtv, nullptr, 256, 256, kVsFull, kPsNoise, false, nullptr, nullptr, 3); // (once per set of targets: 0.07 Mpx)
	// (the time stands still while the launcher is not in front: the fog and the bloom made last are shown again)
	const bool still = g_frame != 0 && t == g_t_drawn;
	if (!still && g_frame % static_cast<unsigned>(lv.every) == 0) {
		g_t_drawn = t;
		// The fog.
		pm.par[0] = static_cast<float>(lv.slices);
		pm.par[2] = static_cast<float>(std::fmod(static_cast<double>(g_frame / static_cast<unsigned>(lv.every)) * 0.61803398875, 1.0));
		pass(g_fog.rtv, nullptr, g_fog.w, g_fog.h, kVsFull, kPsFog, false, nullptr, nullptr, 3);
		// What shines, the embers over it, and the chain down and up.
		Tex& b0   = g_bloom[0];
		pm.par[1] = art_lod(b0.w);
		pass(b0.rtv, nullptr, b0.w, b0.h, kVsFull, kPsBright, false, g_fog.srv, nullptr, 3);
		pm.srcp[2] = std::max(1.0f, 0.5f * static_cast<float>(H) / static_cast<float>(b0.h));
		pm.srcp[3] = 0.35f;
		pass(b0.rtv, nullptr, b0.w, b0.h, kVsEmber, kPsEmber, true, nullptr, nullptr, lv.embers * 6);
		for (int i = 1; i < lv.bloom_n; i++) {
			pm.srcp[0] = 1.0f / static_cast<float>(g_bloom[i - 1].w);
			pm.srcp[1] = 1.0f / static_cast<float>(g_bloom[i - 1].h);
			pass(g_bloom[i].rtv, nullptr, g_bloom[i].w, g_bloom[i].h, kVsFull, kPsDown, false, g_bloom[i - 1].srv, nullptr, 3);
		}
		for (int i = lv.bloom_n - 2; i >= 0; i--) {
			pm.srcp[0] = 1.0f / static_cast<float>(g_bloom[i + 1].w);
			pm.srcp[1] = 1.0f / static_cast<float>(g_bloom[i + 1].h);
			pass(g_bloom[i].rtv, nullptr, g_bloom[i].w, g_bloom[i].h, kVsFull, kPsUp, true, g_bloom[i + 1].srv, nullptr, 3);
		}
	}
	g_frame++;
	// The picture, over the art SDL drew in the window, and the embers.
	pm.par[1]  = art_lod(W);
	pm.par[3]  = 0.75f / static_cast<float>(lv.bloom_n) * fade;
	pm.srcp[0] = 1.0f / static_cast<float>(g_fog.w);
	pm.srcp[1] = 1.0f / static_cast<float>(g_fog.h);
	pm.cld[0]  = g_sky && have_art && g_intensity > 0.0f ? fade : 0.0f; // (nubes) the sky's clouds
	pm.cld[1]  = g_level >= 2 ? 2.0f : 1.0f;                            // (the low level: the flow only)
	pass(rtv, dsv, W, H, kVsFull, kPsComp, true, g_fog.srv, g_bloom[0].srv, 3);
	pm.srcp[2] = 1.0f;
	pm.srcp[3] = 1.0f;
	pass(rtv, dsv, W, H, kVsEmber, kPsEmber, true, nullptr, nullptr, lv.embers * 6);
	if (timed) {
		ctx->End(g_q_b);
		ctx->End(g_q_dis);
		g_q_wait = true;
	}

	// Restore.
	ctx->PSSetShaderResources(0, 4, old_srv);
	ctx->PSSetSamplers(0, 2, old_smp);
	ctx->RSSetViewports(nvp, vp);
	ctx->RSSetScissorRects(nsc, sc);
	ctx->RSSetState(old_rs);
	ctx->OMSetBlendState(old_bs, old_bf, old_mask);
	ctx->OMSetDepthStencilState(old_ds, old_sref);
	ctx->VSSetShader(old_vs, nullptr, 0);
	ctx->PSSetShader(old_ps, nullptr, 0);
	ctx->GSSetShader(old_gs, nullptr, 0);
	ctx->VSSetConstantBuffers(0, 1, &old_vcb);
	ctx->PSSetConstantBuffers(0, 1, &old_pcb);
	ctx->IASetInputLayout(old_il);
	ctx->IASetPrimitiveTopology(old_topo);
	for (auto*& p: old_srv) Release(p);
	for (auto*& p: old_smp) Release(p);
	Release(old_rs);
	Release(old_bs);
	Release(old_ds);
	Release(old_vs);
	Release(old_ps);
	Release(old_gs);
	Release(old_vcb);
	Release(old_pcb);
	Release(old_il);
	Release(rtv);
	Release(dsv);
	ctx->Release();
}

// Queued on the background list after the art (as FogGpu::Draw). False: this ambience is not available (switched off,
// or something failed) and the caller draws the old one.
bool Draw(ImDrawList* dl, float W, float H, float img_x, float img_y, float img_w, float img_h, float intensity, const unsigned char* art, int art_w,
          int art_h) {
	if (!Enabled() || g_failed || FogGpu::g_renderer == nullptr) return false;
	if (g_compile.load() == 0) Start();
	if (g_compile.load() == 3) {
		g_failed = true;
		return false;
	}
	if (W <= 0 || H <= 0) return true;
	const ImGuiIO& io = ImGui::GetIO();
	const float    sx = io.DisplayFramebufferScale.x > 0 ? io.DisplayFramebufferScale.x : 1.0f;
	const float    sy = io.DisplayFramebufferScale.y > 0 ? io.DisplayFramebufferScale.y : 1.0f;
	g_img[0]    = img_x * sx;
	g_img[1]    = img_y * sy;
	g_img[2]    = img_w * sx;
	g_img[3]    = img_h * sy;
	g_intensity = intensity;
	g_art_px    = art;
	g_art_w     = art_w;
	g_art_h     = art_h;
	dl->AddCallback(Callback, nullptr);
	dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
	return true;
}

} // namespace FogFx
#endif
