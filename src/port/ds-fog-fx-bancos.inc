// (lanzador-fx6) The launcher's fog banks, once per frame on the CPU: what each one is like now. Included by ds-fog-fx.inc;
// plain C++ (no Windows, no Direct3D), so tools/lanzador-fx/bancos.cpp builds this very file and prueba.py draws what the
// launcher would.
//
// Every bank has a nature of its own (kKinds: a compact round one, long thin rags, one that lies flat on the ground, a tall
// thin haze...), its own seed, speed and slant. On top of it, how much of the bank there is, how high and how thick it
// stands come and go in slow cycles of 20 to 60 s, each on its own; the sum is held between two limits, so the courtyard is
// never bare nor full. Now and then a puff leaves a bank, rises and comes apart. Eddies are born by the knight's legs, the
// giant's legs and the shield, and go off with the wind turning slowly.
// All of it is a smooth function of the time in seconds: the same motion at any frame rate, no state, no steps.
#include <algorithm>
#include <cmath>

namespace FogFxBanks {

constexpr int   kBanks = 9;
constexpr float kPace  = 0.40f; // how fast it all goes against lanzador-fx5 (the wind of the banks and their boiling)

struct Kind {
	float height, sx, sy; // how tall; the lumps' scale along and up (small sx, large sy: long thin rags)
	float lumps, thick, soft; // how deep the lumps bite; its density; how soft its skin
	float speed, slant, boil; // of kPace's: the wind, how much it climbs or sinks, how fast it turns over
};
// 0-1 before the knight, 2-4 between him and the giant, 5-8 beyond (a level with fewer banks takes the first of each).
constexpr Kind kKinds[kBanks] = {{0.60f, 0.62f, 0.80f, 0.80f, 1.05f, 0.050f, 1.06f, 0.4f, 1.0f},  // flat on the ground
                                 {0.92f, 0.36f, 0.78f, 0.85f, 0.60f, 0.060f, 1.12f, -0.8f, 0.9f}, // rags
                                 {1.10f, 0.56f, 0.56f, 1.15f, 1.15f, 0.020f, 0.94f, 0.6f, 1.1f},  // compact, round
                                 {1.02f, 0.34f, 0.74f, 0.90f, 0.65f, 0.045f, 1.08f, 1.0f, 0.8f},  // rags, higher
                                 {0.56f, 0.46f, 0.70f, 0.85f, 1.35f, 0.025f, 0.90f, -0.5f, 1.0f}, // low and dense
                                 {1.14f, 0.44f, 0.46f, 1.20f, 1.10f, 0.016f, 0.98f, 0.5f, 1.1f},  // a big round one
                                 {1.08f, 0.27f, 0.74f, 0.80f, 0.55f, 0.050f, 1.12f, -1.0f, 0.8f}, // long rags, high
                                 {0.70f, 0.60f, 0.66f, 1.10f, 1.30f, 0.018f, 0.88f, 0.8f, 1.2f},  // small round ones
                                 {1.12f, 0.36f, 0.42f, 0.80f, 0.70f, 0.050f, 1.02f, 0.3f, 0.7f}}; // a tall soft one

struct Now {
	float a[kBanks][4]; // x how far the wind has taken it, y how far up, z how far it has turned over, w how much of it there is (0..1)
	float b[kBanks][4]; // x height, y / z the lumps' scale, w density
	float c[kBanks][4]; // its puff: x, height, 1 / radius^2 (art heights), w how much (0: none)
	float d[kBanks][4]; // x the lumps' bite, y the skin's softness, z its seed
	float eddy[3][4];   // x, y (art heights), z 1 / radius^2, w how far it has turned (radians); 0 by the knight, 1 and 2 by the giant
	float field[4];     // more or less fog now, -1..1: at the left, the knight, the giant, the right
};

inline float Hash(float n) {
	const double v = std::sin(static_cast<double>(n) * 127.1 + 311.7) * 43758.5453;
	return static_cast<float>(v - std::floor(v));
}
// A smooth noise of x, 0..1 (its slope and its curvature go on across the whole numbers).
inline float Slow(double x, float seed) {
	const double i = std::floor(x), f = x - i, u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
	const float  a = Hash(static_cast<float>(i) + seed * 57.31f), b = Hash(static_cast<float>(i) + 1.0f + seed * 57.31f);
	return a + (b - a) * static_cast<float>(u);
}
inline float Smooth(float a, float b, float x) {
	const float u = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
	return u * u * (3.0f - 2.0f * u);
}

// na, nb, nc: how many banks this level has in each depth.
inline void Make(double t, int na, int nb, int nc, Now* o) {
	*o              = {};
	const int   n   = std::min(na + nb + nc, kBanks);
	float       sum = 0.0f;
	for (int k = 0; k < n; k++) {
		const int   id = k < na ? k : k < na + nb ? 2 + (k - na) : 5 + (k - na - nb);
		const Kind& q  = kKinds[std::min(id, kBanks - 1)];
		const float s  = static_cast<float>(id) + 1.0f;
		const float p  = 21.0f + 17.0f * Hash(s * 3.7f); // (its cycle: 21 to 38 s between turns, so 40 to 60 s and more there and back)
		o->a[k][0]     = static_cast<float>(t * 0.070 * kPace * q.speed) + 13.7f * Hash(s * 1.9f);
		o->a[k][1]     = static_cast<float>(t * 0.0060 * kPace * q.slant);
		o->a[k][2]     = static_cast<float>(t * 0.100 * kPace * q.boil) + 11.0f * s + Hash(s * 5.1f);
		o->a[k][3]     = 0.08f + 0.84f * Smooth(0.12f, 0.88f, Slow(t / p + Hash(s * 7.7f) * 9.0, s));
		o->b[k][0]     = q.height * (0.80f + 0.42f * Slow(t / (p * 0.83f) + 3.3, s + 20.0f));
		o->b[k][1]     = q.sx;
		o->b[k][2]     = q.sy;
		o->b[k][3]     = q.thick * (0.78f + 0.44f * Slow(t / (p * 1.21f) + 6.1, s + 40.0f));
		o->d[k][0]     = q.lumps;
		o->d[k][1]     = q.soft;
		o->d[k][2]     = Hash(s * 2.3f) + 0.291f * s;
		sum += o->a[k][3];
		// Its puff: one every 64 to 104 s, alive for a quarter of that: two of them in sight, as a rule.
		const float  every = 64.0f + 40.0f * Hash(s * 9.3f);
		const double c     = t / every + Hash(s * 11.9f);
		const float  gen = static_cast<float>(std::floor(c)), life = static_cast<float>(c - std::floor(c)) * 4.0f;
		o->c[k][0]       = -9.0f; // (none now: far out of sight)
		o->c[k][2]       = 100.0f;
		if (life < 1.0f) {
			const float r1 = Hash(gen * 1.7f + s * 31.0f), r2 = Hash(gen * 2.9f + s * 17.0f);
			const float z  = k < na ? 0.95f : k < na + nb ? 1.9f : 3.6f;
			const float rad = 0.065f + 0.035f * r2 + 0.050f * life;
			o->c[k][0]     = 0.25f + 1.45f * r1 - life * every * 0.25f * 0.070f * kPace * q.speed / z; // (with the wind of its depth)
			o->c[k][1]     = 0.02f + ((k < na ? 0.07f : 0.13f) + 0.07f * r2) * life * (2.0f - life);
			o->c[k][2]     = 1.0f / (rad * rad);
			o->c[k][3]     = Smooth(0.0f, 0.30f, life) * (1.0f - Smooth(0.45f, 1.0f, life));
		}
	}
	// (never bare, never full: all of them together)
	const float mean = sum / static_cast<float>(std::max(n, 1)), to = std::clamp(mean, 0.46f, 0.62f) - mean;
	for (int k = 0; k < n; k++) o->a[k][3] = std::clamp(o->a[k][3] + to, 0.0f, 1.0f);
	// Where it is dense and where it clears: each place on its own, 24 to 36 s from one state to the next, the four together
	// never all bare nor all full.
	float all = 0.0f;
	for (int i = 0; i < 4; i++) {
		const float s = 60.0f + 7.0f * static_cast<float>(i);
		o->field[i]   = 2.0f * Smooth(0.15f, 0.85f, Slow(t / (24.0f + 12.0f * Hash(s)) + 5.0 * Hash(s + 1.0f), s)) - 1.0f;
		all += o->field[i] * 0.25f;
	}
	for (float& f: o->field) f = std::clamp(f + std::clamp(all, -0.20f, 0.20f) - all, -1.0f, 1.0f);
	// The eddies: born at the edge the wind leaves (it blows to the left), each 17 to 23 s.
	constexpr float at[3][3] = {{0.60f, 0.84f, 1.25f}, {1.06f, 0.76f, 2.3f}, {1.36f, 0.80f, 2.3f}}; // x, y, depth
	for (int i = 0; i < 3; i++) {
		const float  every = 17.0f + 3.0f * static_cast<float>(i);
		const double c     = t / every + 0.37 * i;
		const float  gen = static_cast<float>(std::floor(c)), life = static_cast<float>(c - std::floor(c));
		const float  r1 = Hash(gen * 3.1f + 71.0f * static_cast<float>(i)), r2 = Hash(gen * 1.3f + 29.0f * static_cast<float>(i));
		const float  rad = 0.090f + 0.050f * r2;
		o->eddy[i][0]    = at[i][0] + 0.05f * (r1 - 0.5f) - life * every * 0.070f * kPace / at[i][2];
		o->eddy[i][1]    = at[i][1] + 0.08f * (r2 - 0.5f) - 0.02f * life;
		o->eddy[i][2]    = 1.0f / (rad * rad);
		const float turn = life * life * (1.0f - life) * (1.0f - life) * 16.0f; // (0 at both ends, with no jerk)
		o->eddy[i][3]    = (r1 < 0.5f ? -1.0f : 1.0f) * (0.8f + 0.6f * r2) * turn;
	}
}

} // namespace FogFxBanks
