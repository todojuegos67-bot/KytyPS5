// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (online4/online5) The online of the Demon's Souls port: our own server inside the port ("Demon's Souls.exe" --servidor: in the
// background, icon by the clock, optionally started with Windows) and what the F2 > Online page needs. ds-online.cpp.
#include <map>
#include <string>
#include <vector>

namespace Port::Online {

constexpr int kDefaultPort = 31415; // (online5) TCP: the game server (/dsmaster, /dsgame) and the PSN-like WebAPI
constexpr int kAccountPort = 31413; // TCP: accounts (register / login)
constexpr int kRelayPort   = 3758;  // UDP: the P2P relay
// (online10) Everyone uses the same server: the owner's PC through DuckDNS (always its current public IP).
constexpr const char* kPublicServer = "bloodbornetdj67.duckdns.org";
// 127.0.0.1 when this PC runs the server (the owner: no router loop), else kPublicServer. Blocking up to ~3 s (cached 30 s).
std::string ServerHost();
// (online-def) The server that answers: "127.0.0.1" (this PC's), kPublicServer, or "" (none: play offline). Both probed
// at once (~3 s at worst), the answer kept; one younger than max_age_s comes back at once. PrefetchServer: in the background.
std::string ReachableServer(int max_age_s);
void        PrefetchServer();

bool IsServerCommand(int argc, char* argv[]); // --servidor [port]
int  ServerMain(int argc, char* argv[]);      // the server process (tray icon); returns at "Cerrar el servidor"

// The host's server, started in the background if it does not answer (launch, "Ser anfitrion").
bool EnsureHost(int port);
bool StartServer(int port);
void StopServer();
// One getServerState to host:port (timeout ~3 s): true if a Demon's Souls server answered. *info: a short text.
bool Probe(const std::string& host_port, std::string* info);
// Windows: start the server with the user's session (HKCU Run, no admin).
bool Autostart();
bool SetAutostart(bool on, int port);
// Windows firewall: inbound TCP 31413 + 31415 and UDP 3758 for this exe (one UAC prompt). FirewallReady: the rule is there.
bool FirewallReady();
bool AddFirewallRule(int port);
std::string PublicIp(); // blocking (~2 s): from the internet (empty: unknown)
std::string LanIp();    // this PC on the local network
std::string MakeCode(const std::string& ip_port);
std::string ReadCode(const std::string& text); // a DS- code, IP:port, host:port or bare IP -> host:port ("" invalid)
std::string DataFolder();
// (online5) Account on the server (port 31413): register or log in. true: ok; *error: the server's reason.
bool CreateAccount(const std::string& host, const std::string& name, const std::string& password, std::string* error);
// (cuenta-auto) The same register (/cuenta/registro, same protocol) with the cases told apart: kRegOk, kRegTaken (409:
// "ese nombre ya existe"; a login with this password tells if it is already ours), kRegNoAnswer (server down or no
// reply), kRegRefused (any other refusal, *error the server's reason).
enum RegResult { kRegOk = 1, kRegTaken = 0, kRegNoAnswer = -1, kRegRefused = -2 };
RegResult RegisterAccount(const std::string& host, const std::string& name, const std::string& password, std::string* error);
// (cuenta-auto) POST /cuenta/login: true when name + password are a valid account on the server.
bool CheckAccount(const std::string& host, const std::string& name, const std::string& password);
// (cuenta-clave) POST /cuenta/login with the cases told apart: kRegOk (name + password valid), kRegRefused (401: the name
// does not exist or the password is not its one; *error the server's reason), kRegNoAnswer (server down or no reply).
RegResult LoginAccount(const std::string& host, const std::string& name, const std::string& password, std::string* error);
// (cuenta-clave) POST /cuenta/cambiar {name, password (the current one), nueva}: the server checks the current password and
// keeps the new one (new salt and hash). kChgOld: a server without /cuenta/cambiar (it answers it as a login: ok without
// "cambiada"), nothing changed. Only kChgOk changed the password on the server.
enum ChangeResult { kChgOk = 1, kChgWrong = 0, kChgNoAnswer = -1, kChgOld = -2, kChgRefused = -3 };
ChangeResult ChangePassword(const std::string& host, const std::string& name, const std::string& password, const std::string& nueva, std::string* error);
// (online5) The server's state (/kyty/estado) as JSON text ("" if it does not answer).
std::string ServerState(const std::string& host_port);
// (chat1) One call to /kyty/chat: sends `text` to `to` (both empty: only reads), returns the messages waiting for this
// account and who is connected. false: no answer or the account was refused (*error).
struct ChatMessage {
	std::string from, text;
	long long   t = 0;
};
bool Chat(const std::string& host_port, const std::string& name, const std::string& password, const std::string& to, const std::string& text,
          std::vector<ChatMessage>* inbox, std::vector<std::string>* online, std::string* error);

// (invocar1) KYTY_INVOCAR=1: the F3 summon list. One call to /kyty/invocar (see ds-online-core.inc): op "lista",
// "invitar" (to), "responder" (id, yes) or "cancelar" (id). Every call also returns who is in the game now, the
// invitations waiting for this player's answer and the answers to its own. Only account names: never an IP.
struct Invitation {
	std::string id, from;
	long long   t        = 0;
	bool        invasion = false; // (duelo1) a duel: the inviter would enter my world as a red phantom
	// (rando-visita) co-op: the inviter's randomizer world "<seed>|<difficulty>|<worlds>" ("" without randomizer);
	// |world_known| false: an older server that does not say it.
	std::string world;
	bool        world_known = false;
	std::string world_key; // its sala key (KYTY_DS_SALA, "" without randomizer)
};
struct InviteAnswer {
	std::string id, who;
	bool        yes = false;
	std::string account; // (invocar6) the guest's accountId when yes: the host's emulator summons its invisible sign
	bool        invasion = false; // (duelo1) my duel challenge: on yes I enter their world as a red phantom
	std::string world;              // (rando-visita) duel accepted: the acceptor's (host's) randomizer world, as above
	bool        world_known = false;
	std::string world_key;
};
struct InvokeState {
	std::vector<std::string>  online;
	std::vector<Invitation>   invitations;
	std::vector<InviteAnswer> answers;
	std::string               id; // "invitar": the invitation's id
	long long                 points = -1;                // (nivel1) mine (-1: not given)
	std::map<std::string, long long> levels;               // (nivel1) name -> points of the players listed
	struct Cup {                                           // (ronda1) a round that ended: its winner(s)
		std::vector<std::string> winners;
		long long                points = 0;
		std::vector<std::pair<std::string, long long>> all; // (perder1) everybody of the round, by points (most first)
		bool                     duel = false;              // (duelo2) a duel's result (points = the winner's wins)
	};
	std::vector<Cup> cups;
	std::string      dest; // (invocar11) a guest: the spot of the host that summons it ("x,y,z")
	std::map<std::string, long long> duel_wins; // (duelo2) duel wins of the players listed (and mine)
	std::string      invader;                   // (duelo1) "responder" yes to a duel: the challenger's accountId (its red sign)
	int              gifts_owed = -1;           // (regalo1) gifts still owed for the online points (-1: not given)
	std::vector<std::string> gifts_given;       // (regalo1) the unique items already given ("W20200", ...)
	long long        gifts_upto = -1;           // (regalo2) the points already rewarded by the server ("hasta"; -1: old server)
	std::string      gift_answer;               // (regalo2) op "regalo": "dado" / "repetido" ("" : old server)
	bool             gift_bosses_known = false; // (regalo3) the server sent "jefes" (old server: no boss gifts)
	std::vector<std::string> gift_bosses;       // (regalo3) boss flags whose gift this account already got ("4096", ...)
	struct PeerPing {                           // (ping1) "ping": a listed player's RTT to the relay (its own measure)
		std::string account;
		int         ms = -1, jitter = -1, loss = -1;
		bool        session = false; // JOINED with me in the same game session
	};
	std::map<std::string, PeerPing> pings;      // name -> (empty: an old server, or nobody with a new client)
	struct Pvp { // (pvp1) F3 > Sala PVP (ds-online-core.inc PvpEstado)
		bool known = false; // the server has salas PVP
		struct Sala {
			std::string host, zone;
			int         players = 0, max = 6;
			bool        running = false;
		};
		std::vector<Sala> rooms;    // open salas of others
		bool        mine = false;   // I am in one
		std::string host, zone;
		bool        i_host = false, open = false, running = false;
		int         area = 0, sect = 0, spawn = 0, left = 0, alive = 0, total = 0, max = 6, kills = 0, qty = 1, streak = 0, best = 0;
		std::string item;
		std::vector<std::string> bring; // host: red accountIds to touch
		bool        result = false;     // a round ended (once)
		std::string res_zone, res_why;
		struct Row {
			std::string name, item;
			int         kills = 0, souls = 0, item_id = 0, qty = 0, best = 0;
			bool        winner = false, host = false;
		};
		std::vector<Row> ranking;
	} pvp;
};
// (ranking1) The online level's ranking for the launcher (POST /kyty/ranking, read only): the top 5 and my place.
struct RankingEntry {
	int         place = 0;
	std::string name;
	long long   points = 0;
	long long   defeats = 0; // (duelo2) duels only
};
struct RankingState {
	std::vector<RankingEntry> top;
	RankingEntry              me; // place 0: not ranked (no points)
	std::vector<RankingEntry> duels; // (duelo2) top 5 by duel wins
};
bool Ranking(const std::string& host_port, const std::string& name, RankingState* out);
// (telemetria1) The session's performance summary (ds-telemetria.cpp) to POST /kyty/telemetria on ServerHost():31415
// (~3 s timeouts; only from the hidden sender process, never the game). true: an answer (*status its HTTP code).
bool SendTelemetry(const std::string& json, int* status);
// (grupo2) F3 pairs only players with the same group password: the game's Network > Password, or "todojuegos67".
constexpr const char* kPublicGroup = "todojuegos67";
void        SetInvokeGroup(const std::string& group);
std::string InvokeGroup();
// (rando-visita) This game can take another player's randomizer world live (ds-invocar.inc sets it from
// local/rando-msb.h AdoptaOn): sent as "adopta" with every /kyty/invocar call.
void SetRandoAdopta(bool on);
bool RandoAdopta();
bool Invoke(const std::string& host_port, const std::string& name, const std::string& password, const std::string& op, const std::string& to,
            const std::string& id, bool yes, InvokeState* state, std::string* error);

// (chat-tr) Automatic translation of the chat messages received, to the reader's menu language. Free, no key:
// Google's public endpoint (translate.googleapis.com, client=gtx) first, MyMemory (api.mymemory.translated.net,
// ~5000 chars/day per IP) if it fails. One worker thread, 3 s timeouts, a cache per text+language; never blocks.
// TranslatedText: the translation when ready and different from `text`; empty while pending, if the message is
// already in `lang` or if every service failed (then the original is shown; it is tried again after 2 minutes).
std::string TranslatedText(const std::string& text, const std::string& lang);
// Pure helpers (tested offline): percent-encoding of UTF-8, the request paths, and the answers' parsing.
std::string UrlEncode(const std::string& s);
std::string GoogleTranslatePath(const std::string& text, const std::string& lang);
std::string MyMemoryPath(const std::string& text, const std::string& lang);
// true: an answer was read (*out the translation, *src the detected language, e.g. "en").
bool ParseGoogleTranslate(const std::string& json, std::string* out, std::string* src);
bool ParseMyMemory(const std::string& json, std::string* out, std::string* src);

} // namespace Port::Online
