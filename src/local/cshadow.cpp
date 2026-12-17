// Traído de todojuegos67-bot/kytyps5 (GPL-2): KYTY_RT_SHADOWS (frame-gen.cpp CShadowApply / cshadow.comp), el pase que en
// el fork viejo le da el SOL a la luz volumétrica (GodraysSetSun). El lanzador lo pone con la Luz volumétrica o las motas a
// fuerza 0 (KYTY_RT_SHADOWS=1, KYTY_RT_SHADOWS_STRENGTH=0, KYTY_RT_SUN=0): no oscurece nada (color * (1 - 0 * ...)), pero
// encuentra el eje del sol (matrices ortográficas de las cascadas de sombra), lo fija en mundo y se lo pasa a godrays cada
// fotograma con su peso (fundido y nublado). Copiado tal cual del estado final del fork viejo, salvo:
//  - sin KYTY_RT_SUN / KYTY_HWRT_SHADOW (el sol RT por cascadas: el lanzador los deja a 0; leídos y avisado si se piden);
//  - sin RtFlicker, RtCapture, ShineSetSun, RtContactSetSun (no están en esta rama; Shine y Contacto los deja apagados);
//  - los enganches solo en el hilo de GPU (Role() == 0, fuera de la especulación): el consumidor de sombras es un dispatch
//    (los dispatches nunca van a los workers del weave) y la draw de sombras solo la del hilo de GPU; la cámara, la de
//    EfectosViewProj (gbuf-captura.h) o la de esas draws.
// Apagado (sin KYTY_RT_SHADOWS / KYTY_CONTACT_SHADOWS): ContactShadowsWanted() es false y nada se crea ni se graba.
#include "local/cshadow.h"

