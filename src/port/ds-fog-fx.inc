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
//  - the fog at a low internal size: (until lanzador-fx4: a short march through a 3D field, 4 to 7 slices, front to
//    back, their depth dithered per pixel), each slice lit cold by the sky and warm by the fires of the key art, more
//    tightly at the fires' own depth (the light scatters in the fog); upsampled bilinearly, dithered;
//  - the fires of the key art, animated: the picture's own flames are resampled through a rising noise (they lick and
//    sway), brightened by a flicker computed once per frame, with procedural tongues added over them;
//  - the embers as small quads placed by the vertex shader (a pure function of the time): only the pixels a spark
//    covers are shaded;
//  - bloom: the bright parts of the art (fire first), the flames and the embers, down a chain of 2 to 4 halvings and
//    back up, added over the picture;
//  - the same flicker drives the flames, the fog's warm light and the bloom;
//  - (lanzador-fx3) the sky is a layer BEHIND the scene: this file's copy of the art keeps only what stands in front of
//    it (ds-fog-fx-cielo.inc: a matte made off-line, the painted sky subtracted at the soft edges) and its alpha says
//    how much sky each pixel shows; a pass of its own (at most the art's 768 lines) draws the clouds: a tile quilted from
//    the painted ones, carried by the wind the way the fog goes, in perspective (quicker overhead than low), in up to
//    three layers at different speeds, their shapes pushed about by a slowly changing noise in the clouds' own frame
//    (they billow, tear, close up again: nothing is cross-faded, nothing starts again), their edges lit towards the gap
//    in the storm at the upper right, faint shafts of light when a bright gap passes there, and a dim lightning inside
//    them every 15 to 40 s (FogFxSky::kLightning 0: never). KYTY_LANZADOR_NUBES=0: the painted sky, still.
// (lanzador-fx2) The fires are no longer the painting resampled (it only wobbled): the painted flames are taken out of
// this file's copy of the art once (ds-fog-fx-fuego.inc, with a small atlas of what stands in front of each fire) and
// real flames are drawn in their place, in the picture pass: a bed as wide as the painted fire, 4 to 7 tongues
// side by side that grow, let go and rise away, and the painted flame's own density carried upwards in short lives, each fire breathing on its own and bent by the gusts of the wind; heat haze above
// them, smoke rising into the fog (fog pass), sparks thrown out of them along a swirling wind (ember pass), their
// flickering light on the walls, and their light through the fog and in the bloom. The fog is about twice as thick
// (kFogDensity): rolling banks, a deeper bed in the courtyard, higher banks over the lower third, self-shadowed tops.
// (lanzador-fx4) The picture has its depth: the ground under the horizon, the knight, the giant, the walls; the two figures'
// masks are in ds-fog-fx-planos-datos.inc (made off-line by planos-datos.py). The picture takes the fog in front of what
// each pixel shows, so banks pass behind one figure and before the other and no low-size edge is seen. Dust in that same
// depth (dustAt): specks, flakes of ash that tumble, soft discs near the eye, warm by a fire, hidden by the figures. The
// picture's pieces are made on a worker thread; the compiled shaders are kept in _PipelineCache\lanzador-fx.bin.
// (lanzador-fx5) The fog is banks of low cloud one behind another (fogMarch), each with its crown of lumps, its light and
// its own shade; the fires tint it and it trembles with them. The embers of always are back all over the scene, with more
// of them from the fires, besides the dust.
// (lanzador-fx6) Heavier and more varied: every bank has its own nature, speed and slow cycles (ds-fog-fx-bancos.inc), puffs
// rise and come apart, eddies turn by the legs and the shield.
// Everything is freed in Shutdown (before the game starts): about 20 MB of VRAM while the launcher is open, none after.
#if defined(_WIN32)
#include "port/ds-fog-fx-cielo.inc"
#include "port/ds-fog-fx-fuego.inc"
#include "port/ds-fog-fx-planos-datos.inc"
#include "port/ds-fog-fx-bancos.inc"

