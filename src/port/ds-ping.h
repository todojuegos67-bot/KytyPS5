// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (ping1) "Demon's Souls" PC port: the ping to each player of the F3 list (ds-ping.cpp).
// One UDP socket of its own to the server's relay (3758, the same path as the game's P2P packets and the voice), one
// thread at below-normal priority (nothing on the render thread or the game's). Every 2 s:
//  - a ping hello to the server ("DSR\x06"): its echo is my RTT to the server; the hello also tells the server my RTT,
//    jitter and loss, which it publishes in the F3 list (/kyty/invocar "ping") for the others;
//  - an echo to each listed player with a ping endpoint ("DSR\x07", me -> server -> him -> server -> me): the real
//    round trip through the relay, end to end.
// Per player: a moving average of the RTT, the jitter (mean |difference| of consecutive samples) and the loss (%) over
// the last 15 probes (30 s). No end-to-end answer (an old client, or not yet): my RTT to the server + his (both as the
// server published them). Nothing at all (an old server / client): no data ("—" in the list).
// KYTY_PING_PRUEBA=<ms>[,<loss %>]: test switch, every ping packet of mine is held back <ms> (+-20 % random) and that
// share of them dropped: only the measurement, never the game's or the voice's packets.
#include <cstdint>
#include <string>
#include <vector>

namespace Port::Ping {

struct PeerInfo { // from the F3 list (/kyty/invocar "ping"), refreshed every 2 s
	std::string name;
	uint64_t    account   = 0;
	int         server_ms = -1; // his RTT to the server (-1: not given)
	int         server_jitter = -1;
	int         server_loss   = -1;
	bool        session = false; // he and I are JOINED in the same game session (co-op / duel)
};
struct Stat {
	int  ms     = -1; // -1: no data
	int  jitter = -1;
	int  loss   = -1; // %
	bool direct = false; // true: measured end to end; false: my RTT to the server + his
};

// Once: the thread. host(): the server; token(): the relay token of the logged account (libs/network.cpp).
void Start(std::string (*host)(), std::string (*token)());
void SetPeers(const std::vector<PeerInfo>& peers);
Stat Get(const std::string& name); // under a mutex (a small map): the F3 list's rows
Stat Mine();                        // my RTT to the server

// Pure: the colour of a ping, 0 green (<= 60 ms) .. 3 red (>= 200 ms), smooth between (100 yellow, 150 orange); one level
// worse with loss > 5 %. -1: no data.
float Level(const Stat& s);

} // namespace Port::Ping