#include "graphics/presentation/videoOut.h"
#include "gpu_tiler_shaders/cshadow_spv.h"
#include "kernel/memory.h"
#include "local/efectos-comun.h"
#include "local/gbuf-captura.h"
#include "local/godrays.h"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace Libs::Graphics::FrameGen {
namespace {
using namespace Efectos;
using SsgiImage = Efectos::Image;
// KYTY_RT_SHADOWS=0|1|2|3 ("Sombras RT": off / Low / High / Ultra; cshadow.comp; KYTY_CONTACT_SHADOWS, the old name,
// is read when it is unset): screen-space ray-traced sun shadows on the PS5 Pro path's linear HDR color (before the
// game's exposure, the upscaler and its TAA), recorded first in Upscale (before SSGI / GTAO / SSR). 1: half-res trace,
// 12 steps, temporal + a-trous 1, 2; 2: full res, 20 steps, a-trous 1, 2, 4; 3: full res, 32 steps, rays x1.25,
// slower temporal alpha. The composite only darkens: color * (1 - strength * fade * (1 - visibility)), nothing on the
// sky, faded out between KYTY_RT_SHADOWS_FADE (100 m) and twice that. KYTY_RT_SHADOWS_STRENGTH (0.75, 0..1),
// KYTY_RT_SHADOWS_LENGTH (3.0: world ray length in m, 0.25..10), KYTY_RT_SHADOWS_HOLD (20 s: a sun unseen is kept).
// Every 10 s a "RTSHADOW: stats" line: the share of pixels shadowed, mean occlusion, their depth, the sun's K and the
// overcast factor, the GPU time.
// (10-24, second round) Hard near-black shards on far cliffs (Boletaria, overcast): rays 3.75 m long at 50 m with a
// 1 m thickness hit the next flat facet of the cliff's mesh. Now: rays, strength and thickness scale with distance
// (generous within 6 m, conservative beyond 40 m), a least occluder distance over the receiver's plane, a ~3 degree
// penumbra cone jittered per frame and a wider, softer a-trous (no binary edges), a cap of 75 % darkening; pixels the
// game already shadows (dark against the same surface around them, on the scale its sun gives) get no second shadow;
// and an overcast factor (KYTY_RT_SHADOWS_OVERCAST=0 turns it off): the light probe compares the luminance of what
// faces the sun with what faces away (K, the sun-lit to ambient ratio): K <= 1.3 scales the strength to 0.15, full from 2.4.
//
// Why the first version looked wrong: its depth reconstruction took the render's row 0 as NDC y -1, while the game's
// viewport (GNM, yscale < 0) puts NDC y +1 there: the scene it marched was mirrored vertically against the light it
// was given (shadows cast "upward", lit floors left alone, a lighting vote picking a flipped or view-space axis to
// compensate); its lit mask and light vote used luma thresholds that mean nothing in the pre-exposure HDR range; its
// rays reached 2 m (doubling the game's own shadow-map shadows, grey far away) and its fade followed vote locks
// (popping).
//
// The sun's direction:
//  1. OnShadowConsumer (renderCompute.cpp): a dispatch that samples a square, layered (>= 4), depth-like image of
//     >= 512 px (the sun cascades' shadow-map array; Demon's Souls: 1024x1024x80 at 0x102a400000) is a shadow
//     consumer (the deferred sun lighting / shadow resolve). Its flattened SRT and its constant buffers (<= 64 KiB, the
//     first 4 KiB) are searched for orthographic matrices: 4x4 (either major) with a (0, 0, 0, 1) projective row, or
//     3x4 rows, whose 3x3 rows are mutually orthogonal (|cos| < 0.01), x and y scales equal (a square map) and the
//     depth scale different (so no rigid view / object matrix passes); the camera's own forward is refused. The depth
//     row is the light axis; the cascades must agree (2 degrees), else the axis seen in 3 frames running. The draws
//     into that array (OnShadowDraw) are the fallback source while no consumer is seen.
//  2. The axis is in the matrices' input space (world, or the camera's view) with an unknown sign. Space: the reading
//     that stays put while the camera turns (> 15 degrees) is the right one (2 agreeing turns decide; the draws'
//     matrices are world; KYTY_RT_SHADOWS_SPACE=world|view forces it). Sign: the sun is above the horizon.
//  3. World up and the screen's y convention: a calibration pass (mode 5) counts the depth buffer's floors (normals
//     within 14 degrees of an axis) along each world axis, both signs, in both conventions; the winner (2x the next)
//     decides; priors +y up, row 0 = NDC y +1 (KYTY_RT_SHADOWS_UP=y|-y|z|..., KYTY_RT_SHADOWS_FLIPY=1|0 force them).
//     (10-24) The camera narrows it first: a game camera does not roll, so world up is the axis its right vector stays
//     perpendicular to while it turns (and its screen-up row stays within 70 degrees of), with the sign that puts up at
//     the top of the screen (row 0) in each convention: the floors only choose between the two mirror twins left. The
//     floors alone picked -z in Boletaria (walls facing a camera that looked along +z outnumbered the grazing ground;
//     the game is +y up, as the KBM camera's yaw from x / z assumes), which flips any sun with z > 0 below the horizon.
// The view-space light is the world sun through the current camera every frame; the pass is off while any is unknown.
struct CShadowPass {
	vk::DescriptorSetLayout set_layout = nullptr;
	vk::PipelineLayout      layout     = nullptr;
	vk::Pipeline            pipeline   = nullptr;
	bool                    failed     = false;
	vk::Extent2D            render {}, trace {};
	SsgiImage               raw, tmp_a, tmp_b, out;
	SsgiImage               history[2], gbuf[2];
	SsgiImage               moments[2], var_a, var_b;
	uint32_t                frame         = 0;
	int                     quality       = 0;
	bool                    history_valid = false;
	VkBuffer                vote          = VK_NULL_HANDLE;
	VmaAllocation           vote_mem      = nullptr;
	const uint32_t*         vote_mapped   = nullptr;
	bool                    slot_voted[4] {};
	// Calibration: floors per hypothesis (convention c (0 row 0 = NDC +1, 1 mirrored) * 6 + axis * 2 + negative).
	double                  calib[12] {};
	int                     hyp = -1; // the decided hypothesis (-1: none yet)
	// The camera's evidence on world up (frames; per axis: frames its right row is perpendicular to it and its up row
	// leans toward it, the signed lean summed); the axis it decided (-1: none yet); the hypotheses it leaves.
	double                  cam_frames = 0.0, cam_ok[3] {}, cam_lean[3] {};
	int                     cam_axis = -1;
	uint32_t                cam_mask = 0xfffu;
	// Statistics (every 16th frame, read back 4 frames late; logged every 10 s with the GPU time).
	int64_t                 stat_frame = -1;
	double                  st_pixels = 0.0, st_n = 0.0, st_occ = 0.0, st_depth = 0.0, st_veg = 0.0; // (ds-veg-1029)
	uint32_t                st_samples = 0;
	// The light probe: log2 K smoothed (K the game's sun-lit to facing-away luminance ratio; -1 none yet) and the
	// overcast factor it gives the strength (1 full sun .. 0.15 overcast).
	double                  log_k = -1.0, sun_factor = 1.0;
	// The sun's space: 0 unknown, 1 world, 2 view; turns that voted for each.
	int                     space = 0, world_votes = 0, view_votes = 0;
	bool                    space_ref = false;
	std::array<double, 3>   ref_axis {}, ref_vw {}, ref_fwd {};
	uint64_t                space_flip = ~0ull;
	// The latched world-space sun (toward the light).
	bool                    latched = false, switching = false, said_on = false;
	// (KYTY_HWRT_SHADOW) The pipeline traces the scene TLAS; one was built at least once; the 10 s line's counts.
	bool                    hw = false, hw_seen = false, hw_now = false;
	uint32_t                hw_traced = 0, hw_stale = 0, hw_none = 0;
	// (the darkening outliers and the self-test, from the statistics frames)
	double                  hw_px = 0.0, hw_out = 0.0, hw_big = 0.0, hw_amount = 0.0, hw_sun_cos = -1.0;
	float                   hw_test[5] {};
	float                   hw_test_max = 0.0f;
	std::array<double, 3>   latch_axis {}, switch_axis {};
	float                   fade = 0.0f;
	std::chrono::steady_clock::time_point latch_time {}, last_fresh {};
	vk::QueryPool           pool      = nullptr;
	double                  period_ns = 1.0;
	uint64_t                written = 0, read = 0;
	double                  sum_ms  = 0.0;
	uint32_t                samples = 0;
	std::chrono::steady_clock::time_point last_log = std::chrono::steady_clock::now();
} g_cs;

struct CShadowPush {
	float   proj[4];
	float   depth_map[4];
	float   motion[4];
	float   trace[4];
	int32_t misc[4];
	float   extra[4];
	float   cand[4][4];
	float   tune[4]; // x: 1 / K (the light probe's sun-lit to ambient ratio)
};
static_assert(sizeof(CShadowPush) == 176);

// (fork-weave) El contexto de la GPU (el de RunUpscale) y la cámara de las draws de sombras del hilo de GPU.
GraphicContext*       g_graphics_ctx = nullptr;
std::mutex            g_last_vp_mutex;
std::array<float, 16> g_last_vp {};
bool                  g_have_last_vp = false;
struct Samplers {
	vk::Sampler point = nullptr, linear = nullptr;
} g_ssgi;
float AsFloat(uint32_t word) { return std::bit_cast<float>(word); }
uint64_t Flips() { return GuestFlips(); }
// La cámara: la del G-buffer de EfectosViewProj (los últimos 250 ms) o, si no, la última de las draws de sombras / del
// G-buffer que vio el hilo de GPU (OnShadowDraw), como g_last_vp del fork viejo.
bool CameraVp(std::array<float, 16>& vp) {
	if (EfectosViewProj(vp) && std::abs(vp[12]) + std::abs(vp[13]) + std::abs(vp[14]) > 1e-6f) return true;
	std::lock_guard vp_lock(g_last_vp_mutex);
	if (!g_have_last_vp) return false;
	vp = g_last_vp;
	return true;
}

int ContactQuality() {
	static const int quality = [] {
		// (fork-weave) KYTY_RT_SUN / KYTY_HWRT_SHADOW (el sol RT por cascadas) no están traídos: el lanzador los deja a 0.
		for (const char* k: {"KYTY_RT_SUN", "KYTY_HWRT_SHADOW", "KYTY_HWRT_SOFTSUN"})
			if (const char* v = std::getenv(k); v != nullptr && *v != '\0' && *v != '0') {
				std::printf("RTSHADOW: %s=%s no está traído a esta rama: ignorado (las sombras de pantalla y el sol de la luz volumétrica siguen)\n", k, v);
				std::fflush(stdout);
			}
		const char* name  = "KYTY_RT_SHADOWS";
		const char* value = std::getenv(name);
		if (value == nullptr || *value == '\0') name = "KYTY_CONTACT_SHADOWS", value = std::getenv(name);
		const int q = value != nullptr ? std::clamp(std::atoi(value), 0, 3) : 0;
		if (q > 0) {
			std::printf("RTSHADOW: %s=%s read (level %d)\n", name, value, q);
			std::fflush(stdout);
		}
		return q;
	}();
	return quality;
}

float RtShadowEnv(const char* name, const char* old_name, float fallback, float hi) {
	const char* value = std::getenv(name);
	if ((value == nullptr || *value == '\0') && old_name != nullptr) value = std::getenv(old_name);
	return value != nullptr && *value != '\0' ? std::clamp(static_cast<float>(std::atof(value)), 0.0f, hi) : fallback;
}

// The probe's findings (any recording thread writes, the upscaler's reads).
struct SunProbe {
	std::mutex              mutex;
	std::array<float, 3>    axis {};    // the light axis in the matrices' input space, sign canonical (largest > 0)
	uint64_t                flip = 0;   // the guest flip it was last seen in
	uint32_t                agree = 0;  // matrices agreeing in that dispatch
	uint32_t                stable = 0; // flips in a row with the same axis
	bool                    valid = false;
	int                     source = 0; // 1 a shadow consumer dispatch, 2 shadow-map draws
	uint64_t                consumer_flip = 0;
	std::array<float, 16>   view_proj {}; // the camera's (g_camera) when it was seen
	bool                    have_camera = false;
	std::array<std::atomic<uint64_t>, 8> consumers {};
	std::array<uint64_t, 8> scanned_flip {};
} g_sun;

bool Orthonormalish(const float* r0, const float* r1, const float* r2, std::array<float, 3>& axis) {
	const auto dot  = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
	const float n0 = std::sqrt(dot(r0, r0)), n1 = std::sqrt(dot(r1, r1)), n2 = std::sqrt(dot(r2, r2));
	if (!(n0 > 1e-6f && n1 > 1e-6f && n2 > 1e-7f) || !(n0 < 1e4f && n1 < 1e4f && n2 < 1e4f)) return false;
	if (std::abs(dot(r0, r1)) > 0.01f * n0 * n1 || std::abs(dot(r0, r2)) > 0.01f * n0 * n2 || std::abs(dot(r1, r2)) > 0.01f * n1 * n2)
		return false;
	if (std::abs(n0 - n1) > 0.02f * std::max(n0, n1)) return false;  // a square shadow map
	if (std::abs(n2 - n0) < 0.05f * std::max(n0, n2)) return false;  // rigid / uniformly scaled: no projection
	axis = {r2[0] / n2, r2[1] / n2, r2[2] / n2};
	// Exactly axis-aligned rows are identity-like constants, not a sun.
	if (std::max({std::abs(axis[0]), std::abs(axis[1]), std::abs(axis[2])}) > 0.9999f) return false;
	int big = 0;
	for (int i = 1; i < 3; ++i)
		if (std::abs(axis[i]) > std::abs(axis[big])) big = i;
	if (axis[big] < 0.0f) axis = {-axis[0], -axis[1], -axis[2]};
	return true;
}

// Orthographic matrices among the words: their light axes.
void FindOrthoAxes(const std::vector<float>& f, std::vector<std::array<float, 3>>& axes) {
	const auto finite = [&](size_t o, size_t n) {
		for (size_t i = 0; i < n; ++i)
			if (!std::isfinite(f[o + i])) return false;
		return true;
	};
	std::array<float, 3> axis {};
	for (size_t o = 0; o + 12 <= f.size() && axes.size() < 16; ++o) {
		if (!finite(o, 12)) continue;
		const float* m = &f[o];
		if (o + 16 <= f.size() && finite(o, 16)) {
			// Row-major (clip = M * p): the w row (0, 0, 0, 1).
			if (m[12] == 0.0f && m[13] == 0.0f && m[14] == 0.0f && m[15] == 1.0f && Orthonormalish(m, m + 4, m + 8, axis)) {
				axes.push_back(axis);
				o += 15;
				continue;
			}
			// Column-major: the w column.
			if (m[3] == 0.0f && m[7] == 0.0f && m[11] == 0.0f && m[15] == 1.0f) {
				const float c0[3] {m[0], m[4], m[8]}, c1[3] {m[1], m[5], m[9]}, c2[3] {m[2], m[6], m[10]};
				if (Orthonormalish(c0, c1, c2, axis)) {
					axes.push_back(axis);
					o += 15;
					continue;
				}
			}
		}
		// 3x4 rows (the projective row left out), 16-byte aligned only: fewer chance matches.
		// (A perspective matrix's w row, along the depth row, follows a spot light's: refused.)
		const bool perspective = o + 16 <= f.size() && finite(o, 16) &&
		                         std::abs(m[12] * m[8] + m[13] * m[9] + m[14] * m[10]) >
		                             0.5f * std::sqrt((m[12] * m[12] + m[13] * m[13] + m[14] * m[14]) * (m[8] * m[8] + m[9] * m[9] + m[10] * m[10])) &&
		                         (m[12] * m[12] + m[13] * m[13] + m[14] * m[14]) > 1e-8f;
		if ((o & 3u) == 0 && !perspective && Orthonormalish(m, m + 4, m + 8, axis)) {
			axes.push_back(axis);
			o += 11;
		}
	}
}

int CameraForwardReject(const std::array<float, 3>& axis, const std::array<float, 16>& vp) {
	// The camera's w row's spatial part is its forward (perspective): a camera matrix, not a light one.
	const float n = std::sqrt(vp[12] * vp[12] + vp[13] * vp[13] + vp[14] * vp[14]);
	if (n < 1e-6f) return 0;
	return std::abs(axis[0] * vp[12] + axis[1] * vp[13] + axis[2] * vp[14]) / n > 0.9994f ? 1 : 0;
}

} // namespace