namespace FogFx {

// ---- the shaders. (kBody in pieces: MSVC takes at most 16380 characters in one literal.) kBody is the common part; tools/lanzador-fx/prueba.py runs this very text on OpenGL (llvmpipe).
const char* kHeader = R"HLSL(
cbuffer P : register(b0) {
	float4 res;      // this pass' target: w, h, 1/w, 1/h
	float4 scr;      // the window: w, h (pixels), time (s), intensity
	float4 img;      // the key art's rectangle in the window: x, y, w, h (pixels)
	float4 torch[4]; // each fire's light: xy in the art (0..1, the middle of its flames), z radius (art heights; 0: none), w its light now (1: the mean)
	float4 par;      // x fog slices, y the art's mip level for this pass, z the frame's dither offset, w bloom gain
	float4 srcp;     // xy the source's texel (blur passes), z ember radius scale, w ember gain
	float4 cld;      // the sky: x how much of the moving clouds is shown (0: none), y its layers (0: the art's alpha is not a matte), z the lightning's glow now, w its place: x in art heights
	float4 fireA[4]; // (lanzador-fx2) each flame: xy the middle of its base in the art (0..1), z its height, w its width (art heights); z 0: none
	float4 fireB[4]; // x its seed, y how tall it burns now (1: the mean), z how far the wind bends it now, w the slope of what it stands on
	float4 fireC[4]; // its box in the art (its tile of tFire): x0, y0, w, h (0..1)
	float4 fxp;      // x the flames (0 none, 1 simple, 2 full), y the fog's density, z heat haze (0..1), w smoke (0..1)
	float4 spk;      // x ambient embers, y sparks per fire, z the fog's extras (0 / 1), w the wind's gust now (0..1)
	float4 sky2;     // x the lightning's place: y in art heights, y the sky's light on the fog (1: the mean)
	float4 fgp;      // the fog's banks: x how many before the knight, y between him and the giant, z beyond
	float4 dus;      // (lanzador-fx4) the dust: x far specks, y middle ones, z ash flakes, w the nearest, out of focus
	float4 emb;      // (lanzador-fx5) the embers in the air: x how many, y from which one all of them leave a fire
	float4 bkA[9];   // (lanzador-fx6) each fog bank now (ds-fog-fx-bancos.inc): x the wind's way, y up, z turned over, w how much of it
	float4 bkB[9];   // x height, y / z its lumps' scale along and up, w density
	float4 bkC[9];   // its puff: x, height, 1 / radius^2, w how much
	float4 bkD[9];   // x its lumps' bite, y how soft its skin, z its seed
	float4 eddy[3];  // x, y, 1 / radius^2, w how far it has turned (radians)
	float4 fld;      // more or less fog now (-1..1) at the left, the knight, the giant and the right
};
Texture2D tNoise : register(t0);
Texture2D tArt   : register(t1);
Texture2D tLow   : register(t2);
Texture2D tBloom : register(t3);
Texture2D tFire  : register(t4);
Texture2D tCloud : register(t5);
Texture2D tSky   : register(t6);
Texture2D tPlane : register(t7);
Texture2D tFogA  : register(t8);
Texture2D tFogB  : register(t9);
SamplerState sWrap  : register(s0);
SamplerState sClamp : register(s1);
#define TEXN(uv) tNoise.SampleLevel(sWrap, uv, 0)
#define TEXA(uv, lod) tArt.SampleLevel(sClamp, uv, lod)
#define TEXR(t, uv) t.SampleLevel(sClamp, uv, 0)
#define TEXF(uv) tFire.SampleLevel(sClamp, uv, 0)
#define TEXC(uv, lod) tCloud.SampleLevel(sWrap, uv, lod)
#define TEXP(uv, lod) tPlane.SampleLevel(sClamp, uv, lod).rg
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

// Two noises of a point in a slowly changing field (z in slices), one fetch.
float2 n3b(float3 p) {
	float zi = floor(p.z), zf = frac(p.z);
	zf = zf * zf * (3.0 - 2.0 * zf);
	float4 n = TEXN(p.xy + float2(37.0, 17.0) / 256.0 * zi);
	return lerp(n.rb, n.ga, zf) - 0.5;
}

float2 artUv(float2 uv) { return (uv * scr.xy - img.xy) / max(img.zw, float2(1.0, 1.0)); }
float artAspect() { return img.z / max(img.w, 1.0); }
float artInside(float2 iuv) { return step(0.0, iuv.x) * step(iuv.x, 1.0) * step(0.0, iuv.y) * step(iuv.y, 1.0); }

// ---- (lanzador-fx2) the fires. Their light on the picture: x how much brighter (or darker) than the painting it is
// now, y how near a fire (0..1). Each one follows its own breath (torch[i].w).
float2 fireLight(float2 iuv, float ia) {
	float g = 0.0, nr = 0.0;
	for (int i = 0; i < 4; i++) {
		float2 dd = (iuv - torch[i].xy) * float2(ia, 1.0);
		float R = torch[i].z * 3.6;
		float f = exp(-dot(dd, dd) / max(R * R, 0.000001)) * step(0.0001, torch[i].z);
		g += f * (torch[i].w - 1.0);
		nr += f;
	}
	return float2(g, saturate(nr));
}
// Fire i's tile of tFire at a point of its box: x what stands in front of the fire, y the painted flame taken out.
float4 fireTile(int i, float2 tb) {
	float2 tu = clamp(tb, float2(0.5 / 128.0, 0.5 / 128.0), float2(1.0 - 0.5 / 128.0, 1.0 - 0.5 / 128.0));
	return TEXF(float2((float(i) + tu.x) * 0.25, tu.y));
}
// The colour of a flame for its density (0..1.3): light added, red first, then orange, yellow, white; every edge fades
// to nothing by itself (no rim), the core goes over 1 (the bloom takes it).
float3 fireRamp(float r) { return float3(1.65 * r * sqrt(r), 0.98 * r * r * sqrt(r), 0.62 * r * r * r * r * r); }
// Fire i's flames at a point of the art: rgb the light they give (added), a how much of what is behind they hide.
// A bonfire, as wide as the painted one: a continuous bed along its base; several tongues side by side (fxp.x: fewer
// in the simple one), each with its place, height, period and phase, that grow, let go of the base and rise away as
// flamelets; and the painted flame itself, carried upwards by the same air in three staggered lives of 0.5 s, each one
// mirrored and moved at random, so it is never the same picture twice. The rising turbulence bites all of it.
// Units: x half widths of the base, y flame heights from it.
float4 flameOf(int i, float2 iuv, float ia, float t) {
	float4 A = fireA[i];
	float4 B = fireB[i];
	float2 d = (iuv - A.xy) * float2(ia, 1.0);
	float y = -(d.y - B.w * d.x) / max(A.z, 0.0001); // (what it stands on may be tilted)
	float hw = 0.5 * A.w;
	float yp = max(y, 0.0);
	float ht = 0.70 + 0.30 * B.y;                           // the fire's breath
	float x = (d.x + B.z * yp * yp * A.z) / max(hw, 0.0001); // bent by the wind
	float s = B.x * 7.0;
	float big = step(0.040, A.w);
	// The air: a slow sway and two layers of turbulence that rise at different speeds.
	float2 w = TEXN(float2(x * 0.13 + s, y * 0.22 - t * 0.47)).ba - 0.5;
	float n1 = n3(float3(x * 0.34 + s * 1.7 + w.x * 0.22, y * 0.52 - t * 1.25, t * 1.3 + s));
	float n2 = 0.5;
	FX_BRANCH if (fxp.x > 1.5) n2 = TEXN(float2(x * 0.80 + s * 2.3 + w.y * 0.15, y * 1.15 - t * 2.30)).b;
	float n = n1 * 0.62 + n2 * 0.38;
	float xs = x + (w.x * 1.1 + (n1 - 0.5) * 0.7) * saturate(yp * 1.3);
	// The bed.
	float q = saturate(1.0 - pow(abs(x + (n2 - 0.5) * 0.5) / 1.15, 2.6));
	float keep = 1.0 - q * saturate(1.0 - yp / (0.42 + 0.35 * n)) * 0.95;
	// The tongues.
	float cnt = big > 0.5 ? 7.0 : 4.0;
	if (fxp.x < 1.5) cnt = big > 0.5 ? 4.0 : 3.0;
	for (int k = 0; k < 7; k++) {
		float fk = float(k);
		if (fk < cnt) {
			float2 h = h22(float2(fk + 1.3, float(i) * 9.7 + 2.1));
			float per = 0.62 + 0.55 * h.x;
			float cy = t / per + h.y * 5.0;
			float ph = frac(cy);
			float2 r = h22(float2(floor(cy) + 0.7, fk * 3.1 + float(i) * 17.0));
			float cx = ((fk + 0.5) / cnt * 2.0 - 1.0) * 0.86 + (r.x - 0.5) * 0.34;
			float tall = (0.75 + 0.85 * r.y) * (1.0 - 0.38 * cx * cx) * ht * (0.35 + 0.65 * smoothstep(0.0, 0.55, ph));
			float foot = 1.25 * smoothstep(0.52, 1.0, ph) * smoothstep(0.52, 1.0, ph) * tall; // (it lets go of the base)
			float v = (y - foot) / max(tall * (1.0 - 0.45 * smoothstep(0.55, 1.0, ph)), 0.05);
			float wd = (big > 0.5 ? 0.34 : 0.46) * (0.8 + 0.5 * r.x) * sqrt(saturate(1.0 - v)) * (0.35 + 0.65 * smoothstep(-0.25, 0.25, v) + 0.35 * (1.0 - saturate(v * 2.0)));
			float du = (xs - cx * (1.0 - 0.25 * saturate(yp))) / max(wd, 0.02);
			float e = saturate(1.0 - du * du) * saturate(1.15 - v) * smoothstep(-0.30, 0.02, v);
			keep *= 1.0 - 0.92 * e * smoothstep(0.0, 0.18, ph) * (1.0 - smoothstep(0.80, 1.0, ph));
		}
	}
	// The painted flame, carried up.
	float pt = 0.0;
	for (int j = 0; j < 3; j++) {
		float c = t / 0.50 + float(j) / 3.0 + s;
		float g = frac(c);
		float2 r = h22(float2(floor(c) * 1.7 + 0.3, float(j) * 5.0 + float(i) * 11.0));
		float up = g * (0.12 + 0.85 * yp);
		float mir = r.x < 0.5 ? -1.0 : 1.0;
		float2 sp = float2((x + w.x * 1.2 * g * yp + (n2 - 0.5) * 0.5 * g) * mir * (0.92 + 0.16 * r.y) + (r.y - 0.5) * 0.22, max(y, -0.2) - up);
		float2 at = A.xy + float2(sp.x * hw / ia, B.w * sp.x * hw - sp.y * A.z / 1.12);
		float2 tb = (at - fireC[i].xy) / max(fireC[i].zw, float2(0.0001, 0.0001));
		pt += fireTile(i, tb).b * step(0.0, tb.x) * (1.0 - abs(2.0 * g - 1.0)) * 0.667;
	}
	float rho = 1.0 - keep * (1.0 - 0.80 * pt);
	// The turbulence bites: little at the base, a lot at the top.
	rho = rho * 1.36 - (1.0 - n) * (0.62 + 0.30 * saturate(yp * 0.9)) - 0.05 * yp;
	rho = max(rho, 0.0) * smoothstep(-0.34, -0.10, y) * (1.0 - smoothstep(1.9, 2.5, y));
	float3 c3 = fireRamp(rho) * (0.86 + 0.28 * n2);
	float sm = smoothstep(0.9, 1.5, y) * (1.0 - smoothstep(1.7, 2.4, y)) * saturate(1.0 - abs(xs) * 0.8) * smoothstep(0.45, 0.8, n) * fxp.w * saturate(1.0 - rho * 3.0);
	return float4(c3, saturate(smoothstep(0.05, 0.85, rho) * 0.80 + sm * 0.22));
}
// What the fires make of the painting at a point, pre-multiplied (to go under the fog): their light everywhere
// around, and inside each fire's box the painting without its flames, the heat above them, the new flames.
float4 firesAt(float2 iuv, float ia, float t, float k, float3 art, out float3 emit, out float glow) {
	float4 o = float4(0.0, 0.0, 0.0, 0.0);
	emit = float3(0.0, 0.0, 0.0);
	glow = 0.0;
	// (lanzador-fx4: most of the picture is far from every fire: one comparison there, no exponentials)
	float4 qx = (iuv.x - float4(torch[0].x, torch[1].x, torch[2].x, torch[3].x)) * ia;
	float4 qy = iuv.y - float4(torch[0].y, torch[1].y, torch[2].y, torch[3].y);
	float4 qr = float4(torch[0].z, torch[1].z, torch[2].z, torch[3].z) * 3.6;
	float4 qn = step(qx * qx + qy * qy, qr * qr * 6.9);
	FX_BRANCH if (dot(qn, qn) > 0.5 && fxp.x > 0.5) {
	float2 fl = fireLight(iuv, ia);
	FX_BRANCH if (fl.y > 0.004) {
		glow = fl.x * k;
		float g = fl.x * 0.85 * k;
		o = float4(max(g, 0.0) * art * float3(1.0, 0.90, 0.76), max(-g, 0.0));
		for (int i = 0; i < 4; i++) {
			float2 tb = (iuv - fireC[i].xy) / max(fireC[i].zw, float2(0.0001, 0.0001));
			FX_BRANCH if (fireA[i].z > 0.0 && tb.x > 0.0 && tb.x < 1.0 && tb.y > 0.0 && tb.y < 1.0) {
				// (its border fades to the picture SDL drew, except where the box meets the picture's own edge)
				float ex = min(fireC[i].x > 0.0005 ? tb.x : 1.0, fireC[i].x + fireC[i].z < 0.9995 ? 1.0 - tb.x : 1.0);
				float edge = smoothstep(0.0, 0.14, min(ex, min(tb.y, 1.0 - tb.y)));
				float front = fireTile(i, tb).r;
				// The heat above the flames: the wall behind them shimmers a little (only there, never what stands in front).
				float2 d = (iuv - fireA[i].xy) * float2(ia, 1.0) / fireA[i].z;
				float hz = smoothstep(0.8, 1.3, -d.y) * (1.0 - smoothstep(1.9, 2.5, -d.y)) * saturate(1.0 - abs(d.x) / (fireA[i].w / fireA[i].z + 0.25));
				hz *= fxp.z * (1.0 - front) * k;
				float2 off = float2(0.0, 0.0);
				FX_BRANCH if (hz > 0.001) {
					float2 nz = TEXN(float2(d.x * 0.55 + fireB[i].x, -d.y * 0.40 - t * 0.85)).rg - 0.5;
					off = nz * 0.0030 * hz * float2(1.0 / ia, 1.0) * fireA[i].z / 0.05;
				}
				float3 bg = TEXA(iuv + off, par.y).rgb * (1.0 + g);
				float4 f = flameOf(i, iuv, ia, t) * (1.0 - front) * saturate(k * 1.5);
				float3 full = bg * (1.0 - f.a) + f.rgb;
				o = float4(lerp(o.rgb, full, edge), lerp(o.a, 1.0, edge));
				emit += f.rgb * edge;
			}
		}
	}
	}
	return o;
}

)HLSL"
R"HLSL(
// ---- (lanzador-fx5) the fog (low size): banks of low cloud lying in the courtyard, with a body. The picture is given its
// depth (lanzador-fx4): the ground runs away under the horizon, the knight stands at kZk, the giant at kZg, the walls
// behind. The banks stand one behind another at their own depths (fogDepth), some before the knight, some between both,
// some beyond the giant; all of them live in that world, so the near ones pass quicker by themselves. Each has a crown of
// rounded lumps that boil and come apart, gaps, and thin places; it is lit by the gap in the storm from above and the
// right and by each fire from its side, and it shades itself: a point is as dark as there is bank between it and the light.
// Three results, kept as the eye goes in: the fog up to the knight, up to the giant, and up to what is behind. The full-size
// pass takes one or the other by the figures' own masks: their edges are the masks', never the low size's. No dither: no grain.
#define kZk 1.25
#define kZg 2.60
#define kHor 0.887 // the horizon, in art heights
#define kEye 0.0725 // the eye's height over the ground
float3 fogWorld(float2 p, float z) { return float3((p.x - 0.89) * z, (kHor - p.y) * z + kEye, z); }
// How far a pixel sees (behind the figures): the walls at both sides, closing towards the tower; the ground in front.
float fogFar(float2 p) {
	float l = lerp(2.3, 6.6, smoothstep(0.00, 0.95, p.x));
	float r = lerp(7.0, 4.4, smoothstep(1.20, 1.80, p.x));
	float w = lerp(l, r, smoothstep(0.75, 1.25, p.x));
	float g = kEye / max(p.y - kHor, 0.0001);
	return min(w, g);
}
// The depth of bank k of n (na before the knight, nb between the figures, nc beyond).
float fogDepth(int k, int na, int nb, int nc) {
	if (k < na) return lerp(0.66, 1.12, na > 1 ? float(k) / float(na - 1) : 0.75);
	if (k < na + nb) return lerp(1.50, 2.35, nb > 1 ? float(k - na) / float(nb - 1) : 0.5);
	return lerp(2.95, 5.20, nc > 1 ? float(k - na - nb) / float(nc - 1) : 0.35);
}
// (lanzador-fx6) Bank k along the ground: x where there is some (masses and gaps), y how high it stands there (0..1), zw how
// its lumps are pushed about. The same for the point and for the step towards the light: read once.
float4 fogMass(int k, float2 q, float reg) {
	float s = bkD[k].z;
	float4 a = TEXN(float2(q.x * 0.075 + s, s * 1.7 + bkA[k].z * 0.042));
	float lo = 0.54 - 0.42 * bkA[k].w - 0.30 * reg;
	return float4(smoothstep(lo, lo + 0.34, a.r) * (1.0 + 0.45 * reg), a.b, TEXN(q * 0.19 + float2(s * 1.9, s - bkA[k].z * 0.075)).ba - 0.5);
}
// Bank k at a point: x how far under its surface it is (over 0: inside), in the picture's units; y how far under its mean
// height. q: along it and up, in the world's units; p: the picture's (x, height over the horizon); det: the small lumps.
float2 fogBank(int k, float2 q, float2 p, float z, float4 ma, float det) {
	float tall = ma.x * bkB[k].x * (0.22 + 0.35 * ma.y + 1.55 * ma.y * ma.y);
	float env = 0.016 + 0.020 * ma.x + 0.225 * tall / (1.0 + 0.30 * tall) - p.y; // (none over the giant's knee by much)
	// (a puff: a ball that leaves the bank; its own lumps tear it as it goes)
	float2 pd = p - bkC[k].xy;
	env = max(env, (1.0 - dot(pd, pd) * bkC[k].z) * 0.085 - 0.200 * (1.0 - bkC[k].w) - 0.020);
	// (round lumps with creases between them: how far a noise is from its middle; they are pushed about and turn over)
	float2 r = q * bkB[k].yz * (1.0 + 0.62 * saturate(1.6 - z)) + ma.zw * 0.12 + float2(bkD[k].z * 2.3, -bkA[k].y);
	float2 n = n3b(float3(r, bkA[k].z));
	float2 n2 = n * n;
	float ep = 0.034 + 0.060 * saturate(1.7 - z); // (the near ones softer: they are out of focus)
	float l = n2.x / (n2.x + ep) * (0.93 + 4.0 * ep) + n2.y / (n2.y + ep) * 0.42;
	FX_BRANCH if (det > 0.01) {
		float f = TEXN(r * 2.3 + n * 0.20 + bkD[k].z).r - 0.5;
		l += (f * f / (f * f + 0.022) - 0.45) * 0.24 * det;
	}
	return float2(env + (l - 0.62) * (0.080 + 0.105 * ma.x) * bkD[k].x, env);
}
void fogMarch(float2 fragpx, out float4 oa, out float4 ob, out float4 oc) {
	float2 uv = fragpx * res.zw;
	float t = scr.z;
	float2 iuv = artUv(uv);
	float ia = artAspect();
	float2 p = float2(iuv.x * ia, iuv.y);
	float ex = spk.z;
	float zfar = max(fogFar(p), kZk * 0.6);
	// The figures, blurred: rags of the banks hang round their legs (their outline: rising on them, open beside them).
	float2 mc = TEXP(iuv, 4.0);
	float2 cling = mc * (1.0 - mc) * 4.0;
	// The eddies by the legs and the shield: what is there is turned round their middle, less and less outwards (picture units).
	// (where it is dense and where it clears now: four places across the picture, all the banks alike)
	float4 rw = float4(p.x - 0.10, p.x - 0.62, p.x - 1.14, p.x - 1.66);
	rw = exp(-rw * rw * 9.0);
	float reg = dot(rw, fld) / dot(rw, float4(1.0, 1.0, 1.0, 1.0));
	float2 swk = float2(0.0, 0.0), swg = float2(0.0, 0.0);
	FX_BRANCH if (ex > 0.5 && fgp.x + fgp.y + fgp.z > 3.5) {
		for (int j = 0; j < 3; j++) {
			float2 v = p - eddy[j].xy;
			float an = eddy[j].w * exp(-dot(v, v) * eddy[j].z);
			float cs = cos(an) - 1.0, sn = sin(an);
			float2 mv = float2(v.x * cs - v.y * sn, -(v.x * sn + v.y * cs));
			if (j == 0) swk += mv;
			else swg += mv;
		}
	}
	// The light behind the storm (the gap at the upper right): stronger the nearer the ray looks at it.
	float2 gl = p - float2(1.52, 0.10);
	float phase = 0.62 + 0.75 * exp(-dot(gl, gl) * 1.35);
	// The smoke of the fires (beyond the figures): dark, warm at its foot, rising, widening, going downwind.
	float4 smk = float4(0.0, 0.0, 0.0, 0.0);
	FX_BRANCH if (fxp.w > 0.0) {
		for (int i = 0; i < 4; i++) {
			float4 A = fireA[i];
			float2 d = (iuv - A.xy) * float2(ia, 1.0) / max(A.z, 0.0001);
			float up = -d.y;
			FX_BRANCH if (A.z > 0.0 && up > 0.4 && up < 7.5 && abs(d.x) < 5.0) {
				float drift = fireB[i].z * up * 0.8 + (0.03 + 0.07 * spk.w) * up * up;
				float wd = 0.42 + 0.20 * up;
				float xs = (d.x + drift) / wd;
				float2 sq = float2((d.x + drift) * 0.16 + fireB[i].x, up * 0.10 - t * 0.16);
				float sn = n3(float3(sq + (TEXN(sq * 0.6 + float2(0.3, t * 0.015)).ba - 0.5) * 0.20, t * 0.30 + float(i) * 3.0));
				float dd = exp(-xs * xs * 1.3) * smoothstep(0.5, 1.4, up) * (1.0 - smoothstep(3.5, 7.5, up)) * smoothstep(0.25, 0.80, sn) * fxp.w * 0.42 / (0.7 + 0.10 * up);
				float3 sc = lerp(float3(0.78, 0.44, 0.22) * torch[i].w, float3(0.36, 0.36, 0.38), smoothstep(0.9, 3.2, up));
				smk.rgb += (1.0 - smk.a) * sc * dd;
				smk.a += (1.0 - smk.a) * dd;
			}
		}
	}
	// The light of the fires in the air, as the eye sees it: a core and a wide skirt, falling with the distance.
	float4 fx = (p.x - ia * float4(torch[0].x, torch[1].x, torch[2].x, torch[3].x));
	float4 fy = p.y - float4(torch[0].y, torch[1].y, torch[2].y, torch[3].y);
	float4 f2d = fx * fx + fy * fy;
	float4 glows = (0.56 * exp(-f2d * 24.0) + 0.55 * exp(-f2d * 120.0)) * float4(torch[0].w, torch[1].w, torch[2].w, torch[3].w) * step(0.0001, float4(torch[0].z, torch[1].z, torch[2].z, torch[3].z));
	float3 acc = float3(0.0, 0.0, 0.0);
	float tr = 1.0;
	oa = float4(0.0, 0.0, 0.0, 0.0);
	ob = oa;
	int na = int(fgp.x + 0.5), nb = int(fgp.y + 0.5), nc = int(fgp.z + 0.5);
	int n = na + nb + nc;
	float det2 = n > 3 ? 1.0 : 0.0; // (the low level goes without the small lumps)
	for (int k = 0; k < n; k++) {
		float z = fogDepth(k, na, nb, nc);
		float seen = smoothstep(-0.25, 0.35, zfar - z); // (behind a wall: not seen)
		float h = kHor - p.y;                             // (its height over the horizon, in the picture)
		FX_BRANCH if (seen > 0.0 && h < 0.62) {
			float3 P = fogWorld(p, z);
			float hk = exp(-(z - kZk) * (z - kZk) * 4.0), hg = exp(-(z - kZg) * (z - kZg) * 1.6);
			float2 q = P.xy + float2(bkA[k].x, 0.0) + (swk * hk + swg * hg) * z;
			float4 ma = fogMass(k, q, reg);
			float2 bk = fogBank(k, q, float2(p.x, h), z, ma, det2);
			float hang = cling.x * hk * 0.045 + cling.y * hg * 0.050;
			float under = bk.x + hang;
			// Its body: a soft skin, thick at once under it; it lies down on the ground without a line.
			// (deep in the bank a crease is only thinner, never a hole down to what is behind: its edge goes from one to the other)
			float fill = 0.62 * bk.y - 0.004;
			float hv = saturate(0.5 + (fill - under) * 7.0);
			under = lerp(under, fill, hv) + hv * (1.0 - hv) * 0.0714;
			float body = smoothstep(-0.026 - bkD[k].y, 0.058 + bkD[k].y, under);
			float d = body * (0.62 + 10.0 * max(under, 0.0)) * bkB[k].w + 0.020 * smoothstep(0.42, 0.10, h);
			d *= smoothstep(-0.07, 0.10, h + kEye / z + 0.02) * seen * fxp.y;
			// The sky's light, from above and from the right. How its surface turns to it (what is there against what is a step
			// towards the light: lit crowns, dark undersides and creases) and how deep in the bank it is.
			float turn = 0.5, shaft = 0.5;
			FX_BRANCH if (ex > 0.5) {
				float2 st = float2(0.020, 0.026);
				turn = saturate(0.50 + 12.0 * (bk.x - fogBank(k, q + st * z, float2(p.x + st.x, h + st.y), z, ma, det2).x - st.y));
				float2 ck = float2(P.x * 0.80 - P.y * 0.56 + P.z * 0.10, P.z * 0.55 - P.y * 0.16);
				shaft = smoothstep(0.36, 0.72, TEXN(ck * 0.23 + float2(t * 0.0017, t * 0.00045)).r);
			}
			float shade = turn * exp(-max(bk.y, 0.0) * 3.2);
			float3 cool = lerp(float3(0.235, 0.258, 0.300), float3(1.08, 1.12, 1.18) * phase * (0.78 + 0.40 * shaft), shade) * sky2.y;
			// The fires': each one's glow around it, strongest at its own depth, on the side of the lumps it sees; and a haze of
			// its own there, or there would be nothing to light over the banks.
			float4 dz = z - float4(2.10, 3.00, 4.70, 4.20);
			float tl = dot(glows, 1.0 / (1.0 + dz * dz * 0.45));
			d += tl * seen * (0.12 + 0.36 * turn);
			d *= smoothstep(0.62, 0.44, h); // (gone before the height where the banks are no longer looked for: no line)
			tl *= 0.45 + 0.70 * shade;
			float3 col = lerp(cool, float3(1.00, 0.50, 0.20), saturate(tl * 1.6)) + float3(1.0, 0.50, 0.20) * tl * 0.35;
			float ak = 1.0 - exp(-d * scr.w);
			acc += tr * ak * col;
			tr *= 1.0 - ak;
		}
		if (k == na - 1) oa = float4(acc, 1.0 - tr);
		if (k == na + nb - 1) {
			ob = float4(acc, 1.0 - tr);
			acc += tr * smk.rgb;
			tr *= 1.0 - smk.a;
		}
	}
	oc = float4(acc, 1.0 - tr);
	// The logo (top left) stays clean; the figures' heads and the giant's chest keep most of their contrast.
	float keep = 1.0 - 0.75 * smoothstep(0.42, 0.05, uv.y) * smoothstep(0.34, 0.02, uv.x);
	float2 f1 = (iuv - float2(0.305, 0.47)) * float2(ia, 1.0);
	float2 f2 = (iuv - float2(0.655, 0.33)) * float2(ia, 1.0);
	float cap = 0.92 - 0.55 * exp(-dot(f1, f1) * 40.0) - 0.50 * exp(-dot(f2, f2) * 18.0);
	// (never a wall of white: each plane shows through, the figures the most; a soft knee, no flat top)
	float3 lm = float3(0.68, 0.82, 0.92) * float3(cap, cap, 1.0) / 0.92;
	oa *= lm.x * (1.0 - exp(-oa.a / lm.x)) / max(oa.a, 0.0001) * keep;
	ob *= lm.y * (1.0 - exp(-ob.a / lm.y)) / max(ob.a, 0.0001) * keep;
	oc *= lm.z * (1.0 - exp(-oc.a / lm.z)) / max(oc.a, 0.0001) * keep;
	// (rounded up or down at random: no bands in 8 bits)
	float3 dn = float3(h22(fragpx + par.z * 61.0), h12(fragpx * 1.3 + par.z * 47.0)) - 0.5;
	oa = saturate(oa + dn.x / 255.0);
	ob = saturate(ob + dn.y / 255.0);
	oc = saturate(oc + dn.z / 255.0);
}
// The fog a pixel of the window sees: in front of what it shows (the figures' masks are the picture's own edges).
float4 fogSeen(float2 uv, float2 iuv) {
	float4 f = TEXR(tLow, uv);
	FX_BRANCH if (f.a > 0.012) {
	float2 m = TEXP(iuv, 0.0);
	// (their feet go into the banks: no cut there)
	m *= saturate((float2(0.950, 0.90) - iuv.y) * float2(40.0, 18.0));
	FX_BRANCH if (m.x + m.y > 0.003) f = lerp(lerp(f, TEXR(tFogB, uv), m.y), TEXR(tFogA, uv), m.x);
	}
	return f;
}

