// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (ping1) "Demon's Souls" PC port: the ping to each player of the F3 list (ds-ping.h).
// Packets (UDP to the server's relay, 3758; ds-online-core.inc Relay):
//   up:   "DSR\x06" + u32 seq + u16 my RTT to the server (ms, 0xFFFF none) + u8 my loss % (0xFF none) + u16 my jitter
//         (ms, 0xFFFF none) + token                                  (ping hello, every 2 s)
//   down: "DSR\x06" + u32 seq                                         (its echo: my RTT to the server)
//   up:   "DSR\x07" + u64 dst account + u8 kind (0 ask, 1 answer) + u32 seq
//   down: "DSR\x07" + u64 src account + u8 kind + u32 seq             (the relay swaps dst for src)
// An old server answers none of them (no data: "—"); an old client never registers a ping endpoint (the server does
// not list it, its row shows "—"). The game's and the voice's sockets are not touched.
#include "port/ds-ping.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <random>
#include <thread>

namespace Port::Ping {

namespace {

#if defined(_WIN32)
using sock_t              = SOCKET;
constexpr sock_t kBadSock = INVALID_SOCKET;
#else
using sock_t              = int;
constexpr sock_t kBadSock = -1;
#endif

constexpr int    kRelayPort = 3758;
constexpr double kEvery     = 2.0;  // a probe to the server and to each player
constexpr double kTimeout   = 3.0;  // a probe without answer after this: lost
constexpr size_t kWindow    = 15;   // the loss over the last 15 probes (30 s)
constexpr double kFresh     = 10.0; // an end-to-end answer older than this: the estimate (server + server) instead
constexpr size_t kMaxPeers  = 16;

double NowS() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Probe {
	uint32_t seq  = 0;
	double   sent = 0;
	bool     got  = false;
};
struct Track { // one target: the server or a player
	std::deque<Probe> q;
	double            rtt = -1, jitter = -1, last_sample = -1, last_ok = 0;
	void Sent(uint32_t seq, double t) {
		q.push_back({seq, t, false});
		while (q.size() > kWindow) q.pop_front();
	}
	bool Got(uint32_t seq, double t) {
		for (auto& p: q)
			if (p.seq == seq && !p.got) {
				p.got = true;
				const double ms = (t - p.sent) * 1000.0;
				rtt             = rtt < 0 ? ms : rtt * 0.75 + ms * 0.25;
				if (last_sample >= 0) jitter = jitter < 0 ? std::fabs(ms - last_sample) : jitter * 0.8 + std::fabs(ms - last_sample) * 0.2;
				else jitter = 0;
				last_sample = ms;
				last_ok     = t;
				return true;
			}
		return false;
	}
	int Loss(double t) const {
		int aged = 0, lost = 0;
		for (const auto& p: q)
			if (p.got || t - p.sent > kTimeout) {
				aged++;
				if (!p.got) lost++;
			}
		return aged == 0 ? -1 : lost * 100 / aged;
	}
};

std::mutex                    g_m;
Track                         g_server;
std::map<uint64_t, Track>     g_peers;   // account -> end to end
std::vector<PeerInfo>         g_list;    // the F3 list's players
std::atomic<bool>             g_started {false};
std::string (*g_host_fn)()  = nullptr;
std::string (*g_token_fn)() = nullptr;

// KYTY_PING_PRUEBA=<ms>[,<loss %>]
int g_test_ms = 0, g_test_loss = 0;

Stat Of(const Track& t, double now) {
	Stat s;
	if (t.rtt < 0) return s;
	s.ms     = static_cast<int>(std::lround(t.rtt));
	s.jitter = static_cast<int>(std::lround(std::max(0.0, t.jitter)));
	s.loss   = t.Loss(now);
	return s;
}

Stat StatFor(const PeerInfo& p, double now) { // under g_m
	if (auto it = g_peers.find(p.account); p.account != 0 && it != g_peers.end() && it->second.rtt >= 0 && now - it->second.last_ok < kFresh) {
		Stat s   = Of(it->second, now);
		s.direct = true;
		return s;
	}
	const Stat me = Of(g_server, now);
	if (me.ms < 0 || p.server_ms < 0) return {};
	Stat s;
	s.ms              = me.ms + p.server_ms;
	s.jitter          = std::max(0, me.jitter) + std::max(0, p.server_jitter);
	const double keep = (1.0 - std::max(0, me.loss) / 100.0) * (1.0 - std::max(0, p.server_loss) / 100.0);
	s.loss            = me.loss < 0 && p.server_loss < 0 ? -1 : static_cast<int>(std::lround((1.0 - keep) * 100.0));
	return s;
}

void Loop() {
#if defined(_WIN32)
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
	{ WSADATA wsa {}; WSAStartup(MAKEWORD(2, 2), &wsa); }
#endif
	const std::string host = g_host_fn != nullptr ? g_host_fn() : std::string("127.0.0.1");
	sock_t            s    = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == kBadSock) {
		std::printf("[online] ping: no se pudo abrir el socket UDP: sin ping\n");
		std::fflush(stdout);
		return;
	}
	if (g_test_ms > 0 || g_test_loss > 0)
		std::printf("[online] ping: medicion por el relay %s:%d cada 2 s [PRUEBA KYTY_PING_PRUEBA: +%d ms y %d %% de perdida en los paquetes de ping]\n",
		            host.c_str(), kRelayPort, g_test_ms, g_test_loss);
	else std::printf("[online] ping: medicion por el relay %s:%d cada 2 s\n", host.c_str(), kRelayPort);
	std::fflush(stdout);
	sockaddr_in addr {};
	bool        addr_ok = false;
	double      last_resolve = -100, last_probe = 0, last_log = NowS(), started = NowS();
	bool        said_old = false, said_ok = false;
	uint32_t    seq = 1;
	struct Held {
		double      due;
		std::string data;
	};
	std::deque<Held>             held; // (KYTY_PING_PRUEBA) my packets held back
	std::mt19937                 rng(static_cast<uint32_t>(started * 1000.0));
	std::uniform_real_distribution<double> uni(0.0, 1.0);
	std::vector<char>            buf(2048);
	const auto send_now = [&](const std::string& d) {
		sendto(s, d.data(), static_cast<int>(d.size()), 0, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
	};
	const auto send = [&](const std::string& d, double now) {
		if (g_test_loss > 0 && uni(rng) * 100.0 < g_test_loss) return;
		if (g_test_ms <= 0) return send_now(d);
		held.push_back({now + g_test_ms * (0.8 + 0.4 * uni(rng)) / 1000.0, d});
	};
	for (;;) {
		const double now = NowS();
		if (!addr_ok && now - last_resolve > 10) {
			last_resolve = now;
			addrinfo hints {};
			hints.ai_family   = AF_INET;
			hints.ai_socktype = SOCK_DGRAM;
			addrinfo* res     = nullptr;
			if (getaddrinfo(host.c_str(), std::to_string(kRelayPort).c_str(), &hints, &res) == 0 && res != nullptr) {
				std::memcpy(&addr, res->ai_addr, sizeof(addr));
				addr_ok = true;
				freeaddrinfo(res);
			}
		}
		for (auto it = held.begin(); it != held.end();) {
			if (it->due <= now) {
				send_now(it->data);
				it = held.erase(it);
			} else {
				++it;
			}
		}
		const std::string token = g_token_fn != nullptr ? g_token_fn() : std::string();
		if (addr_ok && !token.empty() && now - last_probe >= kEvery) {
			last_probe = now;
			std::vector<uint64_t> to;
			std::string           hello("DSR\x06", 4);
			{
				std::lock_guard lock(g_m);
				const Stat      me = Of(g_server, now);
				const uint16_t  ms = me.ms < 0 ? 0xFFFF : static_cast<uint16_t>(std::min(me.ms, 0xFFFE));
				const uint8_t   ls = me.loss < 0 ? 0xFF : static_cast<uint8_t>(me.loss);
				const uint16_t  jt = me.ms < 0 ? 0xFFFF : static_cast<uint16_t>(std::min(me.jitter, 0xFFFE));
				hello.append(reinterpret_cast<const char*>(&seq), 4);
				hello.append(reinterpret_cast<const char*>(&ms), 2);
				hello.push_back(static_cast<char>(ls));
				hello.append(reinterpret_cast<const char*>(&jt), 2);
				g_server.Sent(seq, now);
				for (const auto& p: g_list)
					if (p.account != 0 && to.size() < kMaxPeers) to.push_back(p.account);
				for (const uint64_t a: to) g_peers[a].Sent(seq, now);
				for (auto it = g_peers.begin(); it != g_peers.end();) // players gone from the list
					it = std::find(to.begin(), to.end(), it->first) == to.end() ? g_peers.erase(it) : std::next(it);
			}
			hello += token;
			send(hello, now);
			for (const uint64_t a: to) {
				std::string e("DSR\x07", 4);
				e.append(reinterpret_cast<const char*>(&a), 8);
				e.push_back('\0');
				e.append(reinterpret_cast<const char*>(&seq), 4);
				send(e, now);
			}
			seq++;
			if (!said_ok && !said_old && now - started > 15) {
				std::lock_guard lock(g_m);
				if (g_server.rtt < 0) {
					said_old = true;
					std::printf("[online] ping: el servidor no contesta al eco de ping (servidor antiguo): sin ping (\"—\" en la lista F3)\n");
					std::fflush(stdout);
				}
			}
		}
		if (now - last_log >= 30) { // the session's players: ping, jitter, loss
			last_log = now;
			std::vector<std::pair<std::string, Stat>> rows;
			Stat                                      me;
			{
				std::lock_guard lock(g_m);
				me = Of(g_server, now);
				for (const auto& p: g_list)
					if (p.session) rows.emplace_back(p.name, StatFor(p, now));
			}
			for (const auto& [name, st]: rows) {
				if (st.ms < 0) std::printf("[online] ping con %s: sin datos (cliente o servidor antiguo, o aun midiendo)\n", name.c_str());
				else
					std::printf("[online] ping con %s: %d ms (variacion %d ms, perdida %d %%, %s; tu ping al servidor %d ms)\n", name.c_str(), st.ms,
					            std::max(0, st.jitter), std::max(0, st.loss), st.direct ? "directo por el relay" : "estimado: servidor + servidor", me.ms);
			}
			if (!rows.empty()) std::fflush(stdout);
		}
		fd_set rs;
		FD_ZERO(&rs);
		FD_SET(s, &rs);
		timeval wait {0, held.empty() ? 200000 : 10000};
		if (select(static_cast<int>(s + 1), &rs, nullptr, nullptr, &wait) <= 0) continue;
		const int n = static_cast<int>(recv(s, buf.data(), static_cast<int>(buf.size()), 0));
		if (n < 8 || std::memcmp(buf.data(), "DSR", 3) != 0) continue;
		const double t = NowS();
		if (buf[3] == 6) {
			uint32_t q = 0;
			std::memcpy(&q, buf.data() + 4, 4);
			std::lock_guard lock(g_m);
			if (g_server.Got(q, t) && !said_ok) {
				said_ok = true;
				std::printf("[online] ping: el servidor contesta (%d ms hasta el servidor)\n", static_cast<int>(std::lround(g_server.rtt)));
				std::fflush(stdout);
			}
		} else if (buf[3] == 7 && n >= 17) {
			uint64_t src = 0;
			uint32_t q   = 0;
			std::memcpy(&src, buf.data() + 4, 8);
			std::memcpy(&q, buf.data() + 13, 4);
			if (buf[12] == 0) { // his probe: back to him at once (through the relay)
				std::string e("DSR\x07", 4);
				e.append(reinterpret_cast<const char*>(&src), 8);
				e.push_back('\x01');
				e.append(reinterpret_cast<const char*>(&q), 4);
				send(e, t);
			} else {
				std::lock_guard lock(g_m);
				if (auto it = g_peers.find(src); it != g_peers.end()) it->second.Got(q, t);
			}
		}
	}
}

} // namespace

void Start(std::string (*host)(), std::string (*token)()) {
	if (g_started.exchange(true)) return;
	g_host_fn  = host;
	g_token_fn = token;
	if (const char* v = std::getenv("KYTY_PING_PRUEBA"); v != nullptr && *v != '\0') {
		g_test_ms = std::clamp(std::atoi(v), 0, 2000);
		if (const char* c = std::strchr(v, ',')) g_test_loss = std::clamp(std::atoi(c + 1), 0, 100);
	}
	std::thread(Loop).detach();
}

void SetPeers(const std::vector<PeerInfo>& peers) {
	std::lock_guard lock(g_m);
	g_list = peers;
}

Stat Get(const std::string& name) {
	const double    now = NowS();
	std::lock_guard lock(g_m);
	for (const auto& p: g_list)
		if (p.name == name) return StatFor(p, now);
	return {};
}

Stat Mine() {
	const double    now = NowS();
	std::lock_guard lock(g_m);
	return Of(g_server, now);
}

float Level(const Stat& s) {
	if (s.ms < 0) return -1.0f;
	const float ms = static_cast<float>(s.ms);
	float       l  = ms <= 60 ? 0.0f : ms <= 100 ? (ms - 60) / 40.0f : ms <= 150 ? 1.0f + (ms - 100) / 50.0f : ms <= 200 ? 2.0f + (ms - 150) / 50.0f : 3.0f;
	if (s.loss > 5) l += 1.0f;
	return std::min(l, 3.0f);
}

} // namespace Port::Ping