bool ContactShadowsWanted() { return ContactQuality() > 0; }

bool IsShadowConsumer(uint64_t cs_hash) {
	for (const auto& h: g_sun.consumers)
		if (h.load(std::memory_order_relaxed) == cs_hash) return true;
	return false;
}

void OnShadowConsumer(uint64_t cs_hash, const ShadowConsumer& consumer, std::span<const uint32_t> srt) {
	const uint64_t flip = Flips();
	std::lock_guard lock(g_sun.mutex);
	size_t slot = g_sun.consumers.size();
	bool   first = false;
	for (size_t i = 0; i < g_sun.consumers.size(); ++i) {
		const uint64_t h = g_sun.consumers[i].load(std::memory_order_relaxed);
		if (h == cs_hash) { slot = i; break; }
		if (h == 0) {
			g_sun.consumers[i].store(cs_hash, std::memory_order_relaxed);
			g_sun.scanned_flip[i] = ~0ull;
			slot  = i;
			first = true;
			break;
		}
	}
	if (slot == g_sun.consumers.size() || g_sun.scanned_flip[slot] == flip) return; // (once a flip per program)
	g_sun.scanned_flip[slot] = flip;
	std::vector<float> words(srt.size());
	std::memcpy(words.data(), srt.data(), srt.size() * 4u);
	std::vector<std::array<float, 3>> axes;
	FindOrthoAxes(words, axes);
	for (uint32_t i = 0; i < consumer.buffers; ++i) {
		const uint64_t bytes = std::min<uint64_t>(consumer.buffer_size[i], 4096) & ~uint64_t {3};
		words.assign(bytes / 4, 0.0f);
		if (bytes == 0 || !Libs::LibKernel::Memory::TryReadBackingToHost(consumer.buffer_address[i], words.data(), bytes)) continue;
		FindOrthoAxes(words, axes);
	}
	bool camera = false;
	{
		std::array<float, 16> cam {};
		if (CameraVp(cam)) g_sun.view_proj = cam, g_sun.have_camera = camera = true; // (fork-weave: CameraVp)
	}
	if (g_sun.have_camera)
		axes.erase(std::remove_if(axes.begin(), axes.end(), [&](const auto& a) { return CameraForwardReject(a, g_sun.view_proj) != 0; }),
		           axes.end());
	// The largest group agreeing within 2 degrees.
	uint32_t best = 0, best_n = 0;
	for (uint32_t i = 0; i < axes.size(); ++i) {
		uint32_t n = 0;
		for (const auto& b: axes)
			n += std::abs(axes[i][0] * b[0] + axes[i][1] * b[1] + axes[i][2] * b[2]) > 0.9994f ? 1u : 0u;
		if (n > best_n) best = i, best_n = n;
	}
	static uint32_t reports = 0;
	if (first || (reports < 64 && flip % 600 == 0)) {
		++reports;
		std::printf("RTSHADOW: sun-shadow consumer CS %016llx (shadow array 0x%llx %ux%u x%u layers, SRT %zu words, %u constant "
		            "buffers): %zu orthographic matrices, axis (%.4f %.4f %.4f) agreed by %u%s\n",
		            static_cast<unsigned long long>(cs_hash), static_cast<unsigned long long>(consumer.shadow_address),
		            consumer.shadow_size, consumer.shadow_size, consumer.shadow_layers, srt.size(), consumer.buffers, axes.size(),
		            best_n > 0 ? axes[best][0] : 0.0f, best_n > 0 ? axes[best][1] : 0.0f, best_n > 0 ? axes[best][2] : 0.0f, best_n,
		            camera ? "" : " (no camera this frame)");
		std::fflush(stdout);
	}
	if (best_n == 0) return;
	const auto& a    = axes[best];
	const bool  same = g_sun.valid && std::abs(a[0] * g_sun.axis[0] + a[1] * g_sun.axis[1] + a[2] * g_sun.axis[2]) > 0.9994f;
	g_sun.stable = same ? (g_sun.flip == flip ? g_sun.stable : g_sun.stable + 1) : 1;
	g_sun.agree  = std::max(best_n, g_sun.flip == flip && same ? g_sun.agree : 0u);
	g_sun.axis   = a;
	g_sun.flip   = flip;
	g_sun.valid  = true;
	g_sun.source = 1;
	g_sun.consumer_flip = flip;
}

void OnShadowDraw(uint64_t vs_hash, std::span<const uint32_t> srt, bool shadow_target) {
	if (srt.empty()) return;
	// The RT shadows' camera on every draw path, whatever the upscaler or frame generation gate OnDraw on: a G-buffer
	// draw's view-projection, only when finite and perspective (a w row with a spatial part); else it stays unknown.
	if (IsGbufferVertexShader(vs_hash) && srt.size() >= SrtViewProj + 16) {
		std::array<float, 16> vp {};
		bool                  ok = true;
		for (uint32_t i = 0; i < 16 && ok; ++i) ok = std::isfinite(vp[i] = AsFloat(srt[SrtViewProj + i]));
		if (ok && std::abs(vp[12]) + std::abs(vp[13]) + std::abs(vp[14]) > 1e-6f) {
			std::lock_guard vp_lock(g_last_vp_mutex);
			g_last_vp = vp, g_have_last_vp = true;
		}
	}
	static std::mutex                             mutex;
	static std::unordered_map<uint64_t, uint64_t> learned;  // shadow-pass vertex shaders -> the flip last learned
	static std::unordered_map<uint64_t, uint64_t> probed;   // others: the flip last scanned (every 300 flips at most)
	static std::vector<std::array<float, 3>>      axes;     // this flip's
	static uint64_t                               flip_of = ~0ull;
	static uint32_t                               draws = 0;
	static bool                                   said = false;
	const uint64_t flip = Flips();
	std::lock_guard lock(mutex);
	if (flip != flip_of) {
		// The last flip's axes: the largest group agreeing within 2 degrees becomes the sun.
		uint32_t best = 0, best_n = 0;
		for (uint32_t i = 0; i < axes.size(); ++i) {
			uint32_t n = 0;
			for (const auto& b: axes) n += std::abs(axes[i][0] * b[0] + axes[i][1] * b[1] + axes[i][2] * b[2]) > 0.9994f ? 1u : 0u;
			if (n > best_n) best = i, best_n = n;
		}
		if (best_n >= 2 || (best_n == 1 && axes.size() == 1)) {
			const auto a = axes[best];
			std::lock_guard sun(g_sun.mutex);
			// (A shadow consumer seen lately is the better source: its matrices are the cascades' own, no object's.)
			if (!(g_sun.source == 1 && flip_of <= g_sun.consumer_flip + 120)) {
				const bool same = g_sun.valid && std::abs(a[0] * g_sun.axis[0] + a[1] * g_sun.axis[1] + a[2] * g_sun.axis[2]) > 0.9994f;
				g_sun.stable = same ? g_sun.stable + 1 : 1;
				g_sun.agree  = best_n;
				g_sun.axis   = a;
				g_sun.flip   = flip_of;
				g_sun.valid  = true;
				g_sun.source = 2;
				std::lock_guard vp_lock(g_last_vp_mutex);
				if (g_have_last_vp) g_sun.view_proj = g_last_vp, g_sun.have_camera = true;
			}
		}
		axes.clear();
		flip_of = flip;
		draws   = 0;
	}
	if (draws >= 64) return; // (a sample of a flip's shadow draws)
	const auto known = learned.find(vs_hash);
	if (!shadow_target && known == learned.end()) {
		auto& last = probed[vs_hash];
		if (last != 0 && flip < last + 300) return;
		last = flip + 1;
	}
	std::vector<float> words(std::min<size_t>(srt.size(), 160));
	std::memcpy(words.data(), srt.data(), words.size() * 4u);
	std::vector<std::array<float, 3>> found;
	FindOrthoAxes(words, found);
	{
		std::lock_guard vp_lock(g_last_vp_mutex);
		if (g_have_last_vp)
			found.erase(std::remove_if(found.begin(), found.end(), [&](const auto& a) { return CameraForwardReject(a, g_last_vp) != 0; }),
			            found.end());
	}
	if (found.empty()) return;
	++draws;
	if (shadow_target || known != learned.end()) learned[vs_hash] = flip;
	else if (learned.size() < 64) learned[vs_hash] = flip; // (an ortho matrix in an unknown VS: kept as a candidate)
	axes.push_back(found[0]);
	if (!said) {
		said = true;
		std::printf("RTSHADOW: sun matrix from a shadow draw (VS %016llx, %s, SRT %zu words): light axis (%.4f %.4f %.4f)\n",
		            static_cast<unsigned long long>(vs_hash), shadow_target ? "depth target a shadow-map layer" : "table/record path",
		            srt.size(), found[0][0], found[0][1], found[0][2]);
		std::fflush(stdout);
	}
}