// ---- bloom: what shines (quarter size), then the chain.
float4 brightPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 iuv = artUv(uv);
	float ia = artAspect();
	float4 c4 = TEXA(iuv, par.y);
	float3 c = c4.rgb * artInside(iuv); // (the copy: the painted flames are gone, the wall's glow is not)
	FX_BRANCH if (cld.y > 0.5) c += TEXR(tSky, uv).rgb * c4.a * artInside(iuv);
	float2 fl = fireLight(iuv, ia);
	float warm = saturate((c.r - c.b) * 2.2);
	float th = lerp(0.90, 0.42, warm);
	float wgt = smoothstep(th, th + 0.24, lum(c));
	float3 e = c * wgt * lerp(0.45, 0.80, saturate(fl.y * 1.5 + warm * 0.5)) * (1.0 + fl.x);
	FX_BRANCH if (fl.y > 0.004 && fxp.x > 0.5) {
		for (int i = 0; i < 4; i++) {
			float2 tb = (iuv - fireC[i].xy) / max(fireC[i].zw, float2(0.0001, 0.0001));
			FX_BRANCH if (fireA[i].z > 0.0 && tb.x > 0.0 && tb.x < 1.0 && tb.y > 0.0 && tb.y < 1.0) e += flameOf(i, iuv, ia, scr.z).rgb * 0.55 * scr.w;
		}
	}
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

)HLSL"
R"HLSL(
// ---- (lanzador-fx3) the sky, behind the scene (its own pass; tSky). Units: art heights; the wind blows to the left, as the fog.
// The colour of the painted sky for its light (0 the darkest belly .. 1 the brightest gap).
float3 skyTint(float l) {
	float3 c = lerp(float3(0.125, 0.150, 0.180), float3(0.385, 0.442, 0.498), smoothstep(0.0, 0.45, l));
	c = lerp(c, float3(0.655, 0.695, 0.735), smoothstep(0.35, 0.72, l));
	return lerp(c, float3(0.955, 0.945, 0.930), smoothstep(0.66, 1.0, l));
}
float4 skyPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 iuv = artUv(uv);
	float4 o = float4(0.0, 0.0, 0.0, 1.0);
	// (only where the scene lets the sky through, and a few px around for the filtering)
	FX_BRANCH if (artInside(iuv) > 0.5 && TEXA(iuv, par.y + 3.0).a > 0.002) {
		float t = scr.z;
		float2 sp = float2(iuv.x * artAspect(), iuv.y);
		// The clouds are a ceiling seen from below: the lower in the picture, the further, smaller and slower.
		float d = lerp(1.0, 0.72, saturate(sp.y / 0.56));
		float2 q = float2((sp.x - 1.15) / d, sp.y * (1.0 + 0.55 * sp.y));
		// The light behind the storm: the gap at the upper right, a lesser one behind the giant, the glow low by the tower.
		float2 g1 = sp - float2(1.60, 0.13), g2 = sp - float2(1.10, 0.09), g3 = sp - float2(1.02, 0.40);
		float glow = exp(-dot(g1, g1) * 9.0) + 0.62 * exp(-dot(g2, g2) * 16.0) + 0.55 * exp(-dot(g3, g3) * 30.0);
		float2 tol = normalize(float2(1.60, -0.28) - sp); // towards the light
		// The far deck: the painted clouds, drifting; pushed about by a noise that changes in their own frame.
		float2 qf = q + float2(t * 0.0150, 0.0);
		float2 wf = n3b(float3(qf * 0.30, t * 0.060)) * 0.045 + n3b(float3(qf * 1.10 + 0.31, t * 0.13)) * 0.012;
		float2 uf = (qf + wf) * float2(0.50, 1.50) * 1.12;
		float2 cf = TEXC(uf, par.y).rg;
		// (the same clouds, small, as the detail of the big ones: billows on the billows)
		FX_BRANCH if (cld.y > 1.5) {
			float2 df = TEXC(uf * 2.5 + float2(0.37, 0.61) + wf * 0.8, par.y + 1.0).rg;
			cf.x += (df.x - df.y) * 0.27;
		}
		float ev = n3b(float3(qf * 0.62 + 0.57, t * 0.075)).x; // (where the deck thins and thickens now)
		float x = saturate((cf.x - 0.40) * 1.85);
		float l = 0.27 + 0.52 * x + 0.55 * ev * (0.35 + x) + glow * (0.08 + 0.40 * x * x);
		// Nearer clouds under it: darker, bigger, twice as quick, tearing and closing up.
		FX_BRANCH if (cld.y > 1.5) {
			float2 qn = q * 0.92 + float2(t * 0.0235 + 0.70, 0.23);
			float2 wn = n3b(float3(qn * 0.34 + 0.13, t * 0.080)) * 0.060;
			FX_BRANCH if (cld.y > 2.5) wn += n3b(float3(qn * 1.50, t * 0.17)) * 0.013;
			float2 un = (qn + wn) * float2(0.50, 1.50) * 0.94;
			float2 cn = TEXC(un, par.y).rg;
			float2 dn = TEXC(un * 2.5 + float2(0.11, 0.23) + wn * 0.8, par.y + 1.0).rg;
			float bare = cn.x;
			cn.x += (dn.x - dn.y) * 0.30;
			float thick = saturate((0.80 - cn.x) * 2.2);
			float hole = n3b(float3(qn * 0.55 + 0.77, t * 0.10)).x;
			float a = smoothstep(0.34, 0.66, thick + hole * 1.25 - 0.12);
			// (its light: how much thinner it gets towards the gap)
			float cl = TEXC(un + tol * float2(0.50, 1.50) * 0.016, par.y + 1.0).x;
			float rim = saturate((cl - bare) * 5.0 + 0.22);
			float ln = 0.11 + 0.55 * saturate((cn.x - 0.40) * 1.9) + 0.16 * saturate((cn.y - 0.45) * 2.0) + rim * (0.12 + 0.40 * saturate(glow)) + glow * 0.10;
			l = lerp(l * (1.0 - 0.20 * a), ln, a * 0.86);
			// A bright seam where the near cloud ends against an open deck.
			l += a * (1.0 - a) * 0.55 * saturate(glow + 0.15) * x;
		}
		FX_BRANCH if (cld.y > 2.5) {
			// Shafts from the gap, when a bright part of the deck is over it.
			float2 gq = float2((1.60 - 1.15) / 0.93 + t * 0.0150, 0.13 * 1.07);
			float open = smoothstep(0.60, 0.80, TEXC(gq * float2(0.50, 1.50) * 1.12, 5.0).x);
			float ray = TEXN(tol * 0.50 + float2(t * 0.0035, t * 0.0021)).r * TEXN(tol * 1.20 + float2(0.4 - t * 0.0052, 0.1)).b;
			float away = length(sp - float2(1.60, -0.28));
			l += smoothstep(0.24, 0.52, ray) * open * smoothstep(0.30, 0.46, away) * exp(-away * away * 2.4) * 0.30;
		}
		l = 0.52 + (l - 0.52) * 1.16;
		l = min(l, 1.0 - 0.32 * exp(-max(l - 0.68, 0.0) / 0.32)); // (the brightest gaps keep their shapes)
		float3 c = skyTint(saturate(l));
		c = lerp(c, float3(0.50, 0.56, 0.62), 0.48 * smoothstep(0.24, 0.52, sp.y)); // (haze, low)
		// The lightning: inside the clouds, more through the thin ones, never on its own.
		FX_BRANCH if (cld.z > 0.0) {
			float2 lq = (sp - float2(cld.w, sky2.x)) * float2(1.0, 1.35);
			c += float3(0.60, 0.72, 0.95) * cld.z * exp(-dot(lq, lq) * 14.0) * (0.10 + 0.55 * cf.y * x + 0.12 * cf.y) * 1.1 * (1.0 - 0.95 * c);
		}
		o.rgb = c + (ign(fragpx) - 0.5) / 255.0;
	}
	return saturate(o);
}
)HLSL"
R"HLSL(
// ---- the picture (full size): the fires, the sky, the fog and the bloom, pre-multiplied over the art SDL drew.
float4 compPS(float2 fragpx) {
	float2 uv = fragpx * res.zw;
	float2 iuv = artUv(uv);
	float ia = artAspect();
	float t = scr.z;
	float k = scr.w;
	float4 fg = fogSeen(uv, iuv);
	// (lanzador-fx3) The sky, behind the scene: what stands in front of it (the copy of the art, without its own sky) plus
	// the moving one through what is left. A pixel with no sky in it is not touched.
	float3 sky = float3(0.0, 0.0, 0.0);
	float ca = 0.0;
	float4 fr = TEXA(iuv, par.y);
	FX_BRANCH if (cld.x > 0.0) {
		ca = saturate(fr.a * 24.0) * cld.x * artInside(iuv);
		FX_BRANCH if (ca > 0.0) sky = (fr.rgb + TEXR(tSky, uv).rgb * fr.a) * ca;
	}
	// (lanzador-fx2) The fires: their light, the painting without its flames and the new flames (under the fog).
	float3 emit;
	float glow;
	float4 fire = firesAt(iuv, ia, t, k, fr.rgb, emit, glow) * artInside(iuv);
	// (lanzador-fx5: the lit fog trembles with its flame here, at once: the low pass' average would smooth it away)
	fg.rgb *= 1.0 + 2.2 * glow * saturate((fg.r - fg.b) * 6.0);
	float3 under = fire.rgb + (1.0 - fire.a) * sky;
	float ua = fire.a + (1.0 - fire.a) * ca;
	float3 bloom = TEXR(tBloom, uv).rgb * par.w;
	// (the flames shine through the fog more than the stone does: part of their light is scattered forward)
	float3 rgb = fg.rgb + (1.0 - fg.a) * under + fg.a * emit * 0.55 * artInside(iuv) + bloom;
	float a = fg.a + (1.0 - fg.a) * ua;
	float2 dn = h22(fragpx + frac(t) * 61.0);
	float dth = (dn.x + dn.y - 1.0) / 255.0;
	return float4(rgb + dth, saturate(a + dth));
}