namespace {
bool CShadowEnsure(GraphicContext& graphics, vk::Extent2D render, int quality) {
	const auto device = graphics.device;
	if (g_cs.pipeline == nullptr) {
		if (g_cs.failed) return false;
		g_cs.failed = true;
		if (graphics.GetPhysicalDeviceProperties().limits.maxPushConstantsSize < sizeof(CShadowPush)) return false;
		if (g_ssgi.point == nullptr) {
			for (int i = 0; i < 2; ++i) {
				vk::SamplerCreateInfo sampler {};
				sampler.magFilter    = i == 0 ? vk::Filter::eNearest : vk::Filter::eLinear;
				sampler.minFilter    = sampler.magFilter;
				sampler.addressModeU = vk::SamplerAddressMode::eClampToEdge;
				sampler.addressModeV = vk::SamplerAddressMode::eClampToEdge;
				sampler.addressModeW = vk::SamplerAddressMode::eClampToEdge;
				if (device.createSampler(&sampler, nullptr, i == 0 ? &g_ssgi.point : &g_ssgi.linear) != vk::Result::eSuccess) return false;
			}
		}
		// (fork-weave: solo cshadow.comp, 12 bindings; sin KYTY_RT_SUN / KYTY_HWRT_SHADOW)
		g_cs.hw              = false;
		const uint32_t count = 12u;
		std::array<vk::DescriptorSetLayoutBinding, 12> bindings {};
		for (uint32_t i = 0; i < count; ++i) {
			bindings[i].binding         = i;
			bindings[i].descriptorType  = i == 11                    ? vk::DescriptorType::eStorageBuffer
			                              : i < 7 || i == 9 ? vk::DescriptorType::eCombinedImageSampler
			                                                : vk::DescriptorType::eStorageImage;
			bindings[i].descriptorCount = 1;
			bindings[i].stageFlags      = vk::ShaderStageFlagBits::eCompute;
		}
		vk::DescriptorSetLayoutCreateInfo set_info {};
		set_info.flags        = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptorKHR;
		set_info.bindingCount = count;
		set_info.pBindings    = bindings.data();
		if (device.createDescriptorSetLayout(&set_info, nullptr, &g_cs.set_layout) != vk::Result::eSuccess) return false;
		vk::PushConstantRange        push {vk::ShaderStageFlagBits::eCompute, 0, sizeof(CShadowPush)};
		vk::PipelineLayoutCreateInfo layout_info {};
		layout_info.setLayoutCount         = 1;
		layout_info.pSetLayouts            = &g_cs.set_layout;
		layout_info.pushConstantRangeCount = 1;
		layout_info.pPushConstantRanges    = &push;
		if (device.createPipelineLayout(&layout_info, nullptr, &g_cs.layout) != vk::Result::eSuccess) return false;
		vk::ShaderModuleCreateInfo module_info {};
		module_info.codeSize = sizeof(CSHADOW_SPV);
		module_info.pCode    = CSHADOW_SPV;
		vk::ShaderModule module = nullptr;
		if (device.createShaderModule(&module_info, nullptr, &module) != vk::Result::eSuccess) return false;
		vk::ComputePipelineCreateInfo pipeline_info {};
		pipeline_info.stage.stage  = vk::ShaderStageFlagBits::eCompute;
		pipeline_info.stage.module = module;
		pipeline_info.stage.pName  = "main";
		pipeline_info.layout       = g_cs.layout;
		const auto created = device.createComputePipelines(vk::PipelineCache {}, 1, &pipeline_info, nullptr, &g_cs.pipeline);
		device.destroyShaderModule(module, nullptr);
		if (created != vk::Result::eSuccess) {
			g_cs.pipeline = nullptr;
			return false;
		}
		VkBufferCreateInfo create {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		create.size  = 128 * sizeof(uint32_t); // (calibration slots, then statistics)
		create.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		VmaAllocationCreateInfo allocate {};
		allocate.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
		allocate.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
		VmaAllocationInfo mapped {};
		if (vmaCreateBuffer(graphics.allocator, &create, &allocate, &g_cs.vote, &g_cs.vote_mem, &mapped) != VK_SUCCESS) return false;
		g_cs.vote_mapped = static_cast<const uint32_t*>(mapped.pMappedData);
		vk::QueryPoolCreateInfo query {};
		query.queryType  = vk::QueryType::eTimestamp;
		query.queryCount = 16;
		if (device.createQueryPool(&query, nullptr, &g_cs.pool) != vk::Result::eSuccess) g_cs.pool = nullptr;
		g_cs.period_ns = graphics.GetPhysicalDeviceProperties().limits.timestampPeriod;
		g_cs.failed    = false;
	}
	if (g_cs.out.image != VK_NULL_HANDLE && g_cs.render == render && g_cs.quality == quality) return true;
	(void)device.waitIdle();
	SsgiImage* all[] {&g_cs.raw, &g_cs.tmp_a, &g_cs.tmp_b, &g_cs.out, &g_cs.history[0], &g_cs.history[1], &g_cs.gbuf[0],
	                  &g_cs.gbuf[1], &g_cs.moments[0], &g_cs.moments[1], &g_cs.var_a, &g_cs.var_b};
	for (auto* img : all)
		FreeImage(graphics, *img);
	const bool         half  = quality < 2;
	const vk::Extent2D trace = !half ? render : vk::Extent2D {std::max(render.width / 2, 1u), std::max(render.height / 2, 1u)};
	// (fork-weave-efectos) El tope de VRAM de los demás pases (efectos-comun.h): RGBA16F, out a la 3D y 11 al trazado.
	const uint64_t need = (static_cast<uint64_t>(render.width) * render.height + 11ull * trace.width * trace.height) * 8ull;
	bool ok = FitsVram(graphics, need, "RTSHADOW (sol de la luz volumetrica)") &&
	          MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, render, g_cs.out);
	for (auto* img : all)
		if (img != &g_cs.out) ok = ok && MakeImage(graphics, vk::Format::eR16G16B16A16Sfloat, trace, *img);
	if (!ok) {
		for (auto* img : all)
			FreeImage(graphics, *img);
		g_cs.failed = true;
		return false;
	}
	g_cs.render        = render;
	g_cs.quality       = quality;
	g_cs.trace         = trace;
	g_cs.history_valid = false;
	return true;
}

void CShadowReadTiming() {
	if (g_cs.pool == nullptr || g_graphics_ctx == nullptr) return;
	while (g_cs.read + 4 <= g_cs.written) {
		const auto entry = static_cast<uint32_t>(g_cs.read % 8);
		std::array<uint64_t, 2> stamps {};
		if (g_graphics_ctx->device.getQueryPoolResults(g_cs.pool, entry * 2, 2, sizeof(stamps), stamps.data(), sizeof(uint64_t),
		                                               vk::QueryResultFlagBits::e64) != vk::Result::eSuccess)
			break;
		g_cs.sum_ms += static_cast<double>(stamps[1] - stamps[0]) * g_cs.period_ns / 1e6;
		++g_cs.samples;
		++g_cs.read;
	}
}

// The statistics read back (4 frames after the composite wrote them) and, every 10 s, the log line.
void CShadowTakeStats() {
	if (g_cs.stat_frame >= 0 && static_cast<int64_t>(g_cs.frame) >= g_cs.stat_frame + 4 && g_cs.vote_mapped != nullptr) {
		g_cs.stat_frame = -1;
		(void)vmaInvalidateAllocation(g_graphics_ctx->allocator, g_cs.vote_mem, 0, VK_WHOLE_SIZE);
		const uint32_t* v = g_cs.vote_mapped + 64;
		g_cs.st_pixels += static_cast<double>(g_cs.render.width) * g_cs.render.height;
		g_cs.st_n += v[0], g_cs.st_occ += v[1] / 256.0, g_cs.st_depth += v[2] / 2.0, g_cs.st_veg += v[3];
		++g_cs.st_samples;
		// The light probe: geometric means of the sun-facing and facing-away luminance (log2 * 32 + 40 * 32 codes).
		if (v[4] >= 200 && v[6] >= 200) {
			const double lk = std::clamp((static_cast<double>(v[5]) / v[4] - static_cast<double>(v[7]) / v[6]) / 32.0, 0.0, 6.0);
			g_cs.log_k      = g_cs.log_k < 0.0 ? lk : g_cs.log_k + (lk - g_cs.log_k) * 0.2; // (~1.3 s at 60 fps)
		}
		// K 1.3 or less: overcast (the sun barely lights what faces it): 0.15; K 2.4 or more: full (sun-facing pixels in
		// the game's own shadows pull K down in full sun too).
		static const bool auto_sun = [] {
			const char* value = std::getenv("KYTY_RT_SHADOWS_OVERCAST");
			return !(value != nullptr && *value == '0');
		}();
		if (auto_sun && g_cs.log_k >= 0.0) {
			const double k = std::exp2(g_cs.log_k), x = std::clamp((k - 1.15) / (2.0 - 1.15), 0.0, 1.0); // (10-24 r3: gentler)
			g_cs.sun_factor = 0.7 + 0.3 * x * x * (3.0 - 2.0 * x); // (ptstrong-1029: overcast floor 0.5 -> 0.7)
		}
	}
	const auto now = std::chrono::steady_clock::now();
	if (now - g_cs.last_log < std::chrono::seconds(10)) return;
	if (g_cs.st_samples > 0 || g_cs.samples > 0) {
		const double n = g_cs.st_n, px = std::max(g_cs.st_pixels, 1.0);
		std::printf("RTSHADOW: stats: %.1f %% of pixels shadowed (occlusion > 0.1), mean occlusion %.3f (%.3f on those), their "
		            "mean depth %.1f m; sun lit/ambient K %.2f -> overcast factor %.2f; GPU %.3f ms (%u samples, %u frames) [ptstrong: strength x1.6, ray 2.5 m, thick 0.25-0.6 m, cap 70 %%, target several %% shadowed]\n",
		            100.0 * n / px, g_cs.st_occ / px, n > 0.0 ? g_cs.st_occ / n : 0.0, n > 0.0 ? g_cs.st_depth / n : 0.0,
		            g_cs.log_k >= 0.0 ? std::exp2(g_cs.log_k) : 0.0, g_cs.sun_factor,
		            g_cs.samples > 0 ? g_cs.sum_ms / g_cs.samples : 0.0, g_cs.st_samples, g_cs.samples);
		std::printf("RTSHADOW: vegetation (ds-veg-1029): %.1f %% of pixels classed vegetation (left untouched; no vegetation or flush "
		            "occluders)\n", 100.0 * g_cs.st_veg / px);
		std::fflush(stdout);
	}
	g_cs.st_pixels = g_cs.st_n = g_cs.st_occ = g_cs.st_depth = g_cs.st_veg = 0.0;
	g_cs.st_samples = 0;
	g_cs.sum_ms     = 0.0;
	g_cs.samples    = 0;
	g_cs.last_log   = now;
}

using Rows3 = std::array<std::array<double, 3>, 3>;

// The camera's world -> view rotation (rows: the view axes in world): View = P^-1 * view_proj (column vectors; P's
// column form is the transpose of the row-vector view_to_clip). Rows normalized; false when degenerate.
bool CShadowView(const std::array<float, 16>& m, const std::array<float, 16>& vp, Rows3& v) {
	std::array<float, 16> pc {};
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j) pc[i * 4 + j] = m[j * 4 + i];
	std::array<double, 16> pinv {};
	if (!Inverse4(pc, pinv)) return false;
	for (int i = 0; i < 3; ++i) {
		double n = 0.0;
		for (int j = 0; j < 3; ++j) {
			double d = 0.0;
			for (int k = 0; k < 4; ++k) d += pinv[i * 4 + k] * vp[k * 4 + j];
			v[i][j] = d;
			n += d * d;
		}
		n = std::sqrt(n);
		if (!(n > 1e-9) || !std::isfinite(n)) return false;
		for (int j = 0; j < 3; ++j) v[i][j] /= n;
	}
	// (A view-projection of another camera than the projection's (a shadow cascade, a reflection) leaves no rotation.)
	for (int i = 0; i < 3; ++i) {
		const auto& a = v[i];
		const auto& b = v[(i + 1) % 3];
		if (std::abs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) > 0.05) return false;
	}
	return true;
}