// ---- the particles: six vertices each, everything from its number and the time. The first spk.x are the dust and the
// ash in the air (lanzador-fx4, dustAt); then spk.y per fire, the sparks that leave the flames (lanzador-fx2): fast,
// pushed about by a swirling (curl) wind, cooling.
float2 curlAt(float2 q, float tt, float s) {
	float a1 = 1.9 * q.x + 0.8 * tt + s, b1 = 1.4 * q.y - 1.1 * tt + 2.0 * s, c1 = 3.3 * q.x - 2.1 * q.y + 1.7 * tt + 3.0 * s;
	float dx = 1.9 * cos(a1) * cos(b1) + 0.45 * 3.3 * cos(c1);
	float dy = -1.4 * sin(a1) * sin(b1) - 0.45 * 2.1 * cos(c1);
	return float2(dy, -dx); // (the curl of the stream function: swirls, no sources or sinks)
}
// (lanzador-fx4) DUSTPOS One particle of the air: it hangs in the fog's own world (fogWorld), so its depth gives its size, its
// speed and its focus. Four kinds: far specks (behind the figures), middle ones, flakes of ash that tumble, and a few so
// near the eye that they are only soft discs. It crosses the picture with the wind (a new place each time it comes in,
// always outside of the picture: nothing is born or dies in view), swirled by a curl noise shared by its neighbours.
// The fires light what passes near them, in depth too; elsewhere it is the grey of the sky.
void dustAt(float id, float t, float unit, out float2 pos, out float rad, out float3 col, out float alpha, out float4 ext, out float2 rot) {
	float kind = id < dus.x ? 0.0 : (id < dus.x + dus.y ? 1.0 : (id < dus.x + dus.y + dus.z ? 2.0 : 3.0));
	float2 h = h22(float2(id * 1.37 + 0.5, 3.7));
	float2 h2 = h22(float2(id * 2.11 + 4.5, 17.3));
	float2 h3 = h22(float2(id + 8.5, 41.9));
	float z = kind < 0.5 ? lerp(2.7, 5.6, h.y * h.y) : (kind < 1.5 ? lerp(1.0, 2.5, h.y) : (kind < 2.5 ? lerp(0.62, 1.9, h.y * h.y) : lerp(0.24, 0.40, h.y)));
	float ia = artAspect();
	float mg = 0.10;
	float wide = ia + 2.0 * mg;
	float v = 0.053 / z * (0.65 + 0.7 * h2.x);          // (the fog's wind, seen from here)
	float cyc = t * v / wide + h.x;
	float gen = floor(cyc), run = frac(cyc);
	float2 g = h22(float2(gen + 1.5, id * 1.91 + 2.5));
	float y0 = kind > 2.5 ? lerp(0.10, 1.0, g.y) : lerp(1.02, 0.02, pow(g.y, 1.35)); // (more of it low, where the fog is)
	float age = run * wide / v;                          // seconds since it came in
	float2 p = float2(ia + mg - run * wide, y0 + (kind > 1.5 && kind < 2.5 ? 0.0065 : -0.0022) * (age - 0.5 * wide / v) / z * (0.5 + h2.y));
	float2 c1 = curlAt(p * 1.6 + float2(t * 0.05, 0.0), t * 0.22, 1.0 + z * 0.35);
	float2 c2 = curlAt(p * 5.2, t * 0.55, h3.x * 1.4 + z);
	p += (c1 * 0.0125 + c2 * (kind > 1.5 ? 0.0042 : 0.0026)) / max(z, 0.45);
	pos = img.xy + float2(p.x / ia, p.y) * img.zw;
	// Its size (px) and its focus: sharp from the knight to the walls, a disc the nearer it is to the eye.
	float r0 = kind < 0.5 ? lerp(1.00, 1.70, h3.y * h3.y) : (kind < 1.5 ? lerp(1.35, 2.7, h3.y * h3.y) : (kind < 2.5 ? lerp(2.3, 5.4, h3.y * h3.y) * 1.25 / sqrt(z) : lerp(12.0, 34.0, h3.y * h3.y)));
	float coc = kind > 2.5 ? r0 * 0.5 : max(1.0 / z - 0.95, 0.0) * 6.0;
	r0 *= unit;
	coc *= unit;
	rad = sqrt(r0 * r0 + coc * coc);
	float thin = r0 * r0 / max(rad * rad, 0.0001);
	// The light on it.
	float3 P = fogWorld(p, z);
	float tl = 0.0;
	for (int i = 0; i < 4; i++) {
		float zf = i == 0 ? 2.10 : (i == 1 ? 3.0 : (i == 2 ? 4.7 : 4.2));
		float3 d = P - fogWorld(torch[i].xy * float2(ia, 1.0), zf);
		float r2 = dot(d, d);
		tl += torch[i].w * step(0.0001, torch[i].z) * exp(-r2 * 0.30) / (0.22 + r2 * 1.1);
	}
	float2 gl = p - float2(1.52, 0.10);
	float sky = (0.55 + 0.75 * exp(-dot(gl, gl) * 1.35)) * sky2.y;
	// A flake tumbles: its face turns away and back, and shines as it turns to the light.
	float face = 1.0, glint = 0.0;
	rot = float2(1.0, 0.0);
	if (kind > 1.5 && kind < 2.5) {
		float sp = 0.5 + 1.3 * h2.y;
		float tu = t * sp + h.x * 40.0 + 0.7 * sin(t * 0.63 * sp + h.y * 20.0);
		face = 0.22 + 0.78 * abs(cos(tu));
		glint = pow(abs(sin(tu * 1.0 + 0.6)), 14.0);
		float an = h3.x * 6.2831 + t * sp * 0.45 * (h2.x > 0.5 ? 1.0 : -1.0) + 0.5 * sin(tu * 0.7);
		rot = float2(cos(an), sin(an));
	}
	float3 grey = float3(0.86, 0.87, 0.88) * sky;
	float warm = saturate(tl * 1.15);
	tl = tl / (1.0 + 0.9 * tl); // (lanzador-fx5: warm, never burnt out)
	float3 lux = grey * (kind > 1.5 && kind < 2.5 ? 0.62 + 0.95 * glint : 0.95) * (1.0 - 0.45 * warm) + float3(1.25, 0.60, 0.22) * tl * (0.80 + 0.8 * glint);
	alpha = kind < 0.5 ? 0.30 + 0.65 * h2.y * h2.y : (kind < 1.5 ? 0.32 + 0.62 * h2.y * h2.y : (kind < 2.5 ? 0.55 + 0.40 * h2.y : 0.090 + 0.090 * h2.x));
	alpha *= kind > 2.5 ? 1.0 : lerp(1.0, max(thin, 0.10), 0.92);
	alpha *= lerp(1.0, 1.35, warm);
	// (a slow swell, each its own: it turns in the air, it passes through a shaft)
	alpha *= 0.62 + 0.38 * sin(t * (0.35 + 0.5 * h2.x) + h.x * 50.0);
	// (not in front of the logo nor the faces; not under the ground)
	float2 wv = pos / scr.xy;
	alpha *= 1.0 - 0.75 * smoothstep(0.42, 0.10, wv.y) * smoothstep(0.34, 0.10, wv.x);
	alpha *= smoothstep(0.0, 0.03, P.y) * saturate(scr.w * 1.4);
	alpha = saturate(alpha);
	col = lux * alpha;
	alpha *= kind > 1.5 && kind < 2.5 ? 0.85 : 0.55; // (dust: light scattered more than a thing that covers)
	ext = float4(kind < 1.5 ? 1.0 : (kind < 2.5 ? 2.0 : 3.0), clamp(coc / max(rad, 0.0001), 0.0, 1.0), face, z);
	rot = rot * float2(1.0, 1.0);
	if (kind > 1.5 && kind < 2.5) ext.w = z + 100.0 * floor(h3.x * 60.0); // (its outline's number, over 100)
}
void emberVS(float vid, out float4 opos, out float4 ocol, out float2 oluv, out float4 oext) {
	float id = floor(vid / 6.0 + 0.01);
	float corner = vid - id * 6.0;
	float cx = (corner > 0.5 && corner < 1.5) || corner > 3.5 ? 1.0 : -1.0;
	float cy = (corner > 1.5 && corner < 3.5) || corner > 4.5 ? 1.0 : -1.0;
	float t = scr.z, unit = scr.y / 1080.0;
	float2 pos = float2(0.0, 0.0), vel = float2(0.0, -1.0);
	float rad = 1.0, tail = 1.0, b = 0.0;
	float3 col = float3(0.0, 0.0, 0.0);
	if (id < spk.x) {
		float2 rot;
		float alpha;
		float4 ext;
		dustAt(id, t, unit, pos, rad, col, alpha, ext, rot);
		float ex = rad + 1.0;
		float2 lp = float2(cx, cy) * ex;
		// (a flake: narrower the more it is turned)
		float2 qp = ext.x > 1.5 && ext.x < 2.5 ? float2(lp.x, lp.y) : lp;
		float2 px = pos + float2(rot.x * qp.x - rot.y * qp.y, rot.y * qp.x + rot.x * qp.y);
		opos = float4(px.x / scr.x * 2.0 - 1.0, 1.0 - px.y / scr.y * 2.0, 0.0, 1.0);
		oluv = lp / rad;
		ocol = float4(col, alpha) * srcp.w;
		oext = float4(ext.x, max(ext.y, min(1.0 / rad, 1.0)), ext.z, ext.w);
	} else {
	if (id < spk.x + 4.0 * spk.y) {
		// A spark of fire fi: born low in the flames, thrown up (slowed by the air, then only its buoyancy), carried by
		// the swirls and the wind; white-hot, then orange, red, gone. Units: that flame's height, y up from its base.
		float j = id - spk.x;
		float fi = j - 4.0 * floor(j / 4.0 + 0.01);
		int ii = int(fi + 0.5);
		float4 A = fireA[ii];
		float hs = h12(float2(j, 5.3)), hs2 = h12(float2(j, 8.9));
		float per = 0.7 + 2.6 * hs * hs;
		float cyc = t / per + hs2 * 7.0;
		float life = frac(cyc), gen = floor(cyc);
		float2 g = h22(float2(j * 1.7 + 0.3, gen + 2.5));
		float g3 = h12(float2(gen * 1.3 + 0.7, j + 3.1));
		float age = life * per;
		float sj = fireB[ii].x + 6.2831 * h12(float2(j, 41.7)); // (each spark its own swirl: they do not travel in a bunch)
		float2 p0 = float2((g.x - 0.5) * A.w / max(A.z, 0.0001) * 0.95, 0.10 + 0.75 * g.y);
		float v0 = 1.0 + 4.6 * g3 * g3, tau = 0.45, buoy = 0.55;
		float windx = -(0.25 + 0.75 * spk.w) * (0.6 + 0.8 * g.y);
		float2 dsum = float2(0.0, 0.0);
		for (int k = 0; k < 5; k++) {
			float a = age * (float(k) + 0.5) / 5.0;
			float2 q = p0 + dsum + float2(windx * a, v0 * tau * (1.0 - exp(-a / tau)) + buoy * a);
			dsum += curlAt(q, t - age + a, sj) * 0.55 * (age / 5.0);
		}
		float2 lp = p0 + dsum + float2(windx * age, v0 * tau * (1.0 - exp(-age / tau)) + buoy * age);
		float2 lv = curlAt(lp, t, sj) * 0.55 + float2(windx, v0 * exp(-age / tau) + buoy);
		float sc = A.z * img.w; // px per flame height
		pos = img.xy + A.xy * img.zw + float2(lp.x, -lp.y) * sc;
		vel = float2(lv.x, -lv.y) * sc;
		float fine = h12(float2(gen + 0.9, j * 2.3 + 1.0));
		rad = (0.30 + 0.38 * fine * fine) * unit * srcp.z;
		tail = clamp(length(vel) * (0.006 + 0.016 * h12(float2(j + 3.0, gen))), rad * 0.5, 9.0 * unit);
		float hot = 1.0 - life;
		col = lerp(float3(0.55, 0.06, 0.01), float3(1.0, 0.42, 0.08), smoothstep(0.15, 0.55, hot));
		col = lerp(col, float3(1.0, 0.86, 0.55), smoothstep(0.60, 0.95, hot));
		float tw = 0.75 + 0.25 * sin(t * (17.0 + 11.0 * g.x) + g.y * 30.0);
		b = smoothstep(0.0, 0.05, life) * (1.0 - smoothstep(0.45, 1.0, life)) * tw * (0.35 + 0.85 * fine) * step(0.0001, A.z);
	} else {
		// (lanzador-fx5) The embers of always, all over the scene, besides the dust: they rise with the wind, glow and go out.
		float eid = id - spk.x - 4.0 * spk.y;
		float2 h = h22(float2(eid, 3.7));
		float h3 = h12(float2(eid, 9.1)), h4 = h12(float2(eid, 21.3)), h5 = h12(float2(eid, 33.9));
		float kd = h3;                                   // 0 far .. 1 near
		float per = 4.5 + 6.0 * h4;                      // seconds per life
		float cyc = t / per + h.x * 9.0;
		float life = frac(cyc), gen = floor(cyc);        // a new spark each life
		float2 g = h22(float2(eid + 0.5, gen + 1.5));
		float g3 = h12(float2(gen + 4.5, eid + 7.5));
		float2 born = float2(g.x, 0.52 + 0.55 * g.y) * scr.xy;
		int ti = int(min(g3 * 4.0, 3.5));
		float4 tc = torch[ti];
		if ((h5 < 0.34 || eid >= emb.y) && tc.z > 0.0001) // a third of them leave a fire, and all the ones added in lanzador-fx5
			born = img.xy + (tc.xy + float2((g.x - 0.5) * 3.2 * tc.z / artAspect(), (g.y - 0.8) * 1.2 * tc.z)) * img.zw;
		float rise = lerp(26.0, 75.0, kd) * unit * (0.55 + 0.9 * g.y);
		float drift = rise * (0.08 + 0.50 * g3);
		float age = life * per;
		float wsp = 0.7 + 0.9 * h4;
		float wob = age * wsp + g.x * 6.2831;
		float amp = lerp(7.0, 24.0, kd) * unit;
		pos = born + float2(drift * age + (sin(wob) + sin(wob * 2.7 + 1.3) * 0.3) * amp, -rise * age + cos(wob * 0.8) * amp * 0.4);
		vel = float2(drift + (cos(wob) + cos(wob * 2.7 + 1.3) * 0.81) * amp * wsp, -rise - sin(wob * 0.8) * amp * 0.32 * wsp);
		rad = lerp(0.8, 2.0, kd) * unit * (0.8 + 0.4 * h.y) * srcp.z;
		tail = lerp(2.5, 9.0, kd) * unit * (0.6 + 0.8 * h.x);
		float fade = smoothstep(0.0, 0.08, life) * (1.0 - smoothstep(0.45, 1.0, life));
		float fk = 0.65 + 0.35 * sin(t * (9.0 + 13.0 * h.x) + h.y * 40.0) * sin(t * (4.3 + 5.0 * h.y) + h3 * 9.0);
		float hot = 1.0 - life;
		col = lerp(float3(0.75, 0.10, 0.02), float3(1.0, 0.50, 0.12), saturate(hot * 1.4));
		col = lerp(col, float3(1.0, 0.88, 0.62), saturate(hot - 0.6) * 2.5);
		b = fade * fk * (0.55 + 0.9 * h4) * lerp(0.7, 1.0, kd) * (1.0 - 0.25 * kd);
	}
	float2 dir = normalize(vel + float2(0.0, -0.0001));
	float ext = rad * 7.0;
	float along = cx > 0.0 ? ext : -(tail + ext);
	float across = cy * ext;
	float2 px = pos + dir * along + float2(-dir.y, dir.x) * across;
	opos = float4(px.x / scr.x * 2.0 - 1.0, 1.0 - px.y / scr.y * 2.0, 0.0, 1.0);
	oluv = float2(along, across) / rad;
	ocol = float4(col * b * saturate(scr.w * 1.4) * srcp.w, tail / rad);
	oext = float4(0.0, 0.0, 0.0, 0.0);
	}
}
float4 emberPS(float2 fragpx, float4 col, float2 luv, float4 ext) {
	if (ext.x > 0.5) {
		// (lanzador-fx4) Dust: a disc with an edge as soft as it is out of focus (one pixel at least); a flake: a torn
		// outline, narrower as it turns; the nearest ones: a lens' disc, its rim a little brighter.
		float z = ext.w;
		float r;
		if (ext.x > 1.5 && ext.x < 2.5) {
			float n = floor(z * 0.01);
			z -= n * 100.0;
			float2 q = float2(luv.x, luv.y / max(ext.z, 0.05));
			float a = atan2(q.y, q.x + 0.0001);
			float edge = 0.80 + 0.13 * sin(a * 2.0 + n) + 0.07 * sin(a * 3.0 + n * 2.3);
			r = length(q) / edge;
			r = 1.0 + (r - 1.0) * lerp(1.0, ext.z, 0.4);
		} else r = length(luv);
		float soft = ext.y;
		float d = 1.0 - smoothstep(1.0 - max(soft, 0.75), 1.0 + soft * 0.35, r); // (lanzador-fx5: never a hard disc)
		if (ext.x > 2.5) d = (1.0 - smoothstep(0.35, 1.0, r)) * (0.80 + 0.35 * r * r);
		// What stands in front of it hides it.
		float2 m = TEXP(artUv(fragpx * res.zw), 0.0);
		d *= (1.0 - m.x * step(kZk, z)) * (1.0 - m.y * step(kZg, z));
		return col * d;
	}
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
struct Fog3 { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
Fog3 ps_fog(float4 pos : SV_Position) {
	Fog3 o;
	fogMarch(pos.xy, o.a, o.b, o.c);
	return o;
}
float4 ps_bright(float4 pos : SV_Position) : SV_Target { return brightPS(pos.xy); }
float4 ps_down(float4 pos : SV_Position) : SV_Target { return downPS(pos.xy); }
float4 ps_up(float4 pos : SV_Position) : SV_Target { return upPS(pos.xy); }
float4 ps_sky(float4 pos : SV_Position) : SV_Target { return skyPS(pos.xy); }
float4 ps_comp(float4 pos : SV_Position) : SV_Target { return compPS(pos.xy); }
struct EmberV { float4 pos : SV_Position; float4 col : COLOR0; float2 luv : TEXCOORD0; nointerpolation float4 ext : TEXCOORD1; };
EmberV vs_ember(uint id : SV_VertexID) {
	EmberV o;
	emberVS(float(id), o.pos, o.col, o.luv, o.ext);
	return o;
}
float4 ps_ember(EmberV v) : SV_Target { return emberPS(v.pos.xy, v.col, v.luv, v.ext); }
)HLSL";

// ---- the levels (tools/lanzador-fx/prueba.py has the same numbers).
struct Level {
	int fog_lines;   // the fog's height, at most (and never more than half the window's)
	int steps[3];    // (lanzador-fx5) the fog's banks: before the knight, between him and the giant, beyond
	int bloom_n;     // levels of the bloom chain
	int bloom_lines; // the first one's height, at most (and never more than a quarter of the window's)
	int dust[4];     // (lanzador-fx4) far specks, middle ones, flakes of ash, discs near the eye
	int embers[2];   // (lanzador-fx5) the glowing ones all over the scene (the count of always), and more from the fires
	int every;       // the fog and the bloom are redrawn every n-th frame (the picture every frame)
	int sparks;      // (lanzador-fx2) sparks per fire
	int flames;      // 1 simple (one layer of turbulence), 2 full (two layers, heat haze, smoke)
	int extra;       // the banks' light and shade, the shafts
	int sky_lines;   // (lanzador-fx3) the sky pass' height, at most (the art's own is 768)
	int sky_layers;  // 1 one drifting deck, 2 the near scud over it, 3 the shafts and the fine tearing too
};
constexpr Level kLevels[4] = {{0, {0, 0, 0}, 0, 0, {0, 0, 0, 0}, {0, 0}, 1, 0, 0, 0, 0, 0},
                              {184, {1, 1, 1}, 2, 180, {80, 44, 30, 4}, {60, 16}, 2, 5, 1, 1, 480, 1},
                              {240, {1, 1, 2}, 3, 270, {180, 100, 60, 8}, {100, 30}, 2, 10, 2, 1, 640, 2},
                              {540, {2, 3, 4}, 4, 360, {330, 180, 110, 14}, {140, 50}, 1, 16, 2, 1, 768, 3}};
// (lanzador-fx2) How thick the fog is: 1 the look this was tuned for (about twice the first lanzador-fx's), 0.5 half.
constexpr float kFogDensity = 1.0f;
// (lanzador-fx2) The new flames' height against the painted ones' (the tongues go over it; the width: Fire::wide).
constexpr float kFlameTall = 1.0f;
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
	float fireA[4][4];
	float fireB[4][4];
	float fireC[4][4];
	float fxp[4];
	float spk[4];
	float sky2[4];
	float fgp[4];
	float dst[4];
	float emb[4];
	float bank[4][FogFxBanks::kBanks][4];
	float eddy[3][4];
	float fld[4];
};
enum { kVsFull, kVsEmber, kPsNoise, kPsFog, kPsBright, kPsDown, kPsUp, kPsComp, kPsEmber, kPsSky, kShaders };
const char* const kEntryName[kShaders] = {"vs_full", "vs_ember", "ps_noise", "ps_fog", "ps_bright", "ps_down", "ps_up", "ps_comp", "ps_ember", "ps_sky"};

int                      g_mode    = -1;    // -1 not read; 0 off (KYTY_LANZADOR_FX=0); 1 on
int                      g_forced  = 0;     // 1..3: the level asked for (no automatic change)
int                      g_level   = 3;
bool                     g_failed  = false; // something could not be made: the launcher uses ds-fog.inc again
std::atomic<int>         g_compile {0};     // 0 not started, 1 running, 2 done, 3 failed
std::vector<char>        g_code[kShaders];  // the compiled shaders
std::string              g_cache;           // (lanzador-fx4) the file that keeps them ("": none)
bool                     g_from_cache = false;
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
Tex                      g_noise, g_art, g_bloom[4];
Tex                      g_fogs[3];       // (lanzador-fx4) the fog up to the knight, up to the giant, beyond
double                   g_fog_at  = -1.0; // the time it was drawn for (< 0: none yet)
Tex                      g_plane;         // (lanzador-fx4) the figures' masks (R the knight, G the giant)
Tex                      g_fire;          // (lanzador-fx2) the fires' atlas (ds-fog-fx-fuego.inc); none: no fires
FogFxFire::Box           g_fire_box[4] {}; // each fire's box in the art (its tile)
DXGI_FORMAT              g_bloom_fmt = DXGI_FORMAT_R11G11B10_FLOAT;
int                      g_made_level = -1, g_made_w = 0, g_made_h = 0;
const unsigned char*     g_art_px = nullptr; // the launcher's illustration (RGBA, kept by ImGui)
int                      g_art_w = 0, g_art_h = 0;
const unsigned char*     g_art_made = nullptr;
// (lanzador-fx4) The art's copy without its sky and its painted flames, the clouds' tile, the fires' atlas, the figures'
// masks: made on a worker thread (about 60 ms that were the first frame's), then uploaded and freed.
struct Prep {
	std::vector<unsigned char> art, planes;
	FogFxSky::Result           sky;
	FogFxFire::Result          fire;
	bool                       sky_ok = false, fire_ok = false;
	int                        w = 0, h = 0, pw = 0, ph = 0;
};
Prep                     g_prep;
std::atomic<int>         g_prep_state {0};  // 0 none, 1 running, 2 ready
int                      g_clouds   = -1;    // (nubes) -1 not read; 0 KYTY_LANZADOR_NUBES=0 (the sky stays still); 1 on
bool                     g_sky      = false; // the art's copy is only what stands in front of the sky (its alpha: the sky)
Tex                      g_cloud, g_skyrt;    // (lanzador-fx3) the clouds' tile, the sky pass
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