std::array<double, 3> Norm3(const std::array<double, 3>& a) {
	const double n = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
	return n > 1e-12 ? std::array<double, 3> {a[0] / n, a[1] / n, a[2] / n} : std::array<double, 3> {0.0, 0.0, 0.0};
}
double Dot3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
std::array<double, 3> ToView(const Rows3& v, const std::array<double, 3>& w) {
	return Norm3({Dot3(v[0], w), Dot3(v[1], w), Dot3(v[2], w)});
}
std::array<double, 3> ToWorld(const Rows3& v, const std::array<double, 3>& d) {
	std::array<double, 3> w {};
	for (int j = 0; j < 3; ++j) w[j] = v[0][j] * d[0] + v[1][j] * d[1] + v[2][j] * d[2];
	return Norm3(w);
}

// The hypotheses the switches leave (KYTY_RT_SHADOWS_UP, KYTY_RT_SHADOWS_FLIPY) as a 12-bit mask.
uint32_t CShadowAllowed() {
	static const uint32_t mask = [] {
		uint32_t    m  = 0xfffu;
		const char* up = std::getenv("KYTY_RT_SHADOWS_UP");
		if (up != nullptr && *up != '\0') {
			std::string v   = up;
			int         neg = 0;
			if (v[0] == '-') neg = 1, v.erase(0, 1);
			else if (v[0] == '+') v.erase(0, 1);
			const int axis = v == "x" ? 0 : v == "z" ? 2 : 1;
			m &= (1u << (axis * 2 + neg)) | (1u << (6 + axis * 2 + neg));
		}
		const char* flip = std::getenv("KYTY_RT_SHADOWS_FLIPY");
		if (flip != nullptr && *flip == '1') m &= 0x03fu;
		if (flip != nullptr && *flip == '0') m &= 0xfc0u;
		return m;
	}();
	return mask;
}

bool CShadowUpForced() {
	static const bool forced = [] {
		const char* up = std::getenv("KYTY_RT_SHADOWS_UP");
		return up != nullptr && *up != '\0';
	}();
	return forced;
}

// The camera's evidence on world up, every frame (view: the world -> view rows; m: view_to_clip, row vectors): a game
// camera does not roll, so its right row stays perpendicular to world up while it turns; its screen-up row (view y
// times the sign of m[5], which maps it to NDC y) leans toward up unless it looks > 70 degrees up or down.
void CShadowCamera(const Rows3& view, const std::array<float, 16>& m) {
	const double ys = m[5] < 0.0f ? -1.0 : 1.0;
	g_cs.cam_frames += 1.0;
	for (int k = 0; k < 3; ++k) {
		const double r = std::abs(view[0][k]), u = view[1][k] * ys;
		if (r < 0.1 && std::abs(u) > 0.35) g_cs.cam_ok[k] += 1.0, g_cs.cam_lean[k] += u;
	}
	if (g_cs.cam_frames > 4000.0) { // (a window: old views fade)
		g_cs.cam_frames *= 0.5;
		for (int k = 0; k < 3; ++k) g_cs.cam_ok[k] *= 0.5, g_cs.cam_lean[k] *= 0.5;
	}
	const double f = g_cs.cam_frames;
	// The axis: plausible in >= 90 % of >= 120 frames, every other in <= 75 % (the camera turned enough to tell).
	int axis = -1;
	for (int k = 0; k < 3 && f >= 120.0; ++k) {
		bool others = true;
		for (int j = 0; j < 3; ++j)
			if (j != k && g_cs.cam_ok[j] > 0.75 * f) others = false;
		if (g_cs.cam_ok[k] >= 0.9 * f && others) axis = k;
	}
	if (axis >= 0 && axis != g_cs.cam_axis) {
		static const char* names[] {"x", "y", "z"};
		std::printf("RTSHADOW: camera: world up is the %s axis (its right row perpendicular to it in %.0f %% of %.0f frames; "
		            "x %.0f %%, y %.0f %%, z %.0f %%)%s\n",
		            names[axis], 100.0 * g_cs.cam_ok[axis] / f, f, 100.0 * g_cs.cam_ok[0] / f, 100.0 * g_cs.cam_ok[1] / f,
		            100.0 * g_cs.cam_ok[2] / f, g_cs.cam_axis >= 0 ? " (changed)" : "");
		std::fflush(stdout);
		g_cs.cam_axis = axis;
	}
	// The hypotheses left: the decided axis (else every axis still plausible in >= 85 % of the frames), and for an
	// axis whose lean is clear the sign that puts up at the top of the screen (row 0) in each convention.
	uint32_t mask = 0;
	for (int k = 0; k < 3; ++k) {
		if (g_cs.cam_axis >= 0 ? k != g_cs.cam_axis : f >= 30.0 && g_cs.cam_ok[k] < 0.85 * f) continue;
		uint32_t bits = (3u << (k * 2)) | (3u << (6 + k * 2));
		const double lean = g_cs.cam_ok[k] > 0.0 ? g_cs.cam_lean[k] / g_cs.cam_ok[k] : 0.0;
		if (g_cs.cam_ok[k] >= 30.0 && std::abs(lean) > 0.3) {
			// Row 0 = NDC y +1 (hypotheses 0..5): up leans to NDC +y; mirrored (6..11): to NDC -y.
			bits = lean > 0.0 ? (1u << (k * 2)) | (1u << (6 + k * 2 + 1)) : (1u << (k * 2 + 1)) | (1u << (6 + k * 2));
		}
		mask |= bits;
	}
	g_cs.cam_mask = mask != 0 ? mask : 0xfffu;
}

// The hypotheses left by the switches and the camera (the switch alone when KYTY_RT_SHADOWS_UP is set or they disagree).
uint32_t CShadowLeft() {
	const uint32_t env = CShadowAllowed();
	if (CShadowUpForced()) return env;
	const uint32_t both = env & g_cs.cam_mask;
	return both != 0 ? both : env;
}