// (nubes) KYTY_LANZADOR_NUBES=0: the painted sky, still (nothing of the sky layer is made; everything else as it is).
bool Clouds() {
	if (g_clouds < 0) {
		const char* v = std::getenv("KYTY_LANZADOR_NUBES");
		g_clouds      = v != nullptr && v[0] == '0' && v[1] == 0 ? 0 : 1;
		if (g_clouds == 0) std::printf("[port] launcher fx: KYTY_LANZADOR_NUBES=0, the sky stays still\n");
	}
	return g_clouds == 1;
}

uint64_t Fnv(const void* data, size_t n, uint64_t h = 0xcbf29ce484222325ull) {
	const auto* p = static_cast<const unsigned char*>(data);
	for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001b3ull;
	return h;
}
// (lanzador-fx4) The compiled shaders kept between starts (_PipelineCache\lanzador-fx.bin, only where that folder already
// is): used only when made from this very text and whole; anything else and they are compiled again.
bool ReadCache(uint64_t key) {
	if (g_cache.empty()) return false;
	std::ifstream in(std::filesystem::u8path(g_cache), std::ios::binary);
	std::string   d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	uint64_t      h[2] {};
	if (d.size() < sizeof(h) + 4 * kShaders || d.size() > (4u << 20)) return false;
	std::memcpy(h, d.data(), sizeof(h));
	if (h[0] != key || h[1] != Fnv(d.data() + sizeof(h), d.size() - sizeof(h))) return false;
	uint32_t len[kShaders] {};
	std::memcpy(len, d.data() + sizeof(h), sizeof(len));
	size_t at = sizeof(h) + sizeof(len), all = at;
	for (const uint32_t n: len) all += n;
	if (all != d.size()) return false;
	for (int i = 0; i < kShaders; i++) {
		g_code[i].assign(d.data() + at, d.data() + at + len[i]);
		at += len[i];
	}
	return true;
}
void WriteCache(uint64_t key) {
	std::error_code             ec;
	const std::filesystem::path f = std::filesystem::u8path(g_cache);
	if (g_cache.empty() || !std::filesystem::is_directory(f.parent_path(), ec)) return;
	std::string d;
	for (const auto& c: g_code) {
		const auto n = static_cast<uint32_t>(c.size());
		d.append(reinterpret_cast<const char*>(&n), sizeof(n));
	}
	for (const auto& c: g_code) d.append(c.data(), c.size());
	const uint64_t h[2] = {key, Fnv(d.data(), d.size())};
	std::filesystem::path tmp = f;
	tmp += ".tmp";
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		out.write(reinterpret_cast<const char*>(h), sizeof(h));
		out.write(d.data(), static_cast<std::streamsize>(d.size()));
		if (!out.good()) return;
	}
	std::filesystem::rename(tmp, f, ec);
	if (ec) std::filesystem::remove(tmp, ec);
}

// The picture's pieces, on their own thread (Prep). The picture itself (kept by ImGui) outlives it: Shutdown waits.
void StartPrep(const unsigned char* px, int w, int h) {
	if (px == nullptr || w <= 0 || h <= 0 || w > 16384 || h > 16384) return;
	g_prep_state   = 1;
	const bool sky = Clouds();
	std::thread([px, w, h, sky] {
		const auto   t0 = std::chrono::steady_clock::now();
		const size_t n  = static_cast<size_t>(w) * static_cast<size_t>(h);
		g_prep          = {};
		g_prep.w        = w;
		g_prep.h        = h;
		g_prep.art.assign(px, px + n * 4);
		if (sky) {
			int        mw = 0, mh = 0, tw = 0, th = 0, ch = 0;
			stbi_uc*   matte = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(FogFxSkyData::kMatte), FogFxSkyData::kMatteBytes, &mw, &mh, &ch, 1);
			stbi_uc*   tile  = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(FogFxSkyData::kTile), FogFxSkyData::kTileBytes, &tw, &th, &ch, 1);
			const bool data  = matte != nullptr && tile != nullptr && mw == FogFxSkyData::kArtW && mh == FogFxSkyData::kArtH && tw == FogFxSkyData::kTileW &&
			                  th == FogFxSkyData::kTileH;
			g_prep.sky_ok = data && FogFxSky::Prepare(px, g_prep.art.data(), w, h, matte, tile, &g_prep.sky);
			stbi_image_free(matte);
			stbi_image_free(tile);
			std::printf("[port] launcher fx: sky %s: %.1f %% of the art %dx%d (difference with its signature %d)\n",
			            g_prep.sky_ok ? "behind the scene, its clouds move" : "not this picture's, it stays still", g_prep.sky.cover * 100.0, w, h, g_prep.sky.off);
		}
		g_prep.fire_ok = FogFxFire::Prepare(g_prep.art.data(), w, h, &g_prep.fire);
		// (the figures' masks are this picture's: with another one, none, the fog lies over all of it)
		int off = 0;
		if (FogFxSky::Same(px, w, h, &off)) {
			int      kw = 0, kh = 0, gw = 0, gh = 0, ch = 0;
			stbi_uc* k = stbi_load_from_memory(FogFxPlanesData::kKnight, FogFxPlanesData::kKnightBytes, &kw, &kh, &ch, 1);
			stbi_uc* g = stbi_load_from_memory(FogFxPlanesData::kGiant, FogFxPlanesData::kGiantBytes, &gw, &gh, &ch, 1);
			if (k != nullptr && g != nullptr && kw == FogFxPlanesData::kW && kh == FogFxPlanesData::kH && gw == kw && gh == kh) {
				g_prep.pw = kw;
				g_prep.ph = kh;
				g_prep.planes.assign(static_cast<size_t>(kw) * kh * 4, 0);
				for (size_t i = 0; i < static_cast<size_t>(kw) * kh; i++) {
					g_prep.planes[i * 4]     = k[i];
					g_prep.planes[i * 4 + 1] = g[i];
				}
			}
			stbi_image_free(k);
			stbi_image_free(g);
		}
		std::printf("[port] launcher fx: fires: %s, %d px of painted flame taken out; figures in depth: %s; picture prepared in %.0f ms (worker thread)\n",
		            g_prep.fire_ok ? "procedural flames" : "not made (no flames)", g_prep.fire.changed, g_prep.pw > 0 ? "yes" : "no (another picture)",
		            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
		std::fflush(stdout);
		g_prep_state = 2;
	}).detach();
}

// The shaders, compiled on worker threads as soon as the launcher's window exists (or read from the last start's).
void Start(const std::string& cache = std::string(), const unsigned char* art = nullptr, int art_w = 0, int art_h = 0) {
	if (!Enabled() || g_compile.load() != 0) return;
	g_compile = 1;
	if (!cache.empty()) g_cache = cache;
	if (art != nullptr && g_prep_state.load() == 0) StartPrep(art, art_w, art_h);
	// (detached: off the launcher's thread, so the first frame is never late; Shutdown waits for it)
	std::thread([] {
		const auto        t0  = std::chrono::steady_clock::now();
		const auto        ms  = [t0] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
		const std::string src = std::string(kHeader) + kBody + kEntry;
		const uint64_t    key = Fnv(src.data(), src.size(), 0x9e3779b97f4a7c15ull + kShaders);
		if ((g_from_cache = ReadCache(key))) {
			std::printf("[port] launcher fx: %d shaders read from %s in %.1f ms\n", static_cast<int>(kShaders), "_PipelineCache\\lanzador-fx.bin", ms());
			std::fflush(stdout);
			g_compile = 2;
			return;
		}
		HMODULE dll     = LoadLibraryW(L"d3dcompiler_47.dll");
		auto*   compile = dll != nullptr ? reinterpret_cast<pD3DCompile>(GetProcAddress(dll, "D3DCompile")) : nullptr;
		if (compile == nullptr) {
			std::printf("[port] launcher fx: d3dcompiler_47.dll not found\n");
			g_compile = 3;
			return;
		}
		std::atomic<int>  next {0};
		std::atomic<bool> bad {false};
		const auto        work = [&] {
            for (int i = next++; i < kShaders && !bad; i = next++) {
                ID3DBlob*     code = nullptr;
                ID3DBlob*     err  = nullptr;
                const HRESULT hr   = compile(src.data(), src.size(), "lanzador-fx", nullptr, nullptr, kEntryName[i], i <= kVsEmber ? "vs_4_0" : "ps_4_0", 0, 0,
				                             &code, &err);
                if (FAILED(hr) || code == nullptr) {
                    std::printf("[port] launcher fx: %s not compiled (0x%08lx): %s\n", kEntryName[i], static_cast<unsigned long>(hr),
					            err != nullptr ? static_cast<const char*>(err->GetBufferPointer()) : "");
                    bad = true;
                } else {
                    const auto* p = static_cast<const char*>(code->GetBufferPointer());
                    g_code[i].assign(p, p + code->GetBufferSize());
                }
                Release(code);
                Release(err);
            }
		};
		const int                threads = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 4);
		std::vector<std::thread> pool;
		for (int i = 1; i < threads; i++) pool.emplace_back(work);
		work();
		for (auto& t: pool) t.join();
		if (bad) {
			g_compile = 3;
			return;
		}
		std::printf("[port] launcher fx: %d shaders compiled in %.0f ms (%d worker threads)\n", static_cast<int>(kShaders), ms(), threads);
		std::fflush(stdout);
		WriteCache(key);
		g_compile = 2;
	}).detach();
}