// The calibration read back (4 frames late) and the decision made (again).
void CShadowTakeCalib(uint32_t slot) {
	if (!g_cs.slot_voted[slot] || g_cs.vote_mapped == nullptr) return;
	g_cs.slot_voted[slot] = false;
	(void)vmaInvalidateAllocation(g_graphics_ctx->allocator, g_cs.vote_mem, 0, VK_WHOLE_SIZE);
	const uint32_t* v   = g_cs.vote_mapped + slot * 16;
	double          sum = 0.0;
	for (int i = 0; i < 12; ++i) g_cs.calib[i] += v[i], sum += g_cs.calib[i];
	if (sum > 4e6)
		for (auto& c: g_cs.calib) c *= 0.5; // (a window: old views fade)
	const uint32_t allowed = CShadowLeft();
	int            best = -1, second = -1;
	for (int i = 0; i < 12; ++i) {
		if ((allowed & (1u << i)) == 0) continue;
		if (best < 0 || g_cs.calib[i] > g_cs.calib[best]) second = best, best = i;
		else if (second < 0 || g_cs.calib[i] > g_cs.calib[second]) second = i;
	}
	if (best < 0) return;
	const double b = g_cs.calib[best], s = second >= 0 ? g_cs.calib[second] : 0.0;
	int          pick = -1;
	// A level camera cannot tell (up, row 0 = NDC +1) from its mirror twin (-up, mirrored): the GNM viewport's prior.
	const auto twin = [](int i) { return (i < 6 ? 6 : 0) + ((i % 6) / 2) * 2 + (1 - (i & 1)); };
	const int  gnm  = best < 6 ? best : twin(best);
	if (std::popcount(allowed) == 1) pick = best;
	else if (b >= 2000.0 && b >= 2.0 * s) pick = best;
	else if (b >= 2000.0 && second == twin(best) && (allowed & (1u << gnm)) != 0) pick = gnm;
	// The camera left only a twin pair: the prior unless the mirrored one has twice the floors.
	else if (g_cs.cam_axis >= 0 && std::popcount(allowed) == 2 && (allowed & (1u << twin(best))) != 0 && (allowed & (1u << gnm)) != 0)
		pick = gnm;
	if (pick < 0 || pick == g_cs.hyp) return;
	// A decided hypothesis changes only on clear evidence (3x).
	if (g_cs.hyp >= 0 && g_cs.calib[pick] < 3.0 * g_cs.calib[g_cs.hyp]) return;
	const int was = g_cs.hyp;
	g_cs.hyp      = pick;
	static const char* axes[] {"+x", "-x", "+y", "-y", "+z", "-z"};
	std::printf("RTSHADOW: calibration: world up %s, render row 0 = NDC y %s (floors %.0f vs next %.0f; camera %s)%s\n", axes[pick % 6],
	            pick < 6 ? "+1 (GNM viewport)" : "-1 (mirrored)", g_cs.calib[pick], s,
	            CShadowUpForced() ? "not asked (KYTY_RT_SHADOWS_UP)" : g_cs.cam_axis >= 0 ? "agrees" : "undecided, axis among those left",
	            was >= 0 ? " (changed)" : "");
	std::fflush(stdout);
	g_cs.history_valid = false;
}

bool CShadowApplyImpl(vk::CommandBuffer command, UpscaleInputs& inputs) {
	const int quality = ContactQuality();
	const auto said_once = [](const char* why) {
		static std::string said;
		if (said != why) {
			said = why;
			std::printf("RTSHADOW: off for now (%s)\n", why);
			std::fflush(stdout);
		}
	};
	if (quality == 0 || g_graphics_ctx == nullptr) return false;
	if (VideoOut::MoviePlaying()) return g_cs.history_valid = false, false;
	const auto& color = inputs.color;
	if (color.view == nullptr || inputs.depth.view == nullptr || inputs.motion.view == nullptr || color.extent.width < 16 ||
	    color.extent.height < 16)
		return said_once("missing color/depth/motion view"), false;
	const auto& m = inputs.view_to_clip;
	if (!(m[0] != 0.0f && m[5] != 0.0f && (m[11] != 0.0f || m[15] != 0.0f)))
		return said_once("no camera projection (view_to_clip)"), false;
	std::array<float, 16> vp {};
	if (!CameraVp(vp)) return said_once("no camera matrix captured yet"), false; // (fork-weave: CameraVp)
	Rows3 view {};
	if (!CShadowView(m, vp, view)) return said_once("the camera matrix is degenerate"), false;
	// (vol-1027) The volumetric light's sun, every frame this pass is reached, before its per-frame gates (the RT sun's
	// cascades not copied this frame, no TLAS yet, ...) and without this pass's own shadow fade: those gave the sun to
	// godrays only on some frames and dipped its weight on every re-latch, so the fog jumped with both on. The latched
	// axis (last frame's while this frame's is decided) and the overcast factor only; dropped only when the latch is.
	// (ds-rt1026-restore) the 10-26 god rays are fed below, after the gates, with the pass's fade, as they were then
	if (!g_cs.latched) GodraysNoteSunMiss(0);
	if (!CShadowEnsure(*g_graphics_ctx, color.extent, quality))
		return GodraysNoteSunMiss(3), said_once("could not create its pipeline or images"), false;
	CShadowCamera(view, m);
	if (g_cs.hyp >= 0 && (CShadowLeft() & (1u << g_cs.hyp)) == 0) {
		static const char* names[] {"+x", "-x", "+y", "-y", "+z", "-z"};
		std::printf("RTSHADOW: calibration: world up %s (row 0 = NDC y %s) does not fit the camera: calibrating again\n",
		            names[g_cs.hyp % 6], g_cs.hyp < 6 ? "+1" : "-1");
		std::fflush(stdout);
		g_cs.hyp = -1, g_cs.history_valid = false;
	}

	const auto now = std::chrono::steady_clock::now();
	const float dt = g_cs.latch_time.time_since_epoch().count() == 0
	                     ? 0.0f
	                     : std::clamp(std::chrono::duration<float>(now - g_cs.latch_time).count(), 0.0f, 0.25f);
	g_cs.latch_time  = now;
	const float hold = std::max(RtShadowEnv("KYTY_RT_SHADOWS_HOLD", "KYTY_CONTACT_SHADOWS_HOLD", 20.0f, 600.0f), 1.0f);

	// The sun probe's axis (fresh: seen in the last 2 s of flips, by agreeing cascades or 3 flips running).
	std::array<double, 3> raw {};
	bool                  fresh = false, recent = false;
	int                   source = 0;
	const uint64_t        flips  = Flips();
	{
		std::lock_guard lock(g_sun.mutex);
		fresh  = g_sun.valid && (g_sun.agree >= 2 || g_sun.stable >= 3) && flips <= g_sun.flip + 120;
		recent = fresh && flips <= g_sun.flip + 2;
		raw    = {g_sun.axis[0], g_sun.axis[1], g_sun.axis[2]};
		source = g_sun.source;
	}
	raw = Norm3(raw);
	// The space: which reading of the axis stays put while the camera turns.
	static const int forced_space = [] {
		const char* value = std::getenv("KYTY_RT_SHADOWS_SPACE");
		const std::string v = value != nullptr ? value : "";
		return v == "world" ? 1 : v == "view" ? 2 : 0;
	}();
	if (recent && forced_space == 0 && g_cs.space_flip != flips) {
		g_cs.space_flip = flips;
		const std::array<double, 3> fwd = view[2];
		const std::array<double, 3> vw  = ToWorld(view, raw);
		if (!g_cs.space_ref) {
			g_cs.space_ref = true, g_cs.ref_axis = raw, g_cs.ref_vw = vw, g_cs.ref_fwd = fwd;
		} else if (Dot3(fwd, g_cs.ref_fwd) < 0.9659) { // (15 degrees)
			const double dr = std::abs(Dot3(raw, g_cs.ref_axis)), dv = std::abs(Dot3(vw, g_cs.ref_vw));
			if (dr > 0.9986 && dv < 0.9903) ++g_cs.world_votes; // (3 / 8 degrees)
			else if (dv > 0.9986 && dr < 0.9903) ++g_cs.view_votes;
			g_cs.ref_axis = raw, g_cs.ref_vw = vw, g_cs.ref_fwd = fwd;
			const int was = g_cs.space, was_used = was != 0 ? was : source == 2 ? 1 : 0;
			if (g_cs.world_votes >= g_cs.view_votes + 2) g_cs.space = 1;
			else if (g_cs.view_votes >= g_cs.world_votes + 2) g_cs.space = 2;
			if (was != g_cs.space) {
				std::printf("RTSHADOW: the sun axis is in %s space (camera turns: %d world, %d view)\n", g_cs.space == 1 ? "world" : "view",
				            g_cs.world_votes, g_cs.view_votes);
				std::fflush(stdout);
				if (was_used != 0 && was_used != g_cs.space) g_cs.latched = false, g_cs.fade = 0.0f; // (the other reading was in use)
			}
		}
	}
	const int space = forced_space != 0 ? forced_space : g_cs.space != 0 ? g_cs.space : source == 2 ? 1 : 0;

	// The calibration (world up, the screen's y convention): every frame until decided, then every 16th.
	const uint32_t slot = g_cs.frame % 4;
	CShadowTakeCalib(slot);
	const bool calibrate = g_cs.hyp < 0 || g_cs.frame % 16 == 0;

	CShadowPush push {};
	push.proj[0] = m[0], push.proj[1] = m[5], push.proj[2] = m[8], push.proj[3] = m[9];
	push.depth_map[0] = m[10], push.depth_map[1] = m[14], push.depth_map[2] = m[11], push.depth_map[3] = m[15];
	push.motion[0] = inputs.motion_scale_x, push.motion[1] = inputs.motion_scale_y;
	push.motion[2] = static_cast<float>(color.extent.width), push.motion[3] = static_cast<float>(color.extent.height);
	push.trace[0] = static_cast<float>(g_cs.trace.width), push.trace[1] = static_cast<float>(g_cs.trace.height);
	const float strength = std::min(RtShadowEnv("KYTY_RT_SHADOWS_STRENGTH", "KYTY_CONTACT_SHADOWS_STRENGTH", 0.5f, 1.0f) * 1.6f, 1.0f) /* (10-24 r3: 0.6 looked thin) (ptstrong-1029: x1.6, launcher 0.35/0.5/0.7 -> 0.56/0.8/1.0) */;
	const float length   = std::max(RtShadowEnv("KYTY_RT_SHADOWS_LENGTH", "KYTY_CONTACT_SHADOWS_LENGTH", 2.5f /* ptstrong-1029: was 1.5 */, 10.0f), 0.25f); // (rtsart: 1.5 m: contact shadows; long rays only doubled the game's) // (10-24) 3 m (1 m was too short)
	const float fade_m   = std::max(RtShadowEnv("KYTY_RT_SHADOWS_FADE", nullptr, 100.0f, 600.0f), 2.0f); // (10-24) 100-200 m by default; far (dist-1023): up to 600
	push.trace[2] = strength, push.trace[3] = length;
	for (int k = 0; k < 3; ++k) {
		const auto c = ToView(view, {k == 0 ? 1.0 : 0.0, k == 1 ? 1.0 : 0.0, k == 2 ? 1.0 : 0.0});
		push.cand[k][0] = static_cast<float>(c[0]), push.cand[k][1] = static_cast<float>(c[1]), push.cand[k][2] = static_cast<float>(c[2]);
		push.cand[k][3] = 1.0f;
	}
	push.cand[3][0] = quality >= 3 ? 400.0f : quality >= 2 ? 280.0f : 160.0f; // (screen cap, px at 1440p; 10-24: longer)
	push.cand[3][1] = 1.0f;
	push.cand[3][2] = fade_m, push.cand[3][3] = fade_m * 2.0f;

	CShadowReadTiming();
	CShadowTakeStats();
	const auto global = [&](vk::PipelineStageFlags2 src_stage, vk::AccessFlags2 src, vk::PipelineStageFlags2 dst_stage,
	                        vk::AccessFlags2 dst) {
		vk::MemoryBarrier2 barrier {};
		barrier.srcStageMask  = src_stage;
		barrier.srcAccessMask = src;
		barrier.dstStageMask  = dst_stage;
		barrier.dstAccessMask = dst;
		vk::DependencyInfo dependency {};
		dependency.memoryBarrierCount = 1;
		dependency.pMemoryBarriers    = &barrier;
		command.pipelineBarrier2(dependency);
	};
	SsgiImage* all[] {&g_cs.raw, &g_cs.tmp_a, &g_cs.tmp_b, &g_cs.out, &g_cs.history[0], &g_cs.history[1], &g_cs.gbuf[0],
	                  &g_cs.gbuf[1], &g_cs.moments[0], &g_cs.moments[1], &g_cs.var_a, &g_cs.var_b};
	for (auto* img : all)
		ToGeneral(command, *img); // (fork-weave: efectos-comun.h, una vez)
	global(vk::PipelineStageFlagBits2::eAllCommands, vk::AccessFlagBits2::eMemoryRead | vk::AccessFlagBits2::eMemoryWrite,
	       vk::PipelineStageFlagBits2::eComputeShader | vk::PipelineStageFlagBits2::eTransfer,
	       vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite | vk::AccessFlagBits2::eTransferWrite);
	const uint32_t cur  = g_cs.frame & 1u;
	const uint32_t prev = cur ^ 1u;
	push.misc[1] = static_cast<int32_t>(g_cs.frame);
	push.misc[2] = quality;
	command.bindPipeline(vk::PipelineBindPoint::eCompute, g_cs.pipeline);
	const SsgiImage* aux_in  = &g_cs.moments[prev];
	const SsgiImage* aux_out = &g_cs.moments[cur];
	const auto run = [&](int mode, const SsgiImage& a, const SsgiImage& b, const SsgiImage& out, const SsgiImage& gout, float step,
	                     vk::Extent2D size) {
		const vk::Sampler       lin = g_ssgi.linear, pt = g_ssgi.point;
		vk::DescriptorImageInfo infos[11] {};
		infos[0]  = {lin, color.view, color.layout};
		infos[1]  = {pt, inputs.depth.view, inputs.depth.layout};
		infos[2]  = {pt, inputs.motion.view, inputs.motion.layout};
		infos[3]  = {lin, a.view, vk::ImageLayout::eGeneral};
		infos[4]  = {lin, b.view, vk::ImageLayout::eGeneral};
		infos[5]  = {pt, g_cs.gbuf[cur].view, vk::ImageLayout::eGeneral};
		infos[6]  = {pt, g_cs.gbuf[prev].view, vk::ImageLayout::eGeneral};
		infos[7]  = {nullptr, out.view, vk::ImageLayout::eGeneral};
		infos[8]  = {nullptr, gout.view, vk::ImageLayout::eGeneral};
		infos[9]  = {lin, aux_in->view, vk::ImageLayout::eGeneral};
		infos[10] = {nullptr, aux_out->view, vk::ImageLayout::eGeneral};
		vk::DescriptorBufferInfo vote_info {vk::Buffer(g_cs.vote), 0, VK_WHOLE_SIZE};
		const uint32_t         count = 12u; // (fork-weave: cshadow.comp solo)
		vk::WriteDescriptorSet writes[12] {};
		for (uint32_t i = 0; i < count; ++i) {
			writes[i].dstBinding      = i;
			writes[i].descriptorCount = 1;
			if (i == 11) {
				writes[i].descriptorType = vk::DescriptorType::eStorageBuffer;
				writes[i].pBufferInfo    = &vote_info;
			} else {
				writes[i].descriptorType = i < 7 || i == 9 ? vk::DescriptorType::eCombinedImageSampler : vk::DescriptorType::eStorageImage;
				writes[i].pImageInfo     = &infos[i];
			}
		}
		push.misc[0]  = mode;
		push.extra[0] = step;
		command.pushDescriptorSetKHR(vk::PipelineBindPoint::eCompute, g_cs.layout, 0, count, writes);
		command.pushConstants(g_cs.layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(push), &push);
		command.dispatch((size.width + 7) / 8, (size.height + 7) / 8, 1);
		global(vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite,
		       vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eShaderWrite);
	};
	if (calibrate) {
		command.fillBuffer(vk::Buffer(g_cs.vote), slot * 64, 64, 0);
		global(vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eComputeShader,
		       vk::AccessFlagBits2::eShaderStorageRead | vk::AccessFlagBits2::eShaderStorageWrite);
		push.misc[3] = static_cast<int32_t>(slot << 8);
		run(5, g_cs.tmp_a, g_cs.tmp_b, g_cs.raw, g_cs.gbuf[cur], 0.0f, vk::Extent2D {(color.extent.width + 3) / 4, (color.extent.height + 3) / 4});
		global(vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite, vk::PipelineStageFlagBits2::eHost,
		       vk::AccessFlagBits2::eHostRead);
		g_cs.slot_voted[slot] = true;
	}
	// The statistics on every 16th frame (one in flight).
	const bool stats = g_cs.stat_frame < 0 && g_cs.frame % 16 == 8;
	if (stats) {
		command.fillBuffer(vk::Buffer(g_cs.vote), 64 * 4, 8 * 4, 0); // (statistics 64..66, light probe 68..71)
		global(vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite, vk::PipelineStageFlagBits2::eComputeShader,
		       vk::AccessFlagBits2::eShaderStorageRead | vk::AccessFlagBits2::eShaderStorageWrite);
	}
	const int64_t this_frame = g_cs.frame;
	++g_cs.frame;

	// World up (the calibration's, +y until then) and the world-space sun toward the light, latched.
	const int hyp = g_cs.hyp;
	std::array<double, 3> up {};
	up[hyp >= 0 ? (hyp % 6) / 2 : 1] = hyp >= 0 && (hyp & 1) != 0 ? -1.0 : 1.0;
	if (fresh && space != 0 && hyp >= 0) { // (10-24: once up is known: its sign and the logged elevation are up's)
		std::array<double, 3> sun = space == 1 ? raw : ToWorld(view, raw);
		const double          h   = Dot3(sun, up);
		if (h < 0.0) sun = {-sun[0], -sun[1], -sun[2]};
		// (A sun on the horizon has no reliable sign: kept from the latch when there is one.)
		if (std::abs(h) < 0.03 && g_cs.latched && Dot3(sun, g_cs.latch_axis) < 0.0) sun = {-sun[0], -sun[1], -sun[2]};
		if (!g_cs.latched) {
			g_cs.latched = true, g_cs.latch_axis = sun, g_cs.switching = false;
			std::printf("RTSHADOW: sun latched, world direction to the light (%.4f %.4f %.4f), elevation %.1f deg\n", sun[0], sun[1],
			            sun[2], std::asin(std::clamp(std::abs(h), 0.0, 1.0)) * 57.29578);
			std::fflush(stdout);
		} else {
			const double c = Dot3(sun, g_cs.latch_axis);
			if (c >= 0.9848) { // (within 10 degrees: the same sun, smoothed over ~1 s)
				const double a = 1.0 - std::exp(-dt / 1.0);
				const auto&  l = g_cs.latch_axis;
				g_cs.latch_axis = Norm3({l[0] + (sun[0] - l[0]) * a, l[1] + (sun[1] - l[1]) * a, l[2] + (sun[2] - l[2]) * a});
				g_cs.switching  = false;
			} else if (!g_cs.switching) {
				g_cs.switching = true; // (a scene change: fade out, then take the new sun)
				std::printf("RTSHADOW: sun changed to (%.4f %.4f %.4f) from (%.4f %.4f %.4f): fading over\n", sun[0], sun[1], sun[2],
				            g_cs.latch_axis[0], g_cs.latch_axis[1], g_cs.latch_axis[2]);
				std::fflush(stdout);
			}
			g_cs.switch_axis = sun;
		}
		g_cs.last_fresh = now;
	}
	if (g_cs.latched && g_cs.switching && g_cs.fade <= 0.0f) g_cs.latch_axis = g_cs.switch_axis, g_cs.switching = false;
	const bool absent = g_cs.latched && now - g_cs.last_fresh > std::chrono::duration<float>(hold);
	if (absent && g_cs.fade <= 0.0f) {
		g_cs.latched = false;
		std::printf("RTSHADOW: sun unseen for %g s: dropped\n", hold);
		std::fflush(stdout);
	}
	// The fade: in over 1 s once everything is known, out over 0.3 s on a change or an absence.
	const bool target = g_cs.latched && !g_cs.switching && !absent && hyp >= 0 && space != 0;
	g_cs.fade         = std::clamp(g_cs.fade + (target ? dt / 1.0f : -dt / 0.3f), 0.0f, 1.0f);
	if (!g_cs.latched || g_cs.fade <= 0.0f) {
		g_cs.history_valid = false;
		return said_once(hyp < 0 ? "calibrating world up (turn the camera; look at some floor)"
		                 : !g_cs.latched ? (space == 0 && fresh ? "sun axis found; turn the camera to tell its space (world / view)"
		                                                        : "no sun direction yet")
		                                 : "faded out (sun changed or absent)"),
		       false;
	}
	const auto l_view = ToView(view, g_cs.latch_axis);
	GodraysSetSun(l_view, g_cs.fade * static_cast<float>(g_cs.sun_factor)); // (KYTY_GODRAYS: godrays.cpp; ds-rt1026-restore: the 10-26 feed)
	push.extra[1] = static_cast<float>(l_view[0]), push.extra[2] = static_cast<float>(l_view[1]), push.extra[3] = static_cast<float>(l_view[2]);
	push.trace[2] = strength * g_cs.fade * g_cs.fade * (3.0f - 2.0f * g_cs.fade) * static_cast<float>(g_cs.sun_factor); // (smoothstep fade; overcast)
	push.tune[0]  = g_cs.log_k >= 0.0 ? static_cast<float>(1.0 / std::max(std::exp2(g_cs.log_k), 1.25)) : 0.0f;
	if (!g_cs.said_on) {
		g_cs.said_on = true;
		static const char* axes[] {"+x", "-x", "+y", "-y", "+z", "-z"};
		std::printf("RTSHADOW: on (level %d, trace %ux%u of %ux%u, strength %g, length %g m, fade %g-%g m; light from %s, %s space; "
		            "world dir to the sun (%.4f %.4f %.4f), up %s, row 0 = NDC y %s; the light in view space now (%.3f %.3f %.3f), elevation %.1f deg)\n",
		            quality, g_cs.trace.width, g_cs.trace.height, color.extent.width, color.extent.height, strength, length, fade_m,
		            fade_m * 2.0f, source == 1 ? "the sun-shadow consumer's cascades" : "the shadow-map draws",
		            space == 1 ? "world" : "view", g_cs.latch_axis[0], g_cs.latch_axis[1], g_cs.latch_axis[2], axes[hyp % 6],
		            hyp < 6 ? "+1" : "-1", l_view[0], l_view[1], l_view[2],
		            std::asin(std::clamp(std::abs(Dot3(g_cs.latch_axis, up)), 0.0, 1.0)) * 57.29578);
		std::fflush(stdout);
	}
	const auto entry = static_cast<uint32_t>(g_cs.written % 8);
	const bool timed = g_cs.pool != nullptr;
	if (timed) {
		command.resetQueryPool(g_cs.pool, entry * 2, 2);
		command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, g_cs.pool, entry * 2);
	}
	push.misc[3] = (inputs.reset ? 1 : 0) | (g_cs.history_valid ? 2 : 0) | (hyp < 6 ? 4 : 0); // (slot 0: statistics at word 64)
	// trace -> raw (+ gbuf[cur]); temporal (raw, history[prev]) -> tmp_a, count -> moments[cur]; a-trous 1 -> history[cur]
	// (next frame's history); a-trous 2 -> tmp_b; (a-trous 4 -> tmp_a); composite -> out.
	run(0, g_cs.tmp_a, g_cs.tmp_b, g_cs.raw, g_cs.gbuf[cur], 0.0f, g_cs.trace);
	run(1, g_cs.raw, g_cs.history[prev], g_cs.tmp_a, g_cs.tmp_b, 0.0f, g_cs.trace);
	aux_in = &g_cs.moments[cur], aux_out = &g_cs.var_a;
	run(2, g_cs.tmp_a, g_cs.raw, g_cs.history[cur], g_cs.tmp_b, 1.0f, g_cs.trace);
	run(2, g_cs.history[cur], g_cs.raw, g_cs.tmp_b, g_cs.raw, 2.0f, g_cs.trace);
	const SsgiImage* final_vis = &g_cs.tmp_b;
	if (quality >= 2) {
		run(2, g_cs.tmp_b, g_cs.raw, g_cs.tmp_a, g_cs.raw, 4.0f, g_cs.trace);
		final_vis = &g_cs.tmp_a;
	}
	if (quality >= 3) { // (10-24: a wider pass: the penumbra soft, no hard shards)
		run(2, g_cs.tmp_a, g_cs.raw, g_cs.tmp_b, g_cs.raw, 8.0f, g_cs.trace);
		final_vis = &g_cs.tmp_b;
	}
	if (stats) // (the light probe: the game's sun strength; push.extra holds this frame's light)
		run(6, g_cs.tmp_a, g_cs.tmp_b, g_cs.raw, g_cs.gbuf[cur], 0.0f, vk::Extent2D {(color.extent.width + 3) / 4, (color.extent.height + 3) / 4});
	aux_in = &g_cs.moments[cur], aux_out = &g_cs.var_b; // (the composite's stability mask: the history count in .x)
	if (stats) push.misc[3] |= 8;
	run(4, *final_vis, g_cs.raw, g_cs.out, g_cs.raw, 0.0f, g_cs.render);
	if (stats) {
		push.misc[3] &= ~8;
		global(vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite, vk::PipelineStageFlagBits2::eHost,
		       vk::AccessFlagBits2::eHostRead);
		g_cs.stat_frame = this_frame;
	}
	global(vk::PipelineStageFlagBits2::eComputeShader, vk::AccessFlagBits2::eShaderStorageWrite, vk::PipelineStageFlagBits2::eAllCommands,
	       vk::AccessFlagBits2::eMemoryRead);
	if (timed) {
		command.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, g_cs.pool, entry * 2 + 1);
		++g_cs.written;
	}
	g_cs.history_valid = true;
	inputs.color.image        = vk::Image(g_cs.out.image);
	inputs.color.view         = g_cs.out.view;
	inputs.color.layout       = vk::ImageLayout::eGeneral;
	inputs.color.format       = vk::Format::eR16G16B16A16Sfloat;
	inputs.color.usage        = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eTransferSrc |
	                     vk::ImageUsageFlagBits::eTransferDst;
	inputs.color.base_level   = 0;
	inputs.color.base_layer   = 0;
	inputs.color.image_format = vk::Format::eUndefined;
	return true;
}
} // namespace

bool CShadowApply(vk::CommandBuffer command, UpscaleInputs& inputs, GraphicContext* graphics) {
	if (ContactQuality() == 0 || graphics == nullptr) return false;
	g_graphics_ctx = graphics;
	return CShadowApplyImpl(command, inputs);
}

} // namespace Libs::Graphics::FrameGen