void FreeTargets() {
	for (Tex& t: g_fogs) Free(t);
	g_fog_at = -1.0;
	Free(g_skyrt);
	for (Tex& t: g_bloom) Free(t);
	g_made_level = -1;
	g_made_w = g_made_h = 0;
}
// The device's objects (the launcher's renderer was reset or is going away); the compiled shaders are kept.
void FreeDevice() {
	FreeTargets();
	Free(g_noise);
	Free(g_art);
	Free(g_fire);
	Free(g_cloud);
	Free(g_plane);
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
	while (g_compile.load() == 1 || g_prep_state.load() == 1) SDL_Delay(1); // (the workers: well under a second)
	FreeDevice();
	for (auto& c: g_code) std::vector<char>().swap(c);
	g_prep       = {};
	g_prep_state = 0;
	g_compile    = 0;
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
		if (i <= kVsEmber) hr = dev->CreateVertexShader(g_code[i].data(), g_code[i].size(), nullptr, &g_vs[i]);
		else hr = dev->CreatePixelShader(g_code[i].data(), g_code[i].size(), nullptr, &g_ps[i]);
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
	bool         ok = true;
	for (Tex& t: g_fogs) ok = ok && MakeTex(&t, fw, fh, DXGI_FORMAT_R8G8B8A8_UNORM, false, nullptr);
	if (ok && Clouds()) {
		const int sh = std::clamp(std::min(h, lv.sky_lines), 1, 2160);
		ok           = MakeTex(&g_skyrt, std::max(1, static_cast<int>(std::lround(static_cast<double>(w) * sh / h))), sh, DXGI_FORMAT_R8G8B8A8_UNORM, false, nullptr);
	}
	for (int i = 0; i < lv.bloom_n && ok; i++) ok = MakeTex(&g_bloom[i], std::max(1, bw >> i), std::max(1, bh >> i), g_bloom_fmt, false, nullptr);
	if (!ok) {
		FreeTargets();
		return false;
	}
	g_made_level = g_level;
	g_made_w     = w;
	g_made_h     = h;
	g_frame      = 0;
	std::printf("[port] launcher fx: level %d: window %dx%d, fog %dx%d in 3 depths, %d+%d+%d banks (density %.2f%s), bloom %dx%d x%d, dust %d+%d+%d+%d, %d embers + %d sparks per fire, flames %s%s\n", g_level, w,
	            h, fw, fh, lv.steps[0], lv.steps[1], lv.steps[2], static_cast<double>(kFogDensity), lv.extra != 0 ? ", shafts and self-shadow" : "", bw, bh, lv.bloom_n, lv.dust[0],
	            lv.dust[1], lv.dust[2], lv.dust[3], lv.embers[0] + lv.embers[1], lv.sparks,
	            lv.flames >= 2 ? "full (haze, smoke)" : "simple", lv.every > 1 ? ", fog and bloom every 2nd frame" : "");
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

// (lanzador-fx2) A smooth noise of the time, -1..1, that never repeats: each fire's breath, the wind's gusts
// (tools/lanzador-fx/prueba.py has the same functions).
double Noise1(double x) {
	const auto   h = [](double n) {
        const double v = std::sin(n * 127.1 + 311.7) * 43758.5453;
        return (v - std::floor(v)) * 2.0 - 1.0;
	};
	const double i = std::floor(x), f = x - i;
	const double u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
	return h(i) + (h(i + 1.0) - h(i)) * u;
}
// How tall fire i burns now (1: the mean): slow swells, quicker flutters, each fire on its own.
double FireTall(int i, double t) {
	return 1.0 + 0.16 * Noise1(t * 1.7 + 11.0 * i) + 0.09 * Noise1(t * 4.3 + 7.1 * i + 3.0) + 0.05 * Noise1(t * 9.7 + 2.3 * i + 5.0);
}
// Its light now (1: the mean, what the painting shows): follows the flames, with a quick flicker of its own.
double FireLightNow(int i, double t) { return 1.0 + 0.55 * (FireTall(i, t) - 1.0) + 0.06 * Noise1(t * 7.9 + 4.4 * i + 9.0); }
// The wind's gusts, 0..1: mostly calm, now and then a few seconds of a stronger push (the fires lean, the smoke and the
// sparks go further).
double Gust(double t) {
	const double g = 0.5 * Noise1(t * 0.13 + 2.0) + 0.3 * Noise1(t * 0.37 + 5.0);
	const double u = std::clamp((g - 0.05) / 0.55, 0.0, 1.0);
	return u * u * (3.0 - 2.0 * u);
}
// How far the wind bends fire i now (its top, in flame heights, to the left as the fog goes).
double FireLean(int i, double t, double gust) { return 0.03 + 0.15 * gust * (0.85 + 0.1 * i) + 0.03 * Noise1(t * 0.9 + 3.3 * i); }

// The ImGui draw callback: SDL's queued draws first, then the passes, with every state SDL relies on put back.
void Callback(const ImDrawList* /*list*/, const ImDrawCmd* /*cmd*/) {
	if (g_failed || g_paused || g_compile.load() != 2) return;
	if (!MakeDevice()) {
		FreeDevice();
		if (g_from_cache) { // (the kept shaders were not taken: compiled again, once)
			std::error_code ec;
			std::filesystem::remove(std::filesystem::u8path(g_cache), ec);
			g_from_cache = false;
			g_compile    = 0;
			Start();
			return;
		}
		g_failed = true;
		return;
	}
	if (g_level <= 0) { // (too slow even at the low level, or a software renderer: the plain art, nothing held)
		FreeTargets();
		Free(g_art);
		Free(g_fire);
		Free(g_cloud);
		Free(g_plane);
		if (g_prep_state.load() == 2) g_prep = {}, g_prep_state = 0;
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
	// The illustration's pieces, as textures of ours (Prep: the art without its sky and its flames, and what goes with it).
	if (g_art_px != g_art_made || (g_art_px != nullptr && (g_art.w != g_art_w || g_art.h != g_art_h))) {
		if (g_art_px != nullptr && g_prep_state.load() != 2) {
			// (not ready yet: the plain art meanwhile; after a device reset it is made again)
			if (g_prep_state.load() == 0) StartPrep(g_art_px, g_art_w, g_art_h);
			if (g_prep_state.load() != 0) {
				Release(rtv);
				Release(dsv);
				ctx->Release();
				return;
			}
		}
		Free(g_art);
		Free(g_cloud);
		Free(g_fire);
		Free(g_plane);
		g_art_made = g_art_px;
		g_sky      = false;
		if (g_art_px != nullptr && g_prep_state.load() == 2) {
			if (g_prep.fire_ok && MakeTex(&g_fire, 4 * FogFxFire::kTile, FogFxFire::kTile, DXGI_FORMAT_R8G8B8A8_UNORM, false, g_prep.fire.atlas.data()))
				for (int i = 0; i < 4; i++) g_fire_box[i] = g_prep.fire.box[i];
			// (the copy's alpha says where the sky is: without the clouds' tile it would show nothing there)
			g_sky = g_prep.sky_ok && MakeTex(&g_cloud, FogFxSkyData::kTileW, FogFxSkyData::kTileH, DXGI_FORMAT_R8G8B8A8_UNORM, true, g_prep.sky.tile.data());
			if (g_prep.pw > 0) MakeTex(&g_plane, g_prep.pw, g_prep.ph, DXGI_FORMAT_R8G8B8A8_UNORM, true, g_prep.planes.data());
			if ((g_prep.sky_ok && !g_sky) || !MakeTex(&g_art, g_prep.w, g_prep.h, DXGI_FORMAT_R8G8B8A8_UNORM, true, g_prep.art.data())) {
				g_sky = false;
				Free(g_art);
				Free(g_fire);
				g_art.w = g_art_w; // (not tried again every frame)
				g_art.h = g_art_h;
			}
			g_prep       = {};
			g_prep_state = 0;
		}
	}
	const bool   have_art = g_art.srv != nullptr;
	const bool   fires    = have_art && g_fire.srv != nullptr;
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
	ID3D11ShaderResourceView* old_srv[10] {};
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
	ctx->PSGetShaderResources(0, 10, old_srv);
	ctx->PSGetSamplers(0, 2, old_smp);

	// The constants every pass shares.
	Params pm {};
	pm.scr[0] = static_cast<float>(W);
	pm.scr[1] = static_cast<float>(H);
	pm.scr[2] = static_cast<float>(t);
	pm.scr[3] = g_intensity * fade;
	std::memcpy(pm.img, g_img, sizeof(pm.img));
	// (lanzador-fx2) The fires: where (ds-fog-fx-fuego.inc), how they burn now. Their light is the fog's warm light too.
	const double gust = Gust(t);
	for (int i = 0; i < 4; i++) {
		const FogFxFire::Fire& f = FogFxFire::kFires[i];
		const double           light = FireLightNow(i, t);
		pm.torch[i][0]               = f.x;
		pm.torch[i][1]               = f.y - 0.45f * f.h;
		pm.torch[i][2]               = have_art ? 0.75f * f.h : 0.0f; // (no illustration: no fires)
		pm.torch[i][3]               = static_cast<float>(light);
		pm.fireA[i][0]               = f.x;
		pm.fireA[i][1]               = f.y;
		pm.fireA[i][2]               = fires ? f.h * kFlameTall : 0.0f;
		pm.fireA[i][3]               = f.w * f.wide;
		pm.fireB[i][0]               = 0.173f + 0.291f * static_cast<float>(i);
		pm.fireB[i][1]               = static_cast<float>(FireTall(i, t));
		pm.fireB[i][2]               = static_cast<float>(FireLean(i, t, gust));
		pm.fireB[i][3]               = f.slope;
		pm.fireC[i][0]               = g_fire_box[i].x0;
		pm.fireC[i][1]               = g_fire_box[i].y0;
		pm.fireC[i][2]               = g_fire_box[i].w;
		pm.fireC[i][3]               = g_fire_box[i].h;
	}
	pm.fxp[0] = fires ? static_cast<float>(lv.flames) : 0.0f;
	pm.fxp[1] = kFogDensity;
	pm.fxp[2] = lv.flames >= 2 ? 1.0f : 0.0f; // heat haze
	pm.fxp[3] = fires && lv.flames >= 2 ? 1.0f : 0.0f; // smoke
	const float dust = static_cast<float>(lv.dust[0] + lv.dust[1] + lv.dust[2] + lv.dust[3]);
	for (int i = 0; i < 4; i++) pm.dst[i] = static_cast<float>(lv.dust[i]);
	pm.emb[0] = static_cast<float>(lv.embers[0] + (fires ? lv.embers[1] : 0));
	pm.emb[1] = static_cast<float>(lv.embers[0]);
	pm.spk[0] = dust;
	pm.spk[1] = fires ? static_cast<float>(lv.sparks) : 0.0f;
	pm.spk[2] = static_cast<float>(lv.extra);
	pm.spk[3] = static_cast<float>(gust);
	// (lanzador-fx3) The sky.
	const bool sky   = g_sky && have_art && g_cloud.srv != nullptr && g_skyrt.rtv != nullptr && g_intensity > 0.0f;
	pm.cld[0]        = sky ? fade : 0.0f;
	pm.cld[1]        = sky ? static_cast<float>(lv.sky_layers) : 0.0f;
	const double lit = sky ? FogFxSky::Lightning(t, &pm.cld[3], &pm.sky2[0]) : 0.0;
	pm.cld[2]        = static_cast<float>(lit);
	pm.sky2[1]       = sky ? static_cast<float>(1.0 + 0.05 * Noise1(t * 0.11 + 9.0) + 0.10 * lit) : 1.0f;
	const int spark_vertices = (4 * (fires ? lv.sparks : 0) + lv.embers[0] + (fires ? lv.embers[1] : 0)) * 6; // (what shines: the fires' sparks and the embers)
	const float art_px_w = std::max(1.0f, g_img[2]);
	const auto  art_lod  = [&](int target_w) {
        return have_art ? std::max(0.0f, std::log2(static_cast<float>(g_art.w) / std::max(1.0f, art_px_w * static_cast<float>(target_w) / static_cast<float>(W)))) : 0.0f;
	};
	ID3D11ShaderResourceView* const none[10] {};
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
	// One pass: target, its size, shaders, blending, the textures, vertices.
	// (lanzador-fx4) `fogs`: the three depths of the fog to read, at t2 (beyond; `low` else), t8 and t9; `more`: two more targets.
	const auto pass = [&](ID3D11RenderTargetView* to, ID3D11DepthStencilView* depth, int w, int h, int vs, int ps, bool blend, ID3D11ShaderResourceView* low,
	                      ID3D11ShaderResourceView* bloom, int vertices, const Tex* fogs = nullptr, const Tex* more = nullptr) {
		pm.res[0] = static_cast<float>(w);
		pm.res[1] = static_cast<float>(h);
		pm.res[2] = 1.0f / static_cast<float>(w);
		pm.res[3] = 1.0f / static_cast<float>(h);
		D3D11_MAPPED_SUBRESOURCE m {};
		if (SUCCEEDED(ctx->Map(g_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
			std::memcpy(m.pData, &pm, sizeof(pm));
			ctx->Unmap(g_cb, 0);
		}
		ctx->PSSetShaderResources(0, 10, none); // (a target of this pass may still be bound as a texture)
		ID3D11RenderTargetView* const tos[3] = {to, more != nullptr ? more[1].rtv : nullptr, more != nullptr ? more[2].rtv : nullptr};
		ctx->OMSetRenderTargets(more != nullptr ? 3 : 1, tos, depth);
		D3D11_VIEWPORT v {};
		v.Width    = static_cast<float>(w);
		v.Height   = static_cast<float>(h);
		v.MaxDepth = 1.0f;
		ctx->RSSetViewports(1, &v);
		ctx->OMSetBlendState(blend ? g_blend : nullptr, zero, 0xffffffffu);
		ID3D11ShaderResourceView* const srv[10] = {to == g_noise.rtv ? nullptr : g_noise.srv, g_art.srv, fogs != nullptr ? fogs[2].srv : low, bloom, g_fire.srv, g_cloud.srv,
		                                           to == g_skyrt.rtv ? nullptr : g_skyrt.srv, g_plane.srv, fogs != nullptr ? fogs[0].srv : nullptr, fogs != nullptr ? fogs[1].srv : nullptr};
		ctx->PSSetShaderResources(0, 10, srv);
		ctx->VSSetShader(g_vs[vs], nullptr, 0);
		ctx->PSSetShader(g_ps[ps], nullptr, 0);
		ctx->Draw(static_cast<UINT>(vertices), 0);
	};
	if (g_frame == 0) pass(g_noise.rtv, nullptr, 256, 256, kVsFull, kPsNoise, false, nullptr, nullptr, 3); // (once per set of targets: 0.07 Mpx)
	// (the time stands still while the launcher is not in front: the fog and the bloom made last are shown again)
	const bool still = g_frame != 0 && t == g_t_drawn;
	// (lanzador-fx4) Over 75 frames a second (the menu moving) the sky, the fog and the bloom are drawn every other one: they
	// change by a hundredth of what they are; the picture, the flames and the dust, every frame.
	const bool skip = !still && g_fog_at >= 0.0 && now > g_fog_at && now - g_fog_at < 1.0 / 75.0;
	if (!still && !skip && sky) { // (every frame, at every level: the drift must be even)
		pm.par[1] = art_lod(g_skyrt.w);
		pass(g_skyrt.rtv, nullptr, g_skyrt.w, g_skyrt.h, kVsFull, kPsSky, false, nullptr, nullptr, 3);
	}
	if (!still && !skip && g_frame % static_cast<unsigned>(lv.every) == 0) {
		g_t_drawn = t;
		// The fog.
		for (int i = 0; i < 3; i++) pm.fgp[i] = static_cast<float>(lv.steps[i]);
		FogFxBanks::Now fog_now;
		FogFxBanks::Make(t, lv.steps[0], lv.steps[1], lv.steps[2], &fog_now);
		std::memcpy(pm.bank[0], fog_now.a, sizeof(fog_now.a));
		std::memcpy(pm.bank[1], fog_now.b, sizeof(fog_now.b));
		std::memcpy(pm.bank[2], fog_now.c, sizeof(fog_now.c));
		std::memcpy(pm.bank[3], fog_now.d, sizeof(fog_now.d));
		std::memcpy(pm.eddy, fog_now.eddy, sizeof(fog_now.eddy));
		std::memcpy(pm.fld, fog_now.field, sizeof(fog_now.field));
		pm.par[2] = static_cast<float>(std::fmod(static_cast<double>(g_frame / static_cast<unsigned>(lv.every)) * 0.61803398875, 1.0));
		g_fog_at  = now;
		pass(g_fogs[0].rtv, nullptr, g_fogs[0].w, g_fogs[0].h, kVsFull, kPsFog, false, nullptr, nullptr, 3, nullptr, g_fogs);
		// What shines, the embers over it, and the chain down and up.
		Tex& b0   = g_bloom[0];
		pm.par[1] = art_lod(b0.w);
		pass(b0.rtv, nullptr, b0.w, b0.h, kVsFull, kPsBright, false, g_fogs[2].srv, nullptr, 3);
		pm.srcp[2] = std::max(1.0f, 0.5f * static_cast<float>(H) / static_cast<float>(b0.h));
		pm.srcp[3] = 0.35f;
		pm.spk[0]  = 0.0f; // (only the sparks and the embers shine)
		if (spark_vertices > 0) pass(b0.rtv, nullptr, b0.w, b0.h, kVsEmber, kPsEmber, true, nullptr, nullptr, spark_vertices);
		pm.spk[0] = dust;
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
	if (!skip) g_frame++;
	// The picture, over the art SDL drew in the window, and the embers.
	pm.par[1]  = art_lod(W);
	pm.par[3]  = 0.75f / static_cast<float>(lv.bloom_n) * fade;
	pass(rtv, dsv, W, H, kVsFull, kPsComp, true, nullptr, g_bloom[0].srv, 3, g_fogs);
	pm.srcp[2] = 1.0f;
	pm.srcp[3] = 1.0f;
	pass(rtv, dsv, W, H, kVsEmber, kPsEmber, true, nullptr, nullptr, static_cast<int>(dust) * 6 + spark_vertices);
	if (timed) {
		ctx->End(g_q_b);
		ctx->End(g_q_dis);
		g_q_wait = true;
	}

	// Restore.
	ctx->PSSetShaderResources(0, 10, old_srv);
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
