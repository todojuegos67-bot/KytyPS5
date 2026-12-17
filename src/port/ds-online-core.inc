// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (online4) Demon's Souls online server, inside the port: the same API as tools/online/servidor.py (online2/3), formats
// from the eboot (01.007.000) with Ghidra:
//   envelope {"ServerState":0,"data":...} (DSNetworkClient::_AnalyzeMessage @0x6605b0)
//   /dsmaster/ss getServerState (@0x6614a0) - /dsgame/playerdata login, addNewAccount, initializeMultiplay,
//   getMultiplayGrade, getTimeMessage - /dsgame/bloodmessages addBloodMessage, getBloodMessage (@0x670040),
//   updateBloodMessageGrade, getBloodMessageGrade, deleteBloodMessage - /dsgame/replay addReplayData,
//   getReplayList (@0x66eff0), getReplayData (@0x671120) - /dsgame/character setWanderingGhost, getWanderingGhost
//   (@0x66ebf0) - /dsgame/qwc getQWCData (@0x672e40) - /dsgame/sos addSummonSign (case 6 of @0x6605b0),
//   deleteSummonSign, getSummonSigns, getForceSummons. Anything else: logged, answered {} (a valid empty answer).
// Portable part (JSON, storage, commands, the HTTP loop over sockets); ds-online.inc has the Windows side.
// Data: one JSON file per table in the data folder (written whole on each change: small tables, capped).
namespace OnlineCore {

// ---- JSON ---------------------------------------------------------------------------------------------------------
struct J {
	enum class T { Null, Bool, Num, Str, Arr, Obj };
	T                                   t = T::Null;
	bool                                b = false;
	double                              n = 0.0;
	bool                                is_int = false;
	long long                           i = 0;
	std::string                         s;
	std::vector<J>                      a;
	std::vector<std::pair<std::string, J>> o;

	static J Int(long long v) { J j; j.t = T::Num; j.is_int = true; j.i = v; j.n = static_cast<double>(v); return j; }
	static J Num(double v) { J j; j.t = T::Num; j.n = v; return j; }
	static J Str(std::string v) { J j; j.t = T::Str; j.s = std::move(v); return j; }
	static J Bool(bool v) { J j; j.t = T::Bool; j.b = v; return j; }
	static J Arr() { J j; j.t = T::Arr; return j; }
	static J Obj() { J j; j.t = T::Obj; return j; }
	const J* Get(const std::string& k) const {
		if (t != T::Obj) return nullptr;
		for (const auto& kv: o)
			if (kv.first == k) return &kv.second;
		return nullptr;
	}
	J& Set(const std::string& k, J v) {
		for (auto& kv: o)
			if (kv.first == k) return kv.second = std::move(v);
		o.emplace_back(k, std::move(v));
		return o.back().second;
	}
	void Push(J v) { a.push_back(std::move(v)); }
	long long AsInt(long long def = 0) const {
		if (t == T::Num) return is_int ? i : static_cast<long long>(n);
		if (t == T::Str) { char* e = nullptr; const long long v = std::strtoll(s.c_str(), &e, 10); return (e != s.c_str()) ? v : def; }
		if (t == T::Bool) return b ? 1 : 0;
		return def;
	}
	double AsNum(double def = 0.0) const {
		if (t == T::Num) return is_int ? static_cast<double>(i) : n;
		if (t == T::Str) { char* e = nullptr; const double v = std::strtod(s.c_str(), &e); return (e != s.c_str()) ? v : def; }
		return def;
	}
	std::string AsStr() const {
		if (t == T::Str) return s;
		if (t == T::Num) return is_int ? std::to_string(i) : std::to_string(n);
		return {};
	}
};

struct Parser {
	const char* p;
	const char* e;
	bool        ok = true;
	void ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++; }
	static void utf8(std::string& out, unsigned cp) {
		if (cp < 0x80) out += static_cast<char>(cp);
		else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
		else if (cp < 0x10000) { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
		else { out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); out += static_cast<char>(0x80 | (cp & 0x3F)); }
	}
	unsigned hex4() {
		unsigned v = 0;
		for (int k = 0; k < 4; k++) {
			if (p >= e) { ok = false; return 0; }
			const char c = *p++;
			v <<= 4;
			if (c >= '0' && c <= '9') v |= c - '0';
			else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
			else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
			else ok = false;
		}
		return v;
	}
	std::string str() {
		std::string out;
		p++; // "
		while (p < e && *p != '"') {
			if (*p == '\\') {
				p++;
				if (p >= e) break;
				const char c = *p++;
				switch (c) {
				case 'n': out += '\n'; break;
				case 't': out += '\t'; break;
				case 'r': out += '\r'; break;
				case 'b': out += '\b'; break;
				case 'f': out += '\f'; break;
				case 'u': {
					unsigned cp = hex4();
					if (cp >= 0xD800 && cp < 0xDC00 && p + 1 < e && p[0] == '\\' && p[1] == 'u') {
						p += 2;
						const unsigned lo = hex4();
						cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
					}
					utf8(out, cp);
					break;
				}
				default: out += c;
				}
			} else {
				out += *p++;
			}
		}
		if (p < e) p++; else ok = false;
		return out;
	}
	J val(int depth = 0) {
		ws();
		J j;
		if (p >= e || depth > 64) { ok = false; return j; }
		const char c = *p;
		if (c == '{') {
			p++;
			j.t = J::T::Obj;
			ws();
			if (p < e && *p == '}') { p++; return j; }
			while (ok) {
				ws();
				if (p >= e || *p != '"') { ok = false; break; }
				std::string k = str();
				ws();
				if (p >= e || *p != ':') { ok = false; break; }
				p++;
				j.o.emplace_back(std::move(k), val(depth + 1));
				ws();
				if (p < e && *p == ',') { p++; continue; }
				if (p < e && *p == '}') { p++; break; }
				ok = false;
			}
		} else if (c == '[') {
			p++;
			j.t = J::T::Arr;
			ws();
			if (p < e && *p == ']') { p++; return j; }
			while (ok) {
				j.a.push_back(val(depth + 1));
				ws();
				if (p < e && *p == ',') { p++; continue; }
				if (p < e && *p == ']') { p++; break; }
				ok = false;
			}
		} else if (c == '"') {
			j.t = J::T::Str;
			j.s = str();
		} else if (c == 't' && e - p >= 4 && std::strncmp(p, "true", 4) == 0) {
			p += 4; j = J::Bool(true);
		} else if (c == 'f' && e - p >= 5 && std::strncmp(p, "false", 5) == 0) {
			p += 5; j = J::Bool(false);
		} else if (c == 'n' && e - p >= 4 && std::strncmp(p, "null", 4) == 0) {
			p += 4;
		} else {
			const char* s = p;
			bool        real = false;
			while (p < e && (std::isdigit(static_cast<unsigned char>(*p)) || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')) {
				if (*p == '.' || *p == 'e' || *p == 'E') real = true;
				p++;
			}
			if (s == p) { ok = false; return j; }
			const std::string num(s, p);
			if (real) j = J::Num(std::strtod(num.c_str(), nullptr));
			else j = J::Int(std::strtoll(num.c_str(), nullptr, 10));
		}
		return j;
	}
};

inline bool Parse(const std::string& text, J* out) {
	Parser ps {text.data(), text.data() + text.size()};
	*out = ps.val();
	ps.ws();
	return ps.ok;
}

inline void Dump(const J& j, std::string& out) {
	switch (j.t) {
	case J::T::Null: out += "null"; break;
	case J::T::Bool: out += j.b ? "true" : "false"; break;
	case J::T::Num: {
		if (j.is_int) { out += std::to_string(j.i); break; }
		char buf[64];
		std::snprintf(buf, sizeof(buf), "%.9g", j.n);
		out += buf;
		if (std::strpbrk(buf, ".eEn") == nullptr) out += ".0"; // a float stays a float (pos_x...: the game reads doubles)
		break;
	}
	case J::T::Str:
		out += '"';
		for (unsigned char c: j.s) {
			if (c == '"') out += "\\\"";
			else if (c == '\\') out += "\\\\";
			else if (c == '\n') out += "\\n";
			else if (c == '\r') out += "\\r";
			else if (c == '\t') out += "\\t";
			else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); out += b; }
			else out += static_cast<char>(c);
		}
		out += '"';
		break;
	case J::T::Arr:
		out += '[';
		for (size_t k = 0; k < j.a.size(); k++) { if (k) out += ','; Dump(j.a[k], out); }
		out += ']';
		break;
	case J::T::Obj:
		out += '{';
		for (size_t k = 0; k < j.o.size(); k++) {
			if (k) out += ',';
			Dump(J::Str(j.o[k].first), out);
			out += ':';
			Dump(j.o[k].second, out);
		}
		out += '}';
		break;
	}
}
inline std::string Dump(const J& j) { std::string s; Dump(j, s); return s; }

// ---- storage ------------------------------------------------------------------------------------------------------
struct Store {
	std::filesystem::path dir;
	std::mutex            m;
	J                     cuentas = J::Obj(); // account -> {"grade_pendiente": n, ...}
	J                     mensajes = J::Arr(), replays = J::Arr(), fantasmas = J::Arr(), senales = J::Arr();

	J Load(const char* name, J def) {
		std::ifstream in(dir / name, std::ios::binary);
		if (!in) return def;
		std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		J j;
		return (Parse(text, &j) && j.t == def.t) ? j : def;
	}
	void Save(const char* name, const J& j) {
		std::error_code ec;
		std::filesystem::create_directories(dir, ec);
		const auto tmp = dir / (std::string(name) + ".tmp");
		{
			std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
			out << Dump(j);
		}
		std::filesystem::rename(tmp, dir / name, ec);
		if (ec) { std::filesystem::remove(dir / name, ec); std::filesystem::rename(tmp, dir / name, ec); }
	}
	void Open(const std::filesystem::path& d) {
		dir       = d;
		cuentas   = Load("cuentas.json", J::Obj());
		mensajes  = Load("mensajes.json", J::Arr());
		replays   = Load("manchas.json", J::Arr());
		fantasmas = Load("fantasmas.json", J::Arr());
		senales   = Load("senales.json", J::Arr());
	}
	static void Cap(J& arr, size_t max) {
		if (arr.a.size() > max) arr.a.erase(arr.a.begin(), arr.a.begin() + static_cast<long>(arr.a.size() - max));
	}
};

inline std::string Uuid() {
	static std::mt19937_64 rng {std::random_device {}() ^ static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count())};
	static std::mutex      m;
	std::lock_guard        lock(m);
	const uint64_t a = rng(), b = rng();
	char           buf[48];
	std::snprintf(buf, sizeof(buf), "%08X-%04X-%04X-%04X-%012llX", static_cast<unsigned>(a >> 32), static_cast<unsigned>((a >> 16) & 0xFFFF),
	              static_cast<unsigned>(0x4000 | (a & 0x0FFF)), static_cast<unsigned>(0x8000 | (b >> 50)), static_cast<unsigned long long>(b & 0xFFFFFFFFFFFFull));
	return buf;
}
inline double Now() { return static_cast<double>(std::time(nullptr)); }
// (servlog1) The server's event log for the admin: <exe folder>\logs\servidor-AAAAMMDD.log, one file per local day,
// appended, every line "AAAA-MM-DD HH:MM:SS mensaje". Events only (login, who is in the game, summons, duels, rounds,
// gifts, errors), in Spanish; never passwords or tokens, public IPs masked to /24. Ev() only queues (no disk I/O under
// the server's lock); a writer thread flushes every line it writes, at most 1 s after the event, and every 10 min asks
// the server (resumen) for "conectados ahora: N (...)".
struct EvLog {
	std::mutex                         m;
	std::condition_variable            cv;
	std::deque<std::pair<std::time_t, std::string>> q;
	std::filesystem::path              dir;
	std::thread                        th;
	bool                               stop = false;
	std::function<void()>              tick;    // every ~5 s (the server's sweep: who is in the game, timeouts)
	std::function<std::string()>       resumen; // every 10 min
	static void Stamp(std::time_t t, char* day, size_t dn, char* when, size_t wn) {
		std::tm lt {};
#if defined(_WIN32)
		localtime_s(&lt, &t);
#else
		localtime_r(&t, &lt);
#endif
		std::strftime(day, dn, "%Y%m%d", &lt);
		std::strftime(when, wn, "%Y-%m-%d %H:%M:%S", &lt);
	}
	void Start(const std::filesystem::path& folder) {
		dir = folder;
		std::error_code ec;
		std::filesystem::create_directories(dir, ec);
		th = std::thread([this] { Run(); });
	}
	void Stop() {
		{ std::lock_guard l(m); stop = true; }
		cv.notify_all();
		if (th.joinable()) th.join();
	}
	void Ev(const std::string& s) {
		if (dir.empty()) return;
		{ std::lock_guard l(m); if (q.size() < 100000) q.emplace_back(std::time(nullptr), s); }
		cv.notify_one();
	}
	void Run() {
		std::FILE*  f = nullptr;
		std::string open_day;
		auto        last_tick = std::chrono::steady_clock::now(), last_sum = last_tick;
		for (;;) {
			std::deque<std::pair<std::time_t, std::string>> batch;
			bool fin;
			{
				std::unique_lock l(m);
				cv.wait_for(l, std::chrono::seconds(1), [&] { return stop || !q.empty(); });
				batch.swap(q);
				fin = stop;
			}
			const auto now = std::chrono::steady_clock::now();
			if (!fin && tick && now - last_tick >= std::chrono::seconds(5)) { last_tick = now; tick(); }
			if (!fin && resumen && now - last_sum >= std::chrono::minutes(10)) { last_sum = now; batch.emplace_back(std::time(nullptr), resumen()); }
			{ std::lock_guard l(m); while (!q.empty()) { batch.push_back(std::move(q.front())); q.pop_front(); } }
			for (const auto& [t, s]: batch) {
				char day[16], when[32];
				Stamp(t, day, sizeof(day), when, sizeof(when));
				if (f == nullptr || open_day != day) { // (rotation: a new file each local day)
					if (f) std::fclose(f);
					open_day = day;
					const auto path = dir / ("servidor-" + open_day + ".log");
#if defined(_WIN32)
					f = _wfopen(path.wstring().c_str(), L"ab");
#else
					f = std::fopen(path.string().c_str(), "ab");
#endif
				}
				if (f) std::fprintf(f, "%s %s\r\n", when, s.c_str());
			}
			if (f && !batch.empty()) std::fflush(f);
			if (fin) break;
		}
		if (f) std::fclose(f);
	}
};
inline EvLog g_evlog;
inline void Ev(const std::string& s) { g_evlog.Ev(s); }
// (servlog1) "83.45.120.7:51234" -> "83.45.120.x" (privacy: /24 only); anything else (IPv6, names) -> "oculta"
inline std::string MaskIp(const std::string& client) {
	std::string ip = client.substr(0, client.rfind(':') == std::string::npos ? client.size() : client.rfind(':'));
	if (ip.rfind("::ffff:", 0) == 0) ip = ip.substr(7);
	if (std::count(ip.begin(), ip.end(), '.') != 3) return "oculta";
	return ip.substr(0, ip.rfind('.')) + ".x (/24)";
}
inline std::string GrupoTxt(const std::string& g) { return (g.empty() || g == "todojuegos67") ? "todojuegos67 (publica)" : "privada"; }

inline std::string Upper(std::string s) { for (auto& c: s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); return s; }

struct Server {
	Store       store;
	int         port = 8090;
	bool        see_own = true;      // (11-22) own messages / stains shown too, as on a real server (you rate/delete your own); without it you never saw your own and, with no one else online in that spot, nothing appeared. KYTY_ONLINE_SEE_OWN=0 to hide own.
	bool        show_signs = true;   // (11-23 sos1) other players' SOS signs: on (the P2P side, sessions + signaling + relay, is online5/8). Off: nobody saw a sign, so nobody could be summoned
	std::string log_path;
	std::mutex  log_m;
	std::map<std::string, long long> last_blk; // (11-23) account -> block of its last read (getBloodMessage...); fills a message sent with an invalid block (0xFFFFFFFF)
	std::atomic<long long> requests {0};
	std::string cur_client; // (servlog1) the caller of the request being handled (under store.m), for the event log
	std::set<std::string> ev_en_juego, ev_conectados; // (servlog1) last lists written to the event log

	static long long Block(const J& p) {
		for (const char* k: {"blockId", "block_id", "blockID"})
			if (const J* v = p.Get(k)) return static_cast<long long>(static_cast<uint32_t>(v->AsInt())); // (11-23) a 32-bit block: -1 and 4294967295 are the same block (a message stored as 4294967295 never matched a read as -1)
		return 0;
	}
	static std::string Account(const J& p) {
		for (const char* k: {"AccountId", "accountId"})
			if (const J* v = p.Get(k)) { auto s = v->AsStr(); if (!s.empty()) return s; }
		return "0";
	}
	static void Vec(const J* v, double* x, double* y, double* z) {
		*x = *y = *z = 0.0;
		if (v == nullptr) return;
		if (v->t == J::T::Obj) {
			if (const J* a = v->Get("x")) *x = a->AsNum();
			if (const J* a = v->Get("y")) *y = a->AsNum();
			if (const J* a = v->Get("z")) *z = a->AsNum();
		} else if (v->t == J::T::Arr && v->a.size() >= 3) {
			*x = v->a[0].AsNum(); *y = v->a[1].AsNum(); *z = v->a[2].AsNum();
		} else if (v->t == J::T::Num) {
			*y = v->AsNum();
		}
	}
	static void PutPos(J& row, const J& p) {
		double x, y, z;
		Vec(p.Get("pos"), &x, &y, &z);
		row.Set("pos_x", J::Num(x)); row.Set("pos_y", J::Num(y)); row.Set("pos_z", J::Num(z));
		Vec(p.Get("ang"), &x, &y, &z);
		row.Set("ang_x", J::Num(x)); row.Set("ang_y", J::Num(y)); row.Set("ang_z", J::Num(z));
	}
	static void CopyPos(J& to, const J& row) {
		for (const char* k: {"pos_x", "pos_y", "pos_z", "ang_x", "ang_y", "ang_z"}) {
			const J* v = row.Get(k);
			to.Set(k, J::Num(v ? v->AsNum() : 0.0));
		}
	}
	template <class F>
	static std::vector<const J*> Pick(const J& arr, F keep, size_t num) {
		std::vector<const J*> all;
		for (auto it = arr.a.rbegin(); it != arr.a.rend() && all.size() < 500; ++it)
			if (keep(*it)) all.push_back(&*it);
		static std::mt19937 rng {std::random_device {}()};
		std::shuffle(all.begin(), all.end(), rng);
		if (all.size() > num) all.resize(num);
		return all;
	}

	J State(const std::string& host) {
		J d = J::Obj();
		d.Set("serverState", J::Int(0)); // a number, else the game reads nothing more (@0x6614a0)
		d.Set("serverStateMsg", J::Str(""));
		d.Set("serverSandbox", J::Str("kyty"));
		d.Set("gameServerUrl", J::Str("http://" + host));
		d.Set("gameServerStatusMessageInterval", J::Int(600));
		d.Set("enableOnlineMultiplay", J::Bool(true)); // (online5) co-op / invasions through our sessions + relay
		d.Set("enableWanderingGhost", J::Bool(true));
		d.Set("getWanderingGhostInterval", J::Int(30)); // the game clamps 20..48
		d.Set("setWanderingGhostInterval", J::Int(30));
		d.Set("getBloodMessageNum", J::Int(50)); // 50..100
		d.Set("getReplayListNum", J::Int(50));
		// (invocar3) Ghidra @0x661960..0x661a45: each one is min(value, 50) into the table at 0x27256c0 indexed by signType
		// (0 getBlackPhantomNum = force-join, 1 getRedPhantomNum = red sign / black phantom, 2 getBluePhantomNum = blue sign /
		// white phantom, 3 getOrangePhantomNum); getSummonSigns (@0x662ca0) sends that table entry as "maxSigns". With 0 (as
		// before) every query asked for 0 signs and the server answered none: a sign put down was never seen.
		for (const char* k: {"getBluePhantomNum", "getRedPhantomNum", "getBlackPhantomNum", "getOrangePhantomNum"}) d.Set(k, J::Int(10));
		// (invocar6) 5..10 s (was 30..60): an F3 summon waits for the host's next getSummonSigns (Ghidra @0x661b33: Min
		// goes to the poll's interval, +0x198 of DSNetworkClient; Max is only clamped).
		d.Set("getSOSQueryInternvalMin", J::Int(5));
		d.Set("getSOSRefreshInternval", J::Int(30));
		d.Set("getSOSQueryInternvalMax", J::Int(10));
		return d;
	}

	// One command; *known false: answered {} (unknown command).
	J Command(const std::string& cmd, const J& p, const std::string& host, bool* known) {
		*known = true;
		const std::string acc = Account(p);
		if (cmd == "getServerState") return State(host);
		std::lock_guard lock(store.m);
		const long long blk_in = Block(p);
		if (blk_in != 0xFFFFFFFFLL && blk_in != 0 && cmd.rfind("get", 0) == 0) last_blk[acc] = blk_in;
		const long long blk_add = (blk_in == 0xFFFFFFFFLL || blk_in == 0) && last_blk.count(acc) ? last_blk[acc] : blk_in; // where the writer is reading = where it wrote
		J& user = [&]() -> J& {
			for (auto& kv: store.cuentas.o)
				if (kv.first == acc) return kv.second;
			store.cuentas.o.emplace_back(acc, J::Obj());
			return store.cuentas.o.back().second;
		}();
		if (cmd == "login") {
			if (!user.Get("creada")) user.Set("creada", J::Num(Now()));
			user.Set("ultimo", J::Num(Now()));
			store.Save("cuentas.json", store.cuentas);
			J d = J::Obj();
			d.Set("loginState", J::Int(1)); // 1: in (0 would ask to accept "agreement")
			return d;
		}
		if (cmd == "addNewAccount") {
			const bool fresh = user.Get("creada") == nullptr;
			if (fresh) user.Set("creada", J::Num(Now()));
			store.Save("cuentas.json", store.cuentas);
			J d = J::Obj();
			d.Set("createdNewAccount", J::Bool(fresh));
			return d;
		}
		if (cmd == "initializeMultiplay" || cmd == "initializeCharacter") return J::Obj();
		if (cmd == "getMultiplayGrade") { J d = J::Obj(); d.Set("multiPlayCount", J::Int(0)); return d; }
		if (cmd == "getTimeMessage") { J d = J::Obj(); d.Set("timeMessages", J::Arr()); d.Set("timeMessageIds", J::Arr()); return d; }
		if (cmd == "getQWCData") { // data: a list of 7 {wb, lr} (@0x672e40)
			// (modos-aislados1) The user's report: Satsuki la Negra (4-1, entity 420, lua: shown only if IsSuccessQWC(30120)
			// and event 711 off) appears ONLY when playing online, never offline. The only online input to that test is
			// this reply: the game takes it as the server's (global) world tendency (QWC object *(GDM+0x48): "Global QWC
			// value", "Server QWC applicable rate" +0x110, "Server QWC has been applied?" +0x115; dumpC.c ~514850-515230)
			// and the seven {wb:0, lr:0} we sent were applied over the player's own tendency (log 20261206-214729-777:
			// every world exactly 0.0 right after the login's /dsgame/qwc). Now no server tendency is given (empty list):
			// the game keeps the player's own, the same as offline. KYTY_ONLINE_QWC=1: the old neutral list.
			static const bool old_qwc = [] { const char* v = std::getenv("KYTY_ONLINE_QWC"); return v != nullptr && v[0] == '1'; }();
			J d = J::Arr();
			if (old_qwc)
				for (int k = 0; k < 7; k++) { J w = J::Obj(); w.Set("wb", J::Int(0)); w.Set("lr", J::Int(0)); d.Push(w); }
			std::printf("[modos-aislados] getQWCData: %s\n", old_qwc ? "tendencia del servidor neutra (KYTY_ONLINE_QWC=1, como antes)"
			                                                              : "sin tendencia del servidor: el juego conserva la de tu partida, igual que sin conexion");
			std::fflush(stdout);
			return d;
		}
		if (cmd == "addBloodMessage") {
			J row = J::Obj();
			row.Set("id", J::Str(Uuid())); row.Set("account", J::Str(acc)); row.Set("block", J::Int(blk_add));
			PutPos(row, p);
			for (const char* k: {"messageId", "mainMsgId", "addMsgCateId"}) { const J* v = p.Get(k); row.Set(k, J::Int(v ? v->AsInt() : 0)); }
			row.Set("up", J::Int(0)); row.Set("down", J::Int(0)); row.Set("t", J::Num(Now()));
			store.mensajes.Push(row);
			Store::Cap(store.mensajes, 20000);
			store.Save("mensajes.json", store.mensajes);
			return J::Obj();
		}
		if (cmd == "getBloodMessage") {
			const J*  n   = p.Get("messageNum");
			long long num = n ? n->AsInt(50) : 50;
			num = std::clamp(num <= 0 ? 50 : num, 1LL, 100LL);
			const long long blk = Block(p);
			auto rows = Pick(store.mensajes, [&](const J& r) { return static_cast<long long>(static_cast<uint32_t>(r.Get("block")->AsInt())) == blk && (see_own || r.Get("account")->AsStr() != acc); }, static_cast<size_t>(num));
			J list = J::Arr();
			for (const J* r: rows) {
				J m = J::Obj(); // the keys and types the game reads (@0x670040)
				m.Set("blood_msg_id", J::Str(r->Get("id")->AsStr()));
				m.Set("account_id", J::Str(r->Get("account")->AsStr()));
				m.Set("block_id", J::Int(r->Get("block")->AsInt()));
				CopyPos(m, *r);
				m.Set("message_id", J::Int(r->Get("messageId")->AsInt()));
				m.Set("main_msg_id", J::Int(r->Get("mainMsgId")->AsInt()));
				m.Set("add_msg_cate_id", J::Int(r->Get("addMsgCateId")->AsInt()));
				m.Set("grade_up", J::Int(r->Get("up")->AsInt()));
				m.Set("grade_down", J::Int(r->Get("down")->AsInt()));
				list.Push(m);
			}
			J d = J::Obj();
			d.Set("bloodMsgs", list);
			return d;
		}
		if (cmd == "updateBloodMessageGrade") {
			const J*          idv = p.Get("bloodMsgId");
			const std::string id  = Upper(idv ? idv->AsStr() : "");
			const long long   up = p.Get("upgrade") ? p.Get("upgrade")->AsInt() : 0, down = p.Get("downgrade") ? p.Get("downgrade")->AsInt() : 0;
			for (auto& r: store.mensajes.a)
				if (Upper(r.Get("id")->AsStr()) == id) {
					r.Set("up", J::Int(r.Get("up")->AsInt() + up));
					r.Set("down", J::Int(r.Get("down")->AsInt() + down));
					const std::string owner = r.Get("account")->AsStr();
					if (up > 0)
						for (auto& kv: store.cuentas.o)
							if (kv.first == owner) {
								const J* g = kv.second.Get("grade_pendiente");
								kv.second.Set("grade_pendiente", J::Int((g ? g->AsInt() : 0) + up));
							}
					store.Save("mensajes.json", store.mensajes);
					store.Save("cuentas.json", store.cuentas);
					break;
				}
			return J::Obj();
		}
		if (cmd == "getBloodMessageGrade") { // new ratings of my messages since the last ask (the game heals for them)
			const J*        g = user.Get("grade_pendiente");
			const long long n = g ? g->AsInt() : 0;
			user.Set("grade_pendiente", J::Int(0));
			if (n) store.Save("cuentas.json", store.cuentas);
			J d = J::Obj();
			d.Set("blood_message_grade", J::Int(n));
			return d;
		}
		if (cmd == "deleteBloodMessage") {
			const J*          idv = p.Get("bloodMsgId");
			const std::string id  = Upper(idv ? idv->AsStr() : "");
			auto& v = store.mensajes.a;
			const auto before = v.size();
			v.erase(std::remove_if(v.begin(), v.end(), [&](const J& r) { return Upper(r.Get("id")->AsStr()) == id && r.Get("account")->AsStr() == acc; }), v.end());
			if (v.size() != before) store.Save("mensajes.json", store.mensajes);
			return J::Obj();
		}
		if (cmd == "addReplayData") {
			J row = J::Obj();
			row.Set("id", J::Str(Uuid())); row.Set("account", J::Str(acc)); row.Set("block", J::Int(blk_add));
			PutPos(row, p);
			const J* data = p.Get("replayData");
			row.Set("data", J::Str(data == nullptr ? std::string() : data->t == J::T::Str ? data->s : Dump(*data)));
			row.Set("t", J::Num(Now()));
			store.replays.Push(row);
			Store::Cap(store.replays, 5000);
			store.Save("manchas.json", store.replays);
			return J::Obj();
		}
		if (cmd == "getReplayList") {
			long long num = 50;
			for (const char* k: {"replayNum", "maxReplayNum"})
				if (const J* v = p.Get(k)) num = v->AsInt(50);
			num = std::clamp(num <= 0 ? 50 : num, 1LL, 100LL);
			const long long blk = Block(p);
			auto rows = Pick(store.replays, [&](const J& r) { return static_cast<long long>(static_cast<uint32_t>(r.Get("block")->AsInt())) == blk && (see_own || r.Get("account")->AsStr() != acc); }, static_cast<size_t>(num));
			J list = J::Arr();
			for (const J* r: rows) {
				J m = J::Obj(); // @0x66eff0
				m.Set("replay_id", J::Str(r->Get("id")->AsStr()));
				m.Set("account_id", J::Str(r->Get("account")->AsStr()));
				m.Set("block_id", J::Int(r->Get("block")->AsInt()));
				CopyPos(m, *r);
				list.Push(m);
			}
			J d = J::Obj();
			d.Set("replays", list);
			return d;
		}
		if (cmd == "getReplayData") {
			const J*          idv = p.Get("replayMsgId");
			const std::string id  = Upper(idv ? idv->AsStr() : "");
			for (const auto& r: store.replays.a)
				if (Upper(r.Get("id")->AsStr()) == id) {
					J d = J::Obj(); // @0x671120
					d.Set("replayData", J::Str(r.Get("data")->AsStr()));
					d.Set("replayMsgId", J::Str(r.Get("id")->AsStr()));
					return d;
				}
			return J::Obj();
		}
		if (cmd == "setWanderingGhost") {
			const J* data = p.Get("replayData");
			if (data == nullptr || data->t != J::T::Str || data->s.empty()) return J::Obj();
			const long long blk = Block(p);
			auto& v = store.fantasmas.a;
			v.erase(std::remove_if(v.begin(), v.end(), [&](const J& r) { return r.Get("account")->AsStr() == acc && static_cast<long long>(static_cast<uint32_t>(r.Get("block")->AsInt())) == blk; }), v.end());
			J row = J::Obj();
			row.Set("account", J::Str(acc)); row.Set("block", J::Int(blk)); row.Set("data", J::Str(data->s)); row.Set("t", J::Num(Now()));
			store.fantasmas.Push(row);
			Store::Cap(store.fantasmas, 5000);
			store.Save("fantasmas.json", store.fantasmas);
			return J::Obj();
		}
		if (cmd == "getWanderingGhost") {
			const J*        n   = p.Get("maxGhostNum");
			const long long num = std::clamp(n ? n->AsInt(10) : 10LL, 0LL, 50LL);
			const long long blk = Block(p);
			const double    since = Now() - 30 * 60; // the last half hour
			J               list  = J::Arr();
			for (auto it = store.fantasmas.a.rbegin(); it != store.fantasmas.a.rend() && static_cast<long long>(list.a.size()) < num; ++it)
				if (static_cast<long long>(static_cast<uint32_t>(it->Get("block")->AsInt())) == blk && it->Get("t")->AsNum() > since && (see_own || it->Get("account")->AsStr() != acc))
					list.Push(J::Str(it->Get("data")->AsStr()));
			J d = J::Obj(); // base64 strings (@0x66ebf0)
			d.Set("sosWandering", J::Arr());
			d.Set("wandering", list);
			return d;
		}
		if (cmd == "addSummonSign") { // the game reads its own sign back: newSigns{signType, signList[{accountId, pos}]}
			const J* st = p.Get("signType");
			J        sign = J::Obj();
			sign.Set("accountId", J::Str(acc));
			sign.Set("platform", J::Int(p.Get("platform") ? p.Get("platform")->AsInt(1) : 1));
			double x, y, z;
			Vec(p.Get("pos"), &x, &y, &z);
			// (invocar7) an F3 summon: the sign goes where the HOST is (its emulator sent it, op "posicion"). Ghidra: the host
			// puts the touched sign's {u8 0, f32 x, y, z, i32 type} in the session's customData1 (PATCH, @0x13b8830) and the guest
			// joins only if it matches ITS OWN sign as the server echoed it here (log B 20261130-222518: the host moved the sign,
			// customData1 differed, the guest read it in a loop and never joined). Both copies come from this one JSON, so they
			// match; the phantom appears at the sign, by the host.
			if (auto ia = inv_activa.find(acc); ia != inv_activa.end() && Now() - ia->second.second < 300)
				if (auto hp = inv_pos.find(ia->second.first); hp != inv_pos.end()) x = hp->second[0], y = hp->second[1], z = hp->second[2];
			J pos = J::Obj();
			pos.Set("x", J::Num(x)); pos.Set("y", J::Num(y)); pos.Set("z", J::Num(z));
			sign.Set("pos", pos);
			if (const J* pd = p.Get("playerData")) sign.Set("playerData", *pd);
			auto& v = store.senales.a;
			v.erase(std::remove_if(v.begin(), v.end(), [&](const J& r) { return r.Get("account")->AsStr() == acc; }), v.end());
			J row = J::Obj();
			row.Set("account", J::Str(acc)); row.Set("type", J::Int(st ? st->AsInt() : 0)); row.Set("sign", sign); row.Set("t", J::Num(Now()));
			// (sos1) where and for whom it is: the eboot sends blockId, password and currentSoulLevel with the sign (@0x663680)
			row.Set("block", J::Int(Block(p)));
			row.Set("password", J::Str(p.Get("password") ? p.Get("password")->AsStr() : std::string()));
			row.Set("level", J::Int(p.Get("currentSoulLevel") ? p.Get("currentSoulLevel")->AsInt() : 0));
			// (invocar6) the invisible sign of an F3 summon (the guest's emulator puts it down after "Si"): only for that
			// host, whatever its type / password / block / form rules (see getSummonSigns).
			if (auto ia = inv_activa.find(acc); ia != inv_activa.end() && Now() - ia->second.second < 300) {
				row.Set("para", J::Str(ia->second.first));
				Log("invocar: senal invisible de " + acc + " para " + ia->second.first);
			}
			store.senales.Push(row);
			store.Save("senales.json", store.senales);
			J ns = J::Obj();
			ns.Set("signType", J::Int(st ? st->AsInt() : 0));
			J list = J::Arr();
			list.Push(sign);
			ns.Set("signList", list);
			J arr = J::Arr(); // (online9b) Ghidra @0x6605b0 case 6: newSigns[0].signList[0].accountId -- newSigns is an ARRAY (object crashed at 0x668af0)
			arr.Push(ns);
			J d = J::Obj();
			d.Set("newSigns", arr);
			return d;
		}
		if (cmd == "refreshSummonSign") { // (sos1) every 30 s while the sign is up (@0x662a30): keeps it alive here
			for (auto& r: store.senales.a)
				if (r.Get("account")->AsStr() == acc) r.Set("t", J::Num(Now()));
			return J::Obj();
		}
		if (cmd == "deleteSummonSign") {
			auto& v = store.senales.a;
			v.erase(std::remove_if(v.begin(), v.end(), [&](const J& r) { return r.Get("account")->AsStr() == acc; }), v.end());
			store.Save("senales.json", store.senales);
			return J::Obj();
		}
		if (cmd == "getSummonSigns" || cmd == "getForceSummons") {
			J list = J::Arr();
			if (cmd == "getSummonSigns" && show_signs) {
				// (sos1) The request (@0x662ca0): blockId, password, currentSoulLevel and signIdList[{maxSigns, signType,
				// ignorePassword, queryAttempt, currentSigns["<accountId>",...]}]; only sent in body form in a real block.
				// Answer per asked type: the live signs (refreshed in the last 2 min) of the OTHER players in the same block, with
				// the same password unless ignorePassword, not already in currentSigns, up to maxSigns.
				const long long   blk   = Block(p);
				const std::string pass  = p.Get("password") ? p.Get("password")->AsStr() : std::string();
				const J*          asked = p.Get("signIdList");
				auto Live = [&](const J& r) {
					return r.Get("account")->AsStr() != acc && r.Get("t")->AsNum() > Now() - 120 && !r.Get("para") &&
					       (!r.Get("block") || static_cast<long long>(static_cast<uint32_t>(r.Get("block")->AsInt())) == blk);
				};
				// (invocar3) Ghidra @0x65fac0 (the 3 s poll): type 1 (red signs) is always asked; type 2 (blue signs, co-op)
				// and type 0 (ignorePassword 1) only while the boss of that area is alive (@0x2078f0: event flag of
				// 0x24fbdc0[area][sub], e.g. 4096 for 1-1) or with the password setting on (settings +0x308, +0x2f0).
				// maxSigns is getXxxPhantomNum of getServerState (see State). Answered strictly by type, as PSN would.
				if (asked != nullptr && asked->t == J::T::Arr) {
					bool blue = false;
					for (const auto& q: asked->a) if (q.Get("signType") && q.Get("signType")->AsInt() == 2) blue = true;
					if (!blue)
						for (const auto& r: store.senales.a)
							if (Live(r) && r.Get("type")->AsInt() == 2) {
								Log("sos: " + acc + " no pide senales azules en el bloque " + std::to_string(blk) +
								    " (el juego no las busca si el jefe de la zona ya esta muerto, salvo con contrasena activada)");
								break;
							}
					for (const auto& q: asked->a) {
						const long long type   = q.Get("signType") ? q.Get("signType")->AsInt() : 0;
						const long long most   = q.Get("maxSigns") ? std::max<long long>(q.Get("maxSigns")->AsInt(), 0) : 8;
						const bool      any_pw = q.Get("ignorePassword") && q.Get("ignorePassword")->AsInt() != 0;
						std::set<std::string> have;
						if (const J* cur = q.Get("currentSigns"); cur != nullptr && cur->t == J::T::Arr)
							for (const auto& c: cur->a) have.insert(c.AsStr());
						J g = J::Obj();
						g.Set("signType", J::Int(type));
						g.Set("ignoredPassword", J::Int(any_pw ? 1 : 0));
						J signs = J::Arr();
						for (const auto& r: store.senales.a) {
							if (static_cast<long long>(signs.a.size()) >= most) break;
							if (!Live(r) || r.Get("type")->AsInt() != type || have.count(r.Get("account")->AsStr()) != 0) continue;
							if (!any_pw && (r.Get("password") ? r.Get("password")->AsStr() : std::string()) != pass) continue;
							signs.Push(*r.Get("sign"));
						}
						g.Set("signList", signs);
						if (!signs.a.empty()) Log("sos: " + std::to_string(signs.a.size()) + " senal(es) de tipo " + std::to_string(type) + " para " + acc + " en el bloque " + std::to_string(blk));
						if (!signs.a.empty()) list.Push(g); // (an empty newSigns array, as before, when there is nothing)
					}
				} else { // (no signIdList: as before, every live sign of the block grouped by type)
					std::map<long long, J> groups;
					for (const auto& r: store.senales.a)
						if (Live(r)) {
							const long long t = r.Get("type")->AsInt();
							auto&           g = groups[t];
							if (g.t != J::T::Obj) { g = J::Obj(); g.Set("signType", J::Int(t)); g.Set("ignoredPassword", J::Int(0)); g.Set("signList", J::Arr()); }
							for (auto& kv: g.o) if (kv.first == "signList") kv.second.Push(*r.Get("sign"));
						}
					for (auto& kv: groups) list.Push(kv.second);
				}
			}
			// (invocar6) an F3 summon's sign for this host: given whatever it asked (SetSummonSigns @0x671580 files it by
			// its signType), at the host's own spot (see addSummonSign); the host's emulator touches it at once (ds-invocar.inc).
			if (cmd == "getSummonSigns")
				for (const auto& r: store.senales.a)
					if (r.Get("para") && r.Get("para")->AsStr() == acc && r.Get("t")->AsNum() > Now() - 120) {
						const J& sign = *r.Get("sign"); // (invocar7) exactly as echoed to the guest (customData1 must match)
						J g = J::Obj();
						g.Set("signType", J::Int(r.Get("type") ? r.Get("type")->AsInt() : 2)); // (duelo1) red: 1
						g.Set("ignoredPassword", J::Int(0));
						J one = J::Arr();
						one.Push(sign);
						g.Set("signList", one);
						list.Push(g);
						Log("invocar: senal invisible de " + r.Get("account")->AsStr() + " entregada a " + acc);
					}
			J d = J::Obj();
			d.Set("newSigns", list);
			return d;
		}
		*known = false;
		return J::Obj();
	}

	// ---- (online5) Accounts (port 31413), PSN WebAPI of PS5 used by the game (port 31415), push events ---------------
	// Exactly the calls of the eboot's NexusRevolution2 PS4_PS5_Crossgen matching (Ghidra, see INFORME.md):
	//   GET    /v1/users/me/gameSessions?fields=sessionId&joinStateFilter=RESERVED          (@0x13a7b20)
	//   GET    /v1/gameSessions?fields=customData1,matchmaking,sessionId  + X-PSN-SESSION-MANAGER-SESSION-IDS (@0x13a7b20)
	//   GET    /v1/gameSessions?fields=member(players),member(players(customData1)) + ids header (@0x13a92f0)
	//   GET    /v1/gameSessions?fields=createdTimestamp + ids header (@0x13ba4d0, after a create)
	//   POST   /v1/gameSessions  {"gameSessions":[{"maxPlayers":..,"member":{"players":[{"accountId":"me",...}]},...}]} (@0x13b0f20)
	//   PATCH  /v1/gameSessions/{id}  {"customData1":...}                                 (@0x13b8830)
	//   POST   /v1/gameSessions/{id}/member/players {"players":[{accountId,platform,pushContexts,customData1,joinState}]}
	//   DELETE /v1/gameSessions/{id}/members/me                                            (@0x13b9f90)
	//   POST   /v1/gameSessions/{id}/sessionMessage {"to":[{accountId,platform}],"payload":"kick"} (@0x13b6540)
	//   POST   /v1/tickets {"rulesetName":..,"playerAttributes":[..]} -> {"ticketId": 36-char UUID} (@0x13a8d50)
	//   DELETE /v1/tickets/{id}                                                            (@0x13aa870)
	// Push (psn:sessionManager:gs:sessionMessage:created, ...): queued per account, fetched by the emulator with
	// GET /kyty/push (long poll). Members for the emulator's session signaling: the same member GET.
	struct Psn {
		J        accounts = J::Obj(); // name -> {accountId, salt, hash}
		std::map<std::string, std::string> tokens; // token -> accountId
		std::map<std::string, std::string> names;  // accountId -> name
		std::map<std::string, J>           sessions; // id -> session
		std::map<std::string, J>           tickets;  // id -> {account, body, t}
		std::map<std::string, std::vector<J>> push;  // accountId -> events
		std::map<std::string, double>      seen;     // accountId -> last request time
		struct PingInfo {                            // (ping1) what the client measured to the relay (its "DSR\x06" hello)
			int    ms = -1, jitter = -1, loss = -1;
			double t  = 0;
		};
		std::map<std::string, PingInfo>    ping;     // accountId -> its RTT to the relay (published in the F3 list)
		struct TcpRtt {                              // (ping-tcp) the system's TCP RTT of its requests: any client version
			double ms = -1, t = 0;
		};
		std::map<std::string, TcpRtt>      tcp_rtt;  // accountId -> smoothed TCP RTT (the F3 list's fallback without a ping hello)
	} psn;
	std::condition_variable push_cv;

	static uint64_t Fnv(const std::string& s, uint64_t h = 1469598103934665603ull) {
		for (unsigned char c: s) { h ^= c; h *= 1099511628211ull; }
		return h;
	}
	static std::string PassHash(const std::string& salt, const std::string& pw) {
		uint64_t h = Fnv(salt + ":" + pw);
		for (int k = 0; k < 20000; k++) h = Fnv(std::to_string(h) + salt + pw, h);
		char b[32];
		std::snprintf(b, sizeof(b), "%016llx", static_cast<unsigned long long>(h));
		return b;
	}
	std::string AccountOf(const std::map<std::string, std::string>& headers) {
		auto it = headers.find("authorization");
		if (it == headers.end()) return {};
		std::string v = it->second;
		if (v.rfind("Bearer ", 0) == 0) v = v.substr(7);
		auto t = psn.tokens.find(v);
		return t == psn.tokens.end() ? std::string() : t->second;
	}
	void SavePsn() {
		store.Save("cuentas_ps5.json", psn.accounts);
	}
	// (11-21) The accounts back from disk when the server starts: they were saved but never read, so after a restart
	// every player had to create the account again ("Crear cuenta") to appear connected.
	void LoadPsn() {
		LoadChat(); // (11-23) the chat messages not delivered yet survive a server restart too
		psn.accounts = store.Load("cuentas_ps5.json", J::Obj());
		niveles      = store.Load("niveles.json", J::Obj()); // (nivel1) the online level's points per account name
		if (niveles.t != J::T::Obj) niveles = J::Obj();
		duelos       = store.Load("duelos.json", J::Obj()); // (duelo2) per account: {v: wins, d: defeats}
		if (duelos.t != J::T::Obj) duelos = J::Obj();
		regalos      = store.Load("regalos.json", J::Obj()); // (regalo1) per account: {hasta, dados[]}
		if (regalos.t != J::T::Obj) regalos = J::Obj();
		jefes        = store.Load("jefes.json", J::Obj()); // (regalo2) per account: {boss flag: when counted}
		if (jefes.t != J::T::Obj) jefes = J::Obj();
		if (psn.accounts.t != J::T::Obj) psn.accounts = J::Obj();
		for (const auto& [name, a]: psn.accounts.o)
			if (const J* id = a.Get("accountId")) psn.names[id->AsStr()] = name;
	}
	J Account(const std::string& path, const J& p, int* status) {
		J          out  = J::Obj();
		const std::string name = p.Get("name") ? p.Get("name")->AsStr() : "";
		const std::string pw   = p.Get("password") ? p.Get("password")->AsStr() : "";
		bool       valid = !name.empty() && name.size() <= 16 && !pw.empty();
		for (char c: name) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) valid = false;
		if (!valid) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("nombre (1-16 letras/numeros/_/-) y contrasena obligatorios")); *status = 400; return out; }
		const J* acc = psn.accounts.Get(name);
		if (path == "/cuenta/cambiar") { // (cuenta-clave) {name, password (the current one), nueva}: the current one checked first
			const std::string nueva = p.Get("nueva") ? p.Get("nueva")->AsStr() : "";
			if (nueva.empty() || nueva.size() > 63) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("la contrasena nueva no es valida (1-63 caracteres)")); *status = 400; return out; }
			if (acc == nullptr || PassHash(acc->Get("salt")->AsStr(), pw) != acc->Get("hash")->AsStr()) {
				Ev("cambio de contrasena FALLIDO: cuenta " + name + (acc == nullptr ? " (no existe)" : " (contrasena actual incorrecta)") + ", IP " + MaskIp(cur_client));
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str("nombre o contrasena actual incorrectos")); *status = 401; return out;
			}
			J a = *acc; // accountId, levels and the rest kept: only salt and hash new
			const std::string salt = Uuid();
			a.Set("salt", J::Str(salt));
			a.Set("hash", J::Str(PassHash(salt, nueva)));
			psn.accounts.Set(name, a);
			SavePsn();
			chat_auth.erase(name); // the old password no longer passes the cached check (chat, invocar)
			Ev("contrasena cambiada: cuenta " + name + ", IP " + MaskIp(cur_client));
			out.Set("ok", J::Bool(true)); out.Set("cambiada", J::Bool(true));
			return out;
		}
		if (path == "/cuenta/registro") {
			if (acc != nullptr) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ese nombre ya existe")); *status = 409; return out; }
			J a = J::Obj();
			const std::string salt = Uuid();
			a.Set("salt", J::Str(salt));
			a.Set("hash", J::Str(PassHash(salt, pw)));
			a.Set("accountId", J::Str(std::to_string((Fnv(name) & 0x0fffffffffffffffull) | 0x1000000000000000ull)));
			psn.accounts.Set(name, a);
			SavePsn();
			acc = psn.accounts.Get(name);
			Ev("cuenta nueva registrada: " + name + ", IP " + MaskIp(cur_client));
		} else if (acc == nullptr || PassHash(acc->Get("salt")->AsStr(), pw) != acc->Get("hash")->AsStr()) {
			Ev("inicio de sesion FALLIDO: cuenta " + name + (acc == nullptr ? " (no existe)" : " (contrasena incorrecta)") + ", IP " + MaskIp(cur_client));
			out.Set("ok", J::Bool(false)); out.Set("error", J::Str("nombre o contrasena incorrectos")); *status = 401; return out;
		}
		const std::string id = acc->Get("accountId")->AsStr(), token = Uuid() + Uuid();
		psn.tokens[token] = id;
		psn.names[id]     = name;
		psn.seen[id]      = Now();
		Ev("inicio de sesion OK: cuenta " + name + ", IP " + MaskIp(cur_client));
		out.Set("ok", J::Bool(true)); out.Set("accountId", J::Str(id)); out.Set("onlineId", J::Str(name)); out.Set("token", J::Str(token));
		return out;
	}
	// (chat1) POST /kyty/chat {"name","password","op":"leer"|"enviar","to","text"}: the launcher's and F2's chat. Every call
	// marks the account connected (the green list), returns its pending messages and who is connected. In memory only.
	std::map<std::string, std::vector<J>> chat;      // account name -> messages not read yet
	std::map<std::string, std::string>    chat_auth; // account name -> password already checked (PassHash is slow)
	// (11-23) The messages not delivered yet saved on disk (chat.json): a restart of the server (every compile) lost them.
	void SaveChat() {
		J all = J::Obj();
		for (const auto& [to, q]: chat) {
			if (q.empty()) continue;
			J a = J::Arr();
			for (const auto& m: q) a.Push(m);
			all.Set(to, a);
		}
		store.Save("chat.json", all);
	}
	void LoadChat() {
		const J all = store.Load("chat.json", J::Obj());
		for (const auto& [to, a]: all.o)
			if (a.t == J::T::Arr)
				for (const auto& m: a.a) chat[to].push_back(m);
	}
	J Chat(const J& p, int* status) {
		J out = J::Obj();
		const std::string name = p.Get("name") ? p.Get("name")->AsStr() : "";
		const std::string pw   = p.Get("password") ? p.Get("password")->AsStr() : "";
		const J*          acc  = name.empty() ? nullptr : psn.accounts.Get(name);
		bool              ok   = acc != nullptr && !pw.empty();
		if (ok) {
			auto it = chat_auth.find(name);
			if (it == chat_auth.end() || it->second != pw) {
				ok = PassHash(acc->Get("salt")->AsStr(), pw) == acc->Get("hash")->AsStr();
				if (ok) chat_auth[name] = pw;
			}
		}
		if (!ok) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("cuenta o contrasena incorrectas")); *status = 401; return out; }
		const std::string id = acc->Get("accountId")->AsStr();
		psn.names[id] = name;
		psn.seen[id]  = Now();
		const std::string op = p.Get("op") ? p.Get("op")->AsStr() : "leer";
		if (op == "enviar") {
			const std::string to   = p.Get("to") ? p.Get("to")->AsStr() : "";
			std::string       text = p.Get("text") ? p.Get("text")->AsStr() : "";
			if (text.size() > 400) text.resize(400);
			if (to.empty() || text.empty() || psn.accounts.Get(to) == nullptr) {
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ese jugador no existe")); *status = 404; return out;
			}
			J m = J::Obj();
			m.Set("de", J::Str(name));
			m.Set("texto", J::Str(text));
			m.Set("t", J::Int(static_cast<long long>(Now())));
			auto& q = chat[to];
			q.push_back(std::move(m));
			if (q.size() > 200) q.erase(q.begin());
			SaveChat();
		}
		J list = J::Arr();
		for (auto& m: chat[name]) list.Push(m);
		if (!chat[name].empty()) {
			chat[name].clear();
			SaveChat();
		}
		J on = J::Arr();
		for (const auto& [aid, t]: psn.seen)
			if (Now() - t < 90 && psn.names.count(aid)) on.Push(J::Str(psn.names[aid]));
		out.Set("ok", J::Bool(true));
		out.Set("mensajes", list);
		out.Set("conectados", on);
		return out;
	}
	// (invocar1) POST /kyty/invocar {"name","password","op","to","id","si"}: the F3 summon list (KYTY_INVOCAR=1 on the
	// clients). Only account names travel: never an IP. In memory only (a server restart drops the pending invitations).
	//   op "lista"     : this player is in the game now; returns who else is ("conectados"), the invitations waiting
	//                    for its answer ("invitaciones" [{id, de, t}]) and the answers to its own ("respuestas"
	//                    [{id, a, si}], delivered once).
	//   op "invitar"   : to -> a new invitation (one at a time per pair: the same id again if already pending).
	//   op "responder" : id + si (true/false): the invitee's answer, sent to the inviter's "respuestas".
	//   op "cancelar"  : id: the inviter withdraws it (the invitee's notice goes away).
	// An invitation stays until it is answered or cancelled ("no se quita hasta que conteste"); it is dropped only if
	// the inviter has left the game for more than 2 minutes (nobody to join).
	struct Invitacion {
		std::string id, de, a;
		double      t     = 0;
		bool        duelo = false; // (duelo1) "Invasion" tab: the inviter enters the acceptor's world as a red phantom
	};
	std::map<std::string, Invitacion>      inv;           // id -> pending invitation
	std::map<std::string, std::vector<J>>  inv_resp;      // inviter name -> answers not delivered yet
	std::map<std::string, double>          inv_seen;      // name -> last "lista" (in the game with F3 on)
	std::map<std::string, std::array<double, 3>> inv_pos; // (invocar7) host accountId -> where its F3 guests appear
	std::map<std::string, std::string> inv_pos_extra; // (invfall1) host accountId -> ";r=..;u=..;b=.." (facing, map uid, zone)
	J                                      niveles = J::Obj(); // (nivel1) name -> points (niveles.json)
	// (regalo1) The gifts for the online points: one each time the account's total crosses a multiple of 50. regalos.json:
	// name -> {"hasta": the points already rewarded (a multiple of 50; the first time: the total then, so old points give
	// nothing), "dados": the unique items given ("W20200", "A100300", "R105", "M1000"), never again even if sold or
	// thrown away}. The player's emulator picks the item (it sees the inventory), gives it on the game thread and then
	// sends op "regalo" ("<key>|<1 unique / 0 consumable>"): only then the 50 points are counted as rewarded.
	J                                      regalos = J::Obj();
	J                                      jefes = J::Obj(); // (regalo2) name -> {boss flag: when its 100 points counted}
	// (duelo2) Duels: name -> {"v": wins, "d": defeats} (duelos.json). A duel is the pair red accountId -> host accountId
	// made when the challenged accepts (inv_duelo); it ends when one of them reports its own death in it (op
	// "duelo_muerte", its emulator): the other one wins.
	J                                      duelos = J::Obj();
	std::map<std::string, std::pair<std::string, double>> inv_duelo; // red accountId -> {host accountId, since}
	std::map<std::string, double>                         inv_duelo_fin; // (duelo4) red accountId -> when one of the two
	                                                                     // left the duel's session without dying
	long long DueloWins(const std::string& n) const {
		const J* d = duelos.Get(n);
		return d && d->Get("v") ? d->Get("v")->AsInt() : 0;
	}
	void DueloSuma(const std::string& n, const char* k) {
		J d = duelos.Get(n) && duelos.Get(n)->t == J::T::Obj ? *duelos.Get(n) : J::Obj();
		d.Set(k, J::Int((d.Get(k) ? d.Get(k)->AsInt() : 0) + 1));
		duelos.Set(n, d);
	}
	J& RegaloDe(const std::string& name) {
		const J* cur = regalos.Get(name);
		if (cur == nullptr || cur->t != J::T::Obj) {
			const J*  pts = niveles.Get(name);
			J         r   = J::Obj();
			r.Set("hasta", J::Int((pts ? pts->AsInt() : 0) / 50 * 50));
			r.Set("dados", J::Arr());
			regalos.Set(name, r);
			store.Save("regalos.json", regalos);
		}
		return const_cast<J&>(*regalos.Get(name));
	}
	// (ronda1) A summon session is a round: from the moment it has 2 JOINED players until one of them leaves (DELETE
	// members/me: back home, death, the host dies or quits), the session is deleted, or a player stops reaching the
	// server for 60 s (crash, cut). The [nivel] points each one makes meanwhile are the round's; at the end the server
	// picks the winner(s) (most points; ties: all of them; nobody scored: no cup) and every player of the round gets
	// the same cup ("copas" in its next /kyty/invocar answer, once).
	struct Ronda {
		std::set<std::string>             quien;  // names
		std::map<std::string, long long>  puntos; // name -> points in this round
		double                            t = 0;
	};
	std::map<std::string, Ronda>             rondas; // session id -> its round
	std::map<std::string, std::vector<J>>    copas;  // name -> cups not delivered yet
	void RondaMiembros(const std::string& sid, J& s) {
		J* pl = Players(s);
		if (pl == nullptr) return;
		std::vector<std::string> in;
		for (const auto& m: pl->a)
			if (m.Get("joinState")->AsStr() == "JOINED") {
				const std::string id = m.Get("accountId")->AsStr();
				in.push_back(psn.names.count(id) ? psn.names[id] : id);
			}
		if (in.size() < 2) return;
		auto& r = rondas[sid];
		if (r.t == 0) {
			r.t = Now();
			Log("[ronda] empieza en la sesion " + sid);
			Ev("ronda empieza (sesion " + sid.substr(0, 8) + ")");
		}
		for (const auto& n: in)
			if (r.quien.insert(n).second) Log("[ronda] " + sid + ": juega " + n);
	}
	void RondaFin(const std::string& sid, const std::string& why) {
		auto it = rondas.find(sid);
		if (it == rondas.end()) return;
		const Ronda r = it->second;
		rondas.erase(it);
		long long best = 0;
		for (const auto& [n, v]: r.puntos) best = std::max(best, v);
		std::string res;
		if (best <= 0) {
			Log("[ronda] " + sid + " acaba (" + why + "): nadie ha puntuado, sin copa");
			Ev("ronda terminada (" + why + "): nadie ha puntuado, sin copa");
			return;
		}
		J winners = J::Arr();
		for (const auto& [n, v]: r.puntos)
			if (v == best) { winners.Push(J::Str(n)); res += (res.empty() ? "" : ", ") + n; }
		J cup = J::Obj();
		cup.Set("ganadores", winners);
		cup.Set("puntos", J::Int(best));
		J all = J::Obj();
		for (const auto& n: r.quien) all.Set(n, J::Int(r.puntos.count(n) ? r.puntos.at(n) : 0));
		cup.Set("todos", all);
		for (const auto& n: r.quien) copas[n].push_back(cup);
		Log("[ronda] " + sid + " acaba (" + why + "): gana " + res + " con " + std::to_string(best) + " puntos");
		{
			std::string todos;
			for (const auto& n: r.quien) todos += (todos.empty() ? "" : ", ") + n + " " + std::to_string(r.puntos.count(n) ? r.puntos.at(n) : 0);
			Ev("ronda terminada (" + why + "): COPA para " + res + " con " + std::to_string(best) + " puntos (+200 almas en su juego); puntos: " + todos);
		}
	}
	// (ranking1) The online level's ranking (niveles.json): the top 5 {puesto, nombre, puntos} and, if "name" is given,
	// that player's {puesto, puntos} (puesto 0: no points yet). Read only.
	J Ranking(const J& p) {
		std::vector<std::pair<long long, std::string>> all;
		for (const auto& [n, v]: niveles.o) all.push_back({v.AsInt(), n});
		std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
		J top = J::Arr();
		for (size_t i = 0; i < all.size() && i < 5; i++) {
			J e = J::Obj();
			e.Set("puesto", J::Int(static_cast<long long>(i + 1)));
			e.Set("nombre", J::Str(all[i].second));
			e.Set("puntos", J::Int(all[i].first));
			top.Push(e);
		}
		J out = J::Obj();
		out.Set("ok", J::Bool(true));
		out.Set("top", top);
		out.Set("jugadores", J::Int(static_cast<long long>(all.size())));
		if (const J* nm = p.Get("name"); nm != nullptr && !nm->AsStr().empty()) {
			J me = J::Obj();
			me.Set("puesto", J::Int(0));
			me.Set("puntos", J::Int(0));
			for (size_t i = 0; i < all.size(); i++)
				if (all[i].second == nm->AsStr()) {
					me.Set("puesto", J::Int(static_cast<long long>(i + 1)));
					me.Set("puntos", J::Int(all[i].first));
				}
			out.Set("yo", me);
		}
		{ // (duelo2) the duels' top 5 by wins (and defeats)
			std::vector<std::pair<long long, std::string>> dl;
			const auto derr = [this](const std::string& n) { const J* d = duelos.Get(n); return d && d->Get("d") ? d->Get("d")->AsInt() : 0; };
			for (const auto& [n, v]: duelos.o) dl.push_back({v.Get("v") ? v.Get("v")->AsInt() : 0, n});
			// (duelo5) by wins, then fewer defeats, then name; players with only defeats too
			std::sort(dl.begin(), dl.end(), [&](const auto& a, const auto& b) {
				if (a.first != b.first) return a.first > b.first;
				const long long da = derr(a.second), db = derr(b.second);
				return da != db ? da < db : a.second < b.second;
			});
			J dt = J::Arr();
			for (size_t i2 = 0; i2 < dl.size() && i2 < 5; i2++) {
				if (dl[i2].first <= 0 && derr(dl[i2].second) <= 0) continue;
				J e = J::Obj();
				e.Set("puesto", J::Int(static_cast<long long>(i2 + 1)));
				e.Set("nombre", J::Str(dl[i2].second));
				e.Set("puntos", J::Int(dl[i2].first));
				const J* dd = duelos.Get(dl[i2].second);
				e.Set("derrotas", J::Int(dd && dd->Get("d") ? dd->Get("d")->AsInt() : 0));
				dt.Push(e);
			}
			out.Set("duelos_top", dt);
		}
		return out;
	}
	void RondaBarrer() {
		std::vector<std::pair<std::string, std::string>> end;
		for (const auto& [sid, r]: rondas) {
			if (psn.sessions.count(sid) == 0) { end.push_back({sid, "sesion desaparecida"}); continue; }
			for (const auto& n: r.quien) {
				const J* acc = psn.accounts.Get(n);
				auto     seen = acc ? psn.seen.find(acc->Get("accountId")->AsStr()) : psn.seen.end();
				if (seen == psn.seen.end() || Now() - seen->second > 60) { end.push_back({sid, n + " sin conexion 60 s"}); break; }
			}
		}
		for (const auto& [sid, why]: end) RondaFin(sid, why);
	}
	// (pvp1) F3 > "Sala PVP": the host against everybody. Ghidra (eboot 01.007.000):
	//  - the session holds 6 players: WorldMan ctor FUN_002edd60 writes param_1[0x166] = 0x6ffffffff (+0xb34 = 6), read
	//    by FUN_002f1750; the summon FUN_003fa0c0 refuses a sign when phantoms >= that - 1: host + 5 phantoms.
	//  - every player's team (chr+0xa8) comes from its chr type (chr+0xa4) by the table 0x24fdf48 (FUN_0032ac20); the
	//    hit / hostility tables 0x2724740 / 0x2724810 (FUN_002fa110 / FUN_002fa090, 14 x 14 bytes by team) are 0 on
	//    the diagonal for every team a player can have: two phantoms of the same type are never enemies. The game's own
	//    SetTeamType (Lua, FUN_002072b0) refuses chr types 3, 4, 10, 11. So no all-against-all without writing the
	//    game's data: the reds (signType 1, the duel's path) fight the host only.
	// A host creates the sala: the server picks the scenario at random among the zones the host can reach (its emulator
	// sends the mask), its emulator takes it there with the game's archstone warp (BossRush::GameWarp), then opens it.
	// Players ask to enter (op "pvp_entrar"): accepted at once while there is room (max 5 reds), each enters the host's
	// world as a red phantom through the duel's invisible red sign. The round: 300 s from the first red. A red's death =
	// a kill for the host; the host's death = a kill for every red still in. It ends on time, when the host falls, when
	// every red is gone, or when the host leaves. Winner(s): most kills (nobody killed anybody: the host, last standing).
	// The prize, for each winner: 200 souls and an item whose quantity doubles with each kill (1, 2, 4, 8, 16 at most)
	// and whose kind rises with the kills (moon grasses 1000..1003). Every player of the sala gets the same result.
	struct SalaPvp {
		std::string                 host;
		int                         zona = 0;
		double                      t_creada = 0, t_abierta = 0, t_inicio = 0, t_ultima = 0;
		bool                        abierta = false, host_muerto = false;
		std::vector<std::string>    rojos;    // names, in order of arrival
		std::set<std::string>       fuera;    // reds dead or gone
		std::map<std::string, int>  bajas;
		std::map<std::string, int>  racha, mejor; // (pvp2) kills in a row without dying, and the best of the round
		std::vector<std::string>    traer;    // red accountIds for the host's emulator (delivered once)
	};
	struct ZonaPvp { int area, sect, spawn; const char* nombre; };
	static constexpr ZonaPvp kZonasPvp[5] = {
	    {2, 0, 999, "Palacio de Boletaria (1-1)"},   {6, 0, 999, "Mina del Colmillo de Piedra (2-1)"}, {4, 0, 999, "Torre de Latria (3-1)"},
	    {3, 1, 999, "Santuario de las Tormentas (4-1)"}, {5, 0, 999, "Valle de la Corrupción (5-1)"}};
	static constexpr int    kPvpMaxRojos = 5;     // 6 players: the host + 5 (session size, see above)
	static constexpr double kPvpDuracion = 300.0; // seconds
	std::map<std::string, SalaPvp> pvp_salas; // host name -> its sala
	std::map<std::string, J>       pvp_res;   // name -> the last result (delivered once)
	SalaPvp* PvpDe(const std::string& name) { // the sala this player is in (host or red still in)
		if (auto it = pvp_salas.find(name); it != pvp_salas.end()) return &it->second;
		for (auto& [h, s]: pvp_salas)
			if (std::find(s.rojos.begin(), s.rojos.end(), name) != s.rojos.end() && s.fuera.count(name) == 0) return &s;
		return nullptr;
	}
	static int PvpCantidad(int racha) { return 1 << std::clamp(racha, 0, 4); } // (pvp2) x2 per kill IN A ROW (best streak), at most 16
	static int PvpObjeto(int bajas) { return 1000 + std::clamp(bajas, 0, 3); }  // Crescent / Half / Late / Full Moon Grass
	static const char* PvpObjetoNombre(int bajas) {
		static const char* n[4] = {"Hierba de la luna creciente", "Hierba de la media luna", "Hierba de la luna decreciente", "Hierba de la luna llena"};
		return n[std::clamp(bajas, 0, 3)];
	}
	void PvpFin(const std::string& host, const std::string& motivo) {
		auto it = pvp_salas.find(host);
		if (it == pvp_salas.end()) return;
		SalaPvp s = it->second;
		pvp_salas.erase(it);
		if (s.t_inicio == 0) { // nobody came: no round
			J r = J::Obj();
			r.Set("zona", J::Str(kZonasPvp[s.zona].nombre)); r.Set("motivo", J::Str(motivo)); r.Set("clasificacion", J::Arr());
			pvp_res[host] = r;
			Log("[pvp] sala de " + host + " cerrada sin ronda (" + motivo + ")");
			return;
		}
		std::vector<std::string> todos {host};
		for (const auto& n: s.rojos) todos.push_back(n);
		int best = 0;
		for (const auto& n: todos) best = std::max(best, s.bajas[n]);
		std::vector<std::pair<int, std::string>> orden;
		for (const auto& n: todos) orden.push_back({-s.bajas[n], n});
		std::stable_sort(orden.begin(), orden.end());
		J clas = J::Arr();
		std::string res;
		for (const auto& [nb, n]: orden) {
			const int  b   = -nb;
			const bool gan = best > 0 ? b == best : (n == host && !s.host_muerto);
			J e = J::Obj();
			e.Set("nombre", J::Str(n)); e.Set("bajas", J::Int(b)); e.Set("ganador", J::Bool(gan)); e.Set("anfitrion", J::Bool(n == host));
			e.Set("almas", J::Int(gan ? 200 : 0));
			e.Set("objeto", J::Int(gan ? PvpObjeto(b) : 0));
			e.Set("objeto_nombre", J::Str(gan ? PvpObjetoNombre(b) : ""));
			e.Set("cantidad", J::Int(gan ? PvpCantidad(s.mejor[n]) : 0));
			e.Set("racha", J::Int(s.mejor[n])); // (pvp2) the client builds the rest of the prize from bajas + racha (ds-pvp.inc kPremios)
			clas.Push(e);
			res += (res.empty() ? "" : ", ") + n + " " + std::to_string(b) + (gan ? " (GANA)" : "");
		}
		J r = J::Obj();
		r.Set("zona", J::Str(kZonasPvp[s.zona].nombre)); r.Set("motivo", J::Str(motivo)); r.Set("clasificacion", clas);
		for (const auto& n: todos) pvp_res[n] = r;
		Log("[pvp] sala de " + host + " termina (" + motivo + "): " + res);
		Ev("sala PVP de " + host + " terminada (" + motivo + "): " + res);
	}
	void PvpBarrer() {
		const double now = Now();
		std::vector<std::pair<std::string, std::string>> fin;
		for (auto& [h, s]: pvp_salas) {
			auto seen = inv_seen.find(h);
			if (seen == inv_seen.end() || now - seen->second > 60) { fin.push_back({h, "el anfitrion se ha ido"}); continue; }
			if (s.t_inicio == 0 && now - s.t_creada > 600) { fin.push_back({h, "nadie ha entrado en 10 minutos"}); continue; }
			if (s.t_inicio != 0 && now - s.t_inicio >= kPvpDuracion) { fin.push_back({h, "se acabo el tiempo"}); continue; }
			for (const auto& n: s.rojos) // a red not seen for 60 s: gone
				if (auto rs = inv_seen.find(n); s.fuera.count(n) == 0 && (rs == inv_seen.end() || now - rs->second > 60)) s.fuera.insert(n), s.t_ultima = now;
			if (s.t_inicio != 0 && s.fuera.size() == s.rojos.size() && now - s.t_ultima > 8) fin.push_back({h, "el anfitrion queda en pie"});
		}
		for (const auto& [h, why]: fin) PvpFin(h, why);
	}
	// The "pvp" object of every /kyty/invocar answer for |name|.
	J PvpEstado(const std::string& name) {
		const double now = Now();
		J out = J::Obj(), salas = J::Arr();
		for (const auto& [h, s]: pvp_salas) {
			if (h == name || !s.abierta || inv_grupo[h] != inv_grupo[name] || !PuedeEntrar(name, h)) continue;
			int dentro = 1;
			for (const auto& n: s.rojos) dentro += s.fuera.count(n) ? 0 : 1;
			J e = J::Obj();
			e.Set("anfitrion", J::Str(h)); e.Set("zona", J::Str(kZonasPvp[s.zona].nombre)); e.Set("jugadores", J::Int(dentro));
			e.Set("max", J::Int(kPvpMaxRojos + 1)); e.Set("en_curso", J::Bool(s.t_inicio != 0));
			salas.Push(e);
		}
		out.Set("salas", salas);
		if (SalaPvp* s = PvpDe(name)) {
			int vivos = s->host_muerto ? 0 : 1;
			for (const auto& n: s->rojos) vivos += s->fuera.count(n) ? 0 : 1;
			J m = J::Obj();
			const ZonaPvp& z = kZonasPvp[s->zona];
			m.Set("anfitrion", J::Str(s->host)); m.Set("soy_anfitrion", J::Bool(s->host == name));
			m.Set("zona", J::Str(z.nombre)); m.Set("area", J::Int(z.area)); m.Set("sect", J::Int(z.sect)); m.Set("spawn", J::Int(z.spawn));
			m.Set("abierta", J::Bool(s->abierta)); m.Set("en_curso", J::Bool(s->t_inicio != 0));
			m.Set("restante", J::Int(s->t_inicio != 0 ? static_cast<long long>(std::max(0.0, kPvpDuracion - (now - s->t_inicio))) : static_cast<long long>(kPvpDuracion)));
			m.Set("vivos", J::Int(vivos)); m.Set("total", J::Int(1 + static_cast<long long>(s->rojos.size()))); m.Set("max", J::Int(kPvpMaxRojos + 1));
			const int b = s->bajas[name];
			m.Set("bajas", J::Int(b)); m.Set("cantidad", J::Int(PvpCantidad(s->mejor[name])));
			m.Set("racha", J::Int(s->racha[name])); m.Set("mejor", J::Int(s->mejor[name])); // (pvp2) m.Set("objeto_nombre", J::Str(PvpObjetoNombre(b)));
			if (s->host == name && !s->traer.empty()) {
				J t = J::Arr();
				for (const auto& a: s->traer) t.Push(J::Str(a));
				m.Set("traer", t);
				s->traer.clear();
			}
			out.Set("mia", m);
		}
		if (auto r = pvp_res.find(name); r != pvp_res.end()) {
			out.Set("resultado", r->second);
			pvp_res.erase(r);
		}
		return out;
	}
	// The pvp ops; true when |op| was one of them (an error in *out / *status).
	bool PvpOp(const std::string& op, const std::string& name, const std::string& to, const std::string& id, J* out, int* status) {
		const double now = Now();
		const auto fail = [&](const char* e, int st) { out->Set("ok", J::Bool(false)); out->Set("error", J::Str(e)); *status = st; return true; };
		if (op == "pvp_crear") { // id: the mask of the zones the host can reach (bit i: kZonasPvp[i])
			if (PvpDe(name) != nullptr) return fail("ya estas en una sala PVP", 409);
			const int mask = std::atoi(id.c_str()) & 31;
			std::vector<int> ok;
			for (int i = 0; i < 5; i++) if (mask & (1 << i)) ok.push_back(i);
			if (ok.empty()) return fail("no puedes ir a ninguna zona todavia", 409);
			static std::mt19937 rng {std::random_device {}()};
			SalaPvp s;
			s.host     = name;
			s.zona     = ok[std::uniform_int_distribution<size_t>(0, ok.size() - 1)(rng)];
			s.t_creada = now;
			pvp_salas[name] = s;
			Log("[pvp] " + name + " crea una sala: escenario al azar " + kZonasPvp[s.zona].nombre);
			Ev("sala PVP: " + name + " crea una sala en " + kZonasPvp[s.zona].nombre);
			return true;
		}
		if (op == "pvp_abrir") { // id "1": the host stands in the zone; "0": the travel failed (the sala closes)
			auto it = pvp_salas.find(name);
			if (it == pvp_salas.end()) return fail("no tienes sala PVP", 404);
			if (id != "1") { PvpFin(name, "el viaje al escenario fallo"); return true; }
			it->second.abierta   = true;
			it->second.t_abierta = now;
			Log("[pvp] sala de " + name + " abierta en " + kZonasPvp[it->second.zona].nombre);
			return true;
		}
		if (op == "pvp_bot_baja") { // (pvp-bots7) the host's bot fell in its running round: a kill for the host (streak too)
			auto it = pvp_salas.find(name);
			if (it == pvp_salas.end() || it->second.t_inicio == 0) {
				if (it != pvp_salas.end() && it->second.abierta) it->second.t_inicio = now; // the bot started the round
				else return true;
			}
			SalaPvp& s = it->second;
			s.bajas[name]++;
			s.racha[name]++;
			s.mejor[name] = std::max(s.mejor[name], s.racha[name]);
			Log("[pvp] " + name + " derrota a su bot: baja (" + std::to_string(s.bajas[name]) + ", racha " + std::to_string(s.racha[name]) + ")");
			return true;
		}
		if (op == "pvp_cerrar") {
			if (pvp_salas.count(name)) PvpFin(name, "el anfitrion cierra la sala");
			return true;
		}
		if (op == "pvp_entrar") { // to (or id): the host
			const std::string to_ = to.empty() ? id : to;
			return PvpEntrar(name, to_, out, status);
		}
		return false;
	}
	bool PvpEntrar(const std::string& name, const std::string& to, J* out, int* status) {
		const double now = Now();
		const auto fail = [&](const char* e, int st) { out->Set("ok", J::Bool(false)); out->Set("error", J::Str(e)); *status = st; return true; };
		{
			auto it = pvp_salas.find(to);
			if (it == pvp_salas.end() || !it->second.abierta) return fail("esa sala ya no existe", 404);
			SalaPvp& s = it->second;
			if (PvpDe(name) != nullptr) return fail("ya estas en una sala PVP", 409);
			if (inv_grupo[to] != inv_grupo[name]) return fail("ese jugador usa otra contrasena de grupo", 409);
			if (!PuedeEntrar(name, to)) { out->Set("ok", J::Bool(false)); out->Set("error", J::Str(NoPuedeEntrar(name, to, true))); *status = 409; return true; }
			if (s.host_muerto) return fail("el anfitrion ha caido: la ronda termina", 409);
			int dentro = 0;
			for (const auto& n: s.rojos) dentro += s.fuera.count(n) ? 0 : 1;
			if (dentro >= kPvpMaxRojos) return fail("la sala esta llena (6/6)", 409);
			const J* ga = psn.accounts.Get(to);
			const J* ra = psn.accounts.Get(name);
			if (ga == nullptr || ra == nullptr) return fail("cuenta desconocida", 404);
			const std::string host_id = ga->Get("accountId")->AsStr(), red_id = ra->Get("accountId")->AsStr();
			if (std::find(s.rojos.begin(), s.rojos.end(), name) == s.rojos.end()) s.rojos.push_back(name);
			s.fuera.erase(name);
			if (s.t_inicio == 0) s.t_inicio = now; // the round starts with the first red
			inv_activa[red_id] = {host_id, now}; // its invisible red sign goes to this host only
			s.traer.push_back(red_id);
			J r = J::Obj(); // the duel's "accepted" answer: the red's emulator does its countdown and puts the red sign down
			r.Set("id", J::Str(Uuid())); r.Set("a", J::Str(to)); r.Set("si", J::Bool(true)); r.Set("invasion", J::Bool(true));
			r.Set("sala_mundo", J::Str(inv_mundo[to])); r.Set("sala_clave", J::Str(inv_sala[to]));
			inv_resp[name].push_back(r);
			Log("[pvp] " + name + " entra en la sala de " + to + " como fantasma rojo (" + std::to_string(dentro + 2) + "/6)");
			Ev("sala PVP: " + name + " entra en la sala de " + to);
			return true;
		}
	}
	// A death reported (op "duelo_muerte") by a player of a running sala: counted here (true), not as a duel.
	bool PvpMuerte(const std::string& name) {
		SalaPvp* s = PvpDe(name);
		if (s == nullptr || s->t_inicio == 0) return false;
		const double now = Now();
		if (s->host == name) {
			s->host_muerto = true;
			for (const auto& n: s->rojos)
				if (s->fuera.count(n) == 0) s->bajas[n]++, s->racha[n]++, s->mejor[n] = std::max(s->mejor[n], s->racha[n]);
			s->racha[name] = 0;
			Log("[pvp] cae el anfitrion " + name + ": una baja para cada rojo en pie");
			PvpFin(name, "el anfitrion ha caido");
		} else {
			s->fuera.insert(name);
			s->bajas[s->host]++;
			s->racha[s->host]++;
			s->mejor[s->host] = std::max(s->mejor[s->host], s->racha[s->host]);
			s->racha[name] = 0;
			s->t_ultima = now;
			Log("[pvp] cae " + name + ": baja para " + s->host + " (" + std::to_string(s->bajas[s->host]) + ")");
		}
		return true;
	}
	bool PvpSale(const std::string& name) { // op "duelo_fin" of a red still in a sala: out, no kill
		SalaPvp* s = PvpDe(name);
		if (s == nullptr || s->host == name) return false;
		s->fuera.insert(name);
		s->t_ultima = Now();
		Log("[pvp] " + name + " sale de la sala de " + s->host + " sin morir");
		return true;
	}
	std::map<std::string, std::string>     inv_sala;      // (invocar6) name -> randomizer sala ("" without it)
	// (rando-visita) name -> its randomizer world "<seed>|<difficulty>|<worlds 0/1>" ("" without it), and whether its
	// game can take another player's world live (randomizer online in mezcla: local/rando-msb.h AdoptaOn). A guest that
	// can enters any host's world with the host's randomizer (or the original world); older clients: the same sala only.
	std::map<std::string, std::string>     inv_mundo;
	std::map<std::string, bool>            inv_adopta;
	bool PuedeEntrar(const std::string& guest, const std::string& host) { return inv_sala[guest] == inv_sala[host] || inv_adopta[guest]; }
	std::string NoPuedeEntrar(const std::string& guest, const std::string& host, bool i_am_guest) {
		if (!inv_sala[host].empty() && inv_sala[guest].empty())
			return i_am_guest ? "ese mundo tiene randomizer: activa el randomizer en tu lanzador (cualquier semilla) para entrar"
			                  : "ese jugador no tiene el randomizer: para entrar en tu mundo debe activarlo en su lanzador (cualquier semilla)";
		return "ese jugador tiene otro randomizer (otra sala)";
	}
	// (grupo2) name -> group password (the game's Network > Password; "todojuegos67", the public one, when off): F3
	// lists and invites only players of the same group (and the same sala).
	std::map<std::string, std::string>     inv_grupo;
	// (invocar6) guests at once per host: maxPlayers - 1. Ghidra: SosSignMan summon (@0x3fa0c0) compares the phantoms with
	// FUN_002f1750 (= *(0x27bf378)+0xb34, the session size) and the game's session asks maxPlayers 6 (POST /v1/gameSessions).
	static constexpr int kInvMaxInvitados = 2; // (invocar9) blue phantoms: SosSignMan::Update (@0x3f8b30) files a blue sign only while blues + pending < 2
	std::map<std::string, std::pair<std::string, double>> inv_activa; // (invocar6) guest accountId -> {host accountId, accepted at}
	static constexpr double kInvEnJuego   = 15.0;          // seconds: "en línea en este momento" (clients poll every 2 s)
	static constexpr double kInvAbandono  = 120.0;
	bool CheckAuth(const std::string& name, const std::string& pw) { // the chat's check (PassHash is slow: cached)
		const J* acc = name.empty() ? nullptr : psn.accounts.Get(name);
		if (acc == nullptr || pw.empty()) return false;
		auto it = chat_auth.find(name);
		if (it != chat_auth.end() && it->second == pw) return true;
		if (PassHash(acc->Get("salt")->AsStr(), pw) != acc->Get("hash")->AsStr()) return false;
		chat_auth[name] = pw;
		return true;
	}
	J Invocar(const J& p, int* status) {
		J                 out  = J::Obj();
		const std::string name = p.Get("name") ? p.Get("name")->AsStr() : "";
		const std::string pw   = p.Get("password") ? p.Get("password")->AsStr() : "";
		if (!CheckAuth(name, pw)) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("cuenta o contrasena incorrectas")); *status = 401; return out; }
		const double now = Now();
		inv_seen[name]   = now;
		inv_sala[name]   = p.Get("sala") ? p.Get("sala")->AsStr() : std::string(); // (invocar6) randomizer world
		inv_mundo[name]  = p.Get("sala_mundo") ? p.Get("sala_mundo")->AsStr() : std::string(); // (rando-visita)
		inv_adopta[name] = p.Get("adopta") != nullptr && p.Get("adopta")->t == J::T::Bool && p.Get("adopta")->b;
		if (const J* g = p.Get("grupo"); g != nullptr && !g->AsStr().empty()) inv_grupo[name] = g->AsStr(); // (grupo2)
		else if (inv_grupo.count(name) == 0) inv_grupo[name] = "todojuegos67";
		if (const J* acc = psn.accounts.Get(name)) {
			const std::string id = acc->Get("accountId")->AsStr();
			psn.names[id] = name;
			psn.seen[id]  = now;
		}
		for (auto it = inv.begin(); it != inv.end();) { // the inviter left long ago: nobody to join
			auto s = inv_seen.find(it->second.de);
			if (s == inv_seen.end() || now - s->second > kInvAbandono) {
				Ev(std::string(it->second.duelo ? "duelo: el desafio de " : "invocacion: la invitacion de ") + it->second.de + " a " + it->second.a + " CADUCA (" + it->second.de + " ya no esta)");
				it = inv.erase(it);
			}
			else ++it;
		}
		const std::string op = p.Get("op") ? p.Get("op")->AsStr() : "lista";
		const std::string to = p.Get("to") ? p.Get("to")->AsStr() : "";
		const std::string id = p.Get("id") ? p.Get("id")->AsStr() : "";
		if (PvpOp(op, name, to, id, &out, status)) { // (pvp1)
			if (out.Get("ok") != nullptr) return out;
		} else if (op == "invitar") {
			if (to.empty() || to == name || psn.accounts.Get(to) == nullptr) {
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ese jugador no existe")); *status = 404; return out;
			}
			auto s = inv_seen.find(to);
			if (s == inv_seen.end() || now - s->second > kInvEnJuego) {
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ese jugador no esta en el juego ahora")); *status = 409; return out;
			}
			// (rando-visita) co-op: |to| enters my world; duel: I enter |to|'s world (the guest may take the host's world).
			if (const bool duelo_v = id == "invasion"; duelo_v ? !PuedeEntrar(name, to) : !PuedeEntrar(to, name)) {
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str(duelo_v ? NoPuedeEntrar(name, to, true) : NoPuedeEntrar(to, name, false))); *status = 409; return out;
			}
			if (inv_grupo[to] != inv_grupo[name]) { // (grupo2)
				out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ese jugador usa otra contrasena de grupo")); *status = 409; return out;
			}
			const bool duelo = id == "invasion"; // (duelo1)
			if (const J* ha = psn.accounts.Get(name); ha != nullptr && !duelo) {
				int n = 0;
				for (const auto& [g, v]: inv_activa) n += (v.first == ha->Get("accountId")->AsStr() && now - v.second < 300) ? 1 : 0;
				if (n >= kInvMaxInvitados) {
					out.Set("ok", J::Bool(false)); out.Set("error", J::Str("ya tienes el maximo de invitados (2)")); *status = 409; return out;
				}
			}
			std::string got;
			for (const auto& [k, v]: inv)
				if (v.de == name && v.a == to && v.duelo == duelo) got = k;
			if (got.empty()) {
				got      = Uuid();
				inv[got] = {got, name, to, now, duelo};
				Log(std::string(duelo ? "[duelo] " : "invocar: ") + name + (duelo ? " desafia a " : " invita a ") + to + " (" + got + ")");
				Ev(duelo ? "duelo: " + name + " desafia a " + to + " (invasion)" : "invocacion: " + name + " invoca a " + to + " (cooperativo)");
			}
			out.Set("id", J::Str(got));
		} else if (op == "puntos") { // (nivel1) "<points>|<enemy>": an enemy this player killed (its emulator, online only)
			const long long pts = std::atoll(id.c_str());
			// (regalo2) A zone boss by its flag ("100|jefe de zona (bandera N)") counts once per account and flag in
			// 24 h: the published clients counted a flag ALREADY set in the save (boss killed long ago) as a new kill on
			// every load (logs 20261202-011758 / 075631: +100 "bandera 4096" with no boss fought), and those points
			// brought gifts. A real second kill of the same boss needs a new game / NG+ (hours). jefes.json:
			// name -> {flag: when}. The points already given stay (nothing taken away).
			bool boss_repeat = false;
			if (const auto fl = id.find("(bandera "); pts == 100 && fl != std::string::npos) {
				const std::string flag = id.substr(fl + 9, id.find(')', fl) == std::string::npos ? std::string::npos : id.find(')', fl) - fl - 9);
				J                 mine = jefes.Get(name) && jefes.Get(name)->t == J::T::Obj ? *jefes.Get(name) : J::Obj();
				const J*          when = mine.Get(flag);
				if (when != nullptr && now - static_cast<double>(when->AsInt()) < 24 * 3600) {
					boss_repeat = true;
					Log("[nivel] " + name + ": jefe de zona bandera " + flag + " repetido (ya contado hace " + std::to_string(static_cast<long long>(now - static_cast<double>(when->AsInt())) / 60) +
					    " min): 0 puntos");
				} else {
					mine.Set(flag, J::Int(static_cast<long long>(now)));
					jefes.Set(name, mine);
					store.Save("jefes.json", jefes);
				}
			}
			if (!boss_repeat && (pts == 1 || pts == 10 || pts == 20 || pts == 100)) {
				const J*        cur = niveles.Get(name);
				const long long now_pts = (cur ? cur->AsInt() : 0) + pts;
				niveles.Set(name, J::Int(now_pts));
				for (auto& [rsid, r]: rondas) // (ronda1) the rounds this player is in
					if (r.quien.count(name) != 0) r.puntos[name] += pts;
				store.Save("niveles.json", niveles);
				Log("nivel: " + name + " +" + std::to_string(pts) + " (" + id.substr(id.find('|') == std::string::npos ? id.size() : id.find('|') + 1) + ") = " + std::to_string(now_pts));
			}
		} else if (op == "regalo") { // (regalo1) "<key>|<1/0>": the gift for the next 50 points is in the player's game
			J&              r       = RegaloDe(name);
			const J*        pts     = niveles.Get(name);
			const long long total   = pts ? pts->AsInt() : 0;
			const long long hasta   = r.Get("hasta") ? r.Get("hasta")->AsInt() : 0;
			const auto      bar     = id.find('|');
			const std::string key   = id.substr(0, bar);
			const bool      unique  = bar != std::string::npos && id.substr(bar + 1, 1) == "1";
			// (regalo3) "<key>|<1/0>|J<flag>": the gift for defeating a zone boss, once per account and flag, apart from
			// the points ("hasta" untouched). regalos.json: name -> {..., "jefes": [the flags already rewarded]}.
			const auto      jb      = id.find("|J");
			const std::string flag  = jb == std::string::npos ? "" : id.substr(jb + 2);
			static const std::set<std::string> kBossFlagsOk = {"4096", "4224", "4360", "4480", "6174", "6272", "6400", "5123", "5251",
			                                                   "5380", "4756", "4895", "4992", "5650", "5770", "5889", "16952"};
			if (jb != std::string::npos) {
				J    jl    = r.Get("jefes") && r.Get("jefes")->t == J::T::Arr ? *r.Get("jefes") : J::Arr();
				bool there = false;
				for (const auto& k: jl.a) there = there || k.AsStr() == flag;
				if (key.empty() || there || kBossFlagsOk.count(flag) == 0) {
					Log("[regalo] " + name + ": " + id + " IGNORADO, jefe ya premiado o bandera desconocida");
					out.Set("regalo", J::Str("repetido"));
				} else {
					out.Set("regalo", J::Str("dado"));
					jl.Push(J::Str(flag));
					r.Set("jefes", jl);
					if (unique) {
						J    dados = r.Get("dados") && r.Get("dados")->t == J::T::Arr ? *r.Get("dados") : J::Arr();
						bool had   = false;
						for (const auto& k: dados.a) had = had || k.AsStr() == key;
						if (!had) dados.Push(J::Str(key));
						r.Set("dados", dados);
					}
					store.Save("regalos.json", regalos);
					Log("[regalo] " + name + ": " + key + (unique ? " (unico)" : "") + " por derrotar al jefe (bandera " + flag + ")");
					Ev("regalo: " + name + " recibe " + key + (unique ? " (unico)" : "") + " por derrotar a un jefe (bandera " + flag + ")");
				}
			} else if (key.empty() || total / 50 * 50 <= hasta) {
				// (regalo2) a repeated / late confirmation: nothing counted twice (the client logs it as ignored)
				Log("[regalo] " + name + ": " + id + " IGNORADO, repetido o sin regalo pendiente (" + std::to_string(total) + " puntos, dados hasta " + std::to_string(hasta) + ")");
				out.Set("regalo", J::Str("repetido"));
			} else {
				out.Set("regalo", J::Str("dado"));
				r.Set("hasta", J::Int(hasta + 50));
				if (unique) {
					J    dados = r.Get("dados") && r.Get("dados")->t == J::T::Arr ? *r.Get("dados") : J::Arr();
					bool there = false;
					for (const auto& k: dados.a) there = there || k.AsStr() == key;
					if (!there) dados.Push(J::Str(key));
					r.Set("dados", dados);
				}
				store.Save("regalos.json", regalos);
				Log("[regalo] " + name + ": " + key + (unique ? " (unico)" : "") + " por los " + std::to_string(hasta + 50) + " puntos");
				Ev("regalo: " + name + " recibe " + key + (unique ? " (unico)" : "") + " por llegar a " + std::to_string(hasta + 50) + " puntos");
			}
		} else if (op == "duelo_muerte" && PvpMuerte(name)) { // (pvp1) a death in a sala PVP
		} else if (op == "duelo_muerte") { // (duelo2) this player died in a duel: the other one wins
			const J* me = psn.accounts.Get(name);
			const std::string acc = me ? me->Get("accountId")->AsStr() : "";
			std::string other;
			for (auto it2 = inv_duelo.begin(); it2 != inv_duelo.end(); ++it2) {
				if (now - it2->second.second > 1800) continue; // (a duel longer than 30 min: not this one)
				// (duelo4) one of them already left: a death within 20 s still counts (the host's death closes the
				// session, so the red may report leaving before the host reports dying); later, no
				if (auto f = inv_duelo_fin.find(it2->first); f != inv_duelo_fin.end() && now - f->second > 20) continue;
				if (it2->first == acc) other = it2->second.first;
				else if (it2->second.first == acc) other = it2->first;
				if (!other.empty()) { inv_duelo.erase(it2); break; }
			}
			if (!other.empty()) {
				for (auto f = inv_duelo_fin.begin(); f != inv_duelo_fin.end();) f = inv_duelo.count(f->first) ? std::next(f) : inv_duelo_fin.erase(f);
				const std::string winner = psn.names.count(other) ? psn.names[other] : other;
				DueloSuma(winner, "v");
				DueloSuma(name, "d");
				store.Save("duelos.json", duelos);
				Log("[duelo] " + name + " muere: gana " + winner + " (" + std::to_string(DueloWins(winner)) + " victorias)");
				Ev("duelo terminado: gana " + winner + ", pierde " + name + " (" + winner + " lleva " + std::to_string(DueloWins(winner)) + " victorias)");
				J cup = J::Obj(); // the result for both, as a round's cup ("duelo": true)
				J w = J::Arr(); w.Push(J::Str(winner));
				cup.Set("ganadores", w); cup.Set("puntos", J::Int(DueloWins(winner))); cup.Set("duelo", J::Bool(true));
				copas[winner].push_back(cup);
				copas[name].push_back(cup);
			} else {
				Log("[duelo] " + name + " muere sin duelo abierto");
			}
		} else if (op == "duelo_fin" && PvpSale(name)) { // (pvp1)
		} else if (op == "duelo_fin") { // (duelo4) this player left the duel's session without dying: no win for anybody
			const J* me = psn.accounts.Get(name);
			const std::string acc = me ? me->Get("accountId")->AsStr() : "";
			for (auto d = inv_duelo.begin(); d != inv_duelo.end();) {
				if (d->first == acc || d->second.first == acc) {
					if (inv_duelo_fin.count(d->first) == 0) {
						inv_duelo_fin[d->first] = now;
						Log("[duelo] " + name + " sale del duelo sin morir: se cierra (sin victoria si nadie muere en 20 s)");
						Ev("duelo: " + name + " sale sin morir (sin ganador si nadie muere en 20 s)");
					} else if (now - inv_duelo_fin[d->first] > 20) {
						inv_duelo_fin.erase(d->first);
						d = inv_duelo.erase(d);
						continue;
					}
				}
				++d;
			}
		} else if (op == "posicion") { // (invocar7) the host's spot "x,y,z" (its emulator, when a guest accepts)
			std::array<double, 3> v {};
			if (const J* acc = psn.accounts.Get(name); acc != nullptr && std::sscanf(id.c_str(), "%lf,%lf,%lf", &v[0], &v[1], &v[2]) == 3) {
				inv_pos[acc->Get("accountId")->AsStr()] = v;
				const size_t sc = id.find(';'); // (invfall1) the rest goes to its guests as it came
				inv_pos_extra[acc->Get("accountId")->AsStr()] = sc != std::string::npos && id.size() - sc < 1200 ? id.substr(sc) : std::string();
				Log("invocar: " + name + " invoca en " + id);
			}
		} else if (op == "responder" || op == "cancelar") {
			auto it = inv.find(id);
			const bool mine = it != inv.end() && (op == "responder" ? it->second.a == name : it->second.de == name);
			if (!mine) { out.Set("ok", J::Bool(false)); out.Set("error", J::Str("esa invitacion ya no existe")); *status = 404; return out; }
			if (op == "responder") {
				const J* si  = p.Get("si");
				const bool yes = si != nullptr && si->t == J::T::Bool && si->b;
				J r = J::Obj();
				r.Set("id", J::Str(id)); r.Set("a", J::Str(name)); r.Set("si", J::Bool(yes));
				const J* ga = psn.accounts.Get(name);
				const J* ha = psn.accounts.Get(it->second.de);
				if (it->second.duelo) r.Set("invasion", J::Bool(true));
				if (yes && it->second.duelo) { // (rando-visita) the challenger enters my world: my randomizer world and sala key
					r.Set("sala_mundo", J::Str(inv_mundo[name]));
					r.Set("sala_clave", J::Str(inv_sala[name]));
				}
				if (yes && it->second.duelo && ga != nullptr && ha != nullptr) { // (duelo1) reversed: the challenger's red sign
					const std::string host = ga->Get("accountId")->AsStr(), red = ha->Get("accountId")->AsStr(); // goes to the acceptor
					inv_activa[red] = {host, now};
					inv_duelo[red]  = {host, now}; // (duelo2)
					inv_duelo_fin.erase(red);      // (duelo4) a new duel of this red: not closed
					out.Set("cuenta_invasor", J::Str(red)); // the acceptor's emulator touches it
					Log("[duelo] " + name + " acepta el duelo de " + it->second.de + ": rojo " + red + " -> mundo de " + host);
				} else if (yes && ga != nullptr && ha != nullptr) { // (invocar6) the pair for the invisible sign
					const std::string g = ga->Get("accountId")->AsStr(), h = ha->Get("accountId")->AsStr();
					inv_activa[g] = {h, now};
					for (auto d = inv_duelo.begin(); d != inv_duelo.end();) // (duelo2) a co-op pair: no duel for them any more
						d = (d->first == g || d->first == h || d->second.first == g || d->second.first == h) ? inv_duelo.erase(d) : std::next(d);
					r.Set("cuenta", J::Str(g));
				}
				auto& q = inv_resp[it->second.de];
				q.push_back(std::move(r));
				if (q.size() > 20) q.erase(q.begin());
				Log("invocar: " + name + (yes ? " acepta" : " rechaza") + " la invitacion de " + it->second.de);
				Ev(std::string(it->second.duelo ? "duelo: " : "invocacion: ") + name + (yes ? " ACEPTA" : " RECHAZA") + (it->second.duelo ? " el desafio de " : " la invitacion de ") + it->second.de +
				   (yes ? (it->second.duelo ? " (" + it->second.de + " invade el mundo de " + name + ")" : " (" + name + " entra en el mundo de " + it->second.de + ")") : std::string()));
			} else {
				Ev(std::string(it->second.duelo ? "duelo: " : "invocacion: ") + name + " cancela" + (it->second.duelo ? " el desafio a " : " la invitacion a ") + it->second.a);
			}
			inv.erase(it);
		}
		J on = J::Arr();
		for (const auto& [n, t]: inv_seen)
			if (n != name && now - t < kInvEnJuego && (PuedeEntrar(n, name) || PuedeEntrar(name, n)) && inv_grupo[n] == inv_grupo[name]) on.Push(J::Str(n)); // (grupo2) (rando-visita)
		J mine_in = J::Arr();
		for (const auto& [k, v]: inv)
			if (v.a == name) {
				J e = J::Obj();
				e.Set("id", J::Str(k)); e.Set("de", J::Str(v.de)); e.Set("t", J::Int(static_cast<long long>(v.t)));
				if (v.duelo) e.Set("invasion", J::Bool(true)); // (duelo1)
				else { // (rando-visita) co-op: I enter the inviter's world
					e.Set("sala_mundo", J::Str(inv_mundo[v.de]));
					e.Set("sala_clave", J::Str(inv_sala[v.de]));
				}
				mine_in.Push(e);
			}
		J answers = J::Arr();
		for (auto& r: inv_resp[name]) answers.Push(r);
		inv_resp[name].clear();
		out.Set("ok", J::Bool(true));
		out.Set("conectados", on);
		out.Set("invitaciones", mine_in);
		out.Set("respuestas", answers);
		if (const J* me_acc = psn.accounts.Get(name)) // (invocar11) a guest accepted: where its host stands
			if (auto ia = inv_activa.find(me_acc->Get("accountId")->AsStr()); ia != inv_activa.end() && Now() - ia->second.second < 300)
				if (auto hp = inv_pos.find(ia->second.first); hp != inv_pos.end()) {
					char b[96];
					std::snprintf(b, sizeof(b), "%.4f,%.4f,%.4f", hp->second[0], hp->second[1], hp->second[2]);
					const auto ex = inv_pos_extra.find(ia->second.first); // (invfall1)
					out.Set("destino", J::Str(std::string(b) + (ex != inv_pos_extra.end() ? ex->second : std::string())));
				}
		RondaBarrer(); // (ronda1) rounds whose session is gone or whose player left the game
		PvpBarrer(); // (pvp1)
		out.Set("pvp", PvpEstado(name));
		if (auto c = copas.find(name); c != copas.end()) { // (ronda1) the cups of the rounds I was in, once
			J arr = J::Arr();
			for (auto& x: c->second) arr.Push(x);
			out.Set("copas", arr);
			copas.erase(c);
		}
		{ // (nivel1) the points: mine and those of the players in the list
			J lv = J::Obj();
			for (const auto& n: on.a)
				if (const J* v = niveles.Get(n.AsStr())) lv.Set(n.AsStr(), J::Int(v->AsInt()));
			out.Set("niveles", lv);
			J dw = J::Obj(); // (duelo2) duel wins
			for (const auto& n: on.a) dw.Set(n.AsStr(), J::Int(DueloWins(n.AsStr())));
			dw.Set(name, J::Int(DueloWins(name)));
			out.Set("duelos", dw);
			const J* mine = niveles.Get(name);
			out.Set("puntos", J::Int(mine ? mine->AsInt() : 0));
		}
		{ // (ping1) each listed player's RTT to the relay (its ping hello) and its accountId (the end-to-end echo); "sesion":
		  // JOINED with me in the same game session. Only players with a recent ping hello (new clients).
			std::string me_id;
			if (const J* me_acc = psn.accounts.Get(name)) me_id = me_acc->Get("accountId")->AsStr();
			std::set<std::string> mates;
			for (auto& [sid, ses]: psn.sessions) {
				J* pl = Server::Players(ses);
				if (pl == nullptr || me_id.empty()) continue;
				bool in = false;
				for (const auto& m: pl->a) in = in || (m.Get("accountId")->AsStr() == me_id && m.Get("joinState")->AsStr() == "JOINED");
				if (!in) continue;
				for (const auto& m: pl->a)
					if (m.Get("joinState")->AsStr() == "JOINED" && m.Get("accountId")->AsStr() != me_id) mates.insert(m.Get("accountId")->AsStr());
			}
			std::set<std::string> who;
			for (const auto& n: on.a) who.insert(n.AsStr());
			for (const auto& id: mates)
				if (auto nm = psn.names.find(id); nm != psn.names.end()) who.insert(nm->second);
			J pg = J::Obj();
			for (const auto& n: who) {
				const J* acc = psn.accounts.Get(n);
				if (acc == nullptr || n == name) continue;
				const std::string id = acc->Get("accountId")->AsStr();
				auto              pi = psn.ping.find(id);
				J                 e  = J::Obj();
				e.Set("id", J::Str(id));
				if (pi != psn.ping.end() && Now() - pi->second.t <= 8) {
					e.Set("ms", J::Int(pi->second.ms));
					e.Set("jitter", J::Int(pi->second.jitter));
					e.Set("perdida", J::Int(pi->second.loss));
				} else if (auto tr = psn.tcp_rtt.find(id); tr != psn.tcp_rtt.end() && tr->second.ms >= 0 && Now() - tr->second.t <= 60) {
					// (ping-tcp) no ping hello (an old client): its RTT to the server as this server's TCP measured it from
					// its requests; the new client shows "my RTT to the server + his" with the coloured bars.
					e.Set("ms", J::Int(static_cast<long long>(std::lround(tr->second.ms))));
					e.Set("jitter", J::Int(-1));
					e.Set("perdida", J::Int(-1));
					e.Set("tcp", J::Bool(true));
				} else {
					continue;
				}
				if (mates.count(id) != 0) e.Set("sesion", J::Bool(true));
				pg.Set(n, e);
			}
			out.Set("ping", pg);
		}
		{ // (regalo1) the gifts still owed and the unique ones already given
			const J&        r     = RegaloDe(name);
			const J*        pts   = niveles.Get(name);
			const long long owed  = ((pts ? pts->AsInt() : 0) / 50 * 50 - (r.Get("hasta") ? r.Get("hasta")->AsInt() : 0)) / 50;
			J               g     = J::Obj();
			g.Set("pendientes", J::Int(owed > 0 ? owed : 0));
			g.Set("dados", r.Get("dados") ? *r.Get("dados") : J::Arr());
			g.Set("hasta", J::Int(r.Get("hasta") ? r.Get("hasta")->AsInt() : 0)); // (regalo2) the points already rewarded
			g.Set("jefes", r.Get("jefes") && r.Get("jefes")->t == J::T::Arr ? *r.Get("jefes") : J::Arr()); // (regalo3)
			out.Set("regalos", g);
		}
		return out;
	}
	void Push(const std::string& to,const std::string& service, const std::string& type, const J& data, const std::string& from) {
		J e = J::Obj();
		e.Set("npServiceName", J::Str(service)); e.Set("dataType", J::Str(type)); e.Set("data", J::Str(Dump(data)));
		e.Set("from", J::Str(from)); e.Set("fromOnlineId", J::Str(psn.names.count(from) ? psn.names[from] : ""));
		auto& q = psn.push[to];
		q.push_back(e);
		if (q.size() > 200) q.erase(q.begin());
		push_cv.notify_all();
	}
	J Player(const J& in, const std::string& me, const char* default_state) {
		J pl = J::Obj();
		std::string id = in.Get("accountId") ? in.Get("accountId")->AsStr() : me;
		if (id == "me" || id.empty()) id = me;
		pl.Set("accountId", J::Str(id));
		pl.Set("platform", J::Str(in.Get("platform") ? in.Get("platform")->AsStr() : "PS5"));
		pl.Set("onlineId", J::Str(psn.names.count(id) ? psn.names[id] : ""));
		pl.Set("joinState", J::Str(in.Get("joinState") ? in.Get("joinState")->AsStr() : default_state));
		// (invocar3) the member polls (@0x13b4f80 "fields=member(players)&joinStateFilter=JOINED", @0x13b93b0
		// "fields=representative,member(players)") read accountId, onlineId AND joinTimestamp of each player as strings
		// (strtoull/strtoll): a missing one is the null value of 0x668af0 -> a null string read (crash of the host).
		pl.Set("joinTimestamp", J::Str(std::to_string(static_cast<long long>(Now() * 1000))));
		if (const J* cd = in.Get("customData1")) pl.Set("customData1", *cd);
		if (const J* pc = in.Get("pushContexts")) pl.Set("pushContexts", *pc);
		pl.Set("t", J::Num(Now()));
		return pl;
	}
	static J* Players(J& s) {
		for (auto& kv: s.o) if (kv.first == "member") for (auto& m: kv.second.o) if (m.first == "players") return &m.second;
		return nullptr;
	}
	J View(J s, const std::string& query = std::string()) { // a session as the game reads it (any fields asked: all are given)
		J out = J::Obj();
		for (const char* k: {"sessionId", "createdTimestamp", "maxPlayers", "customData1", "matchmaking", "representative", "member", "joinDisabled"})
			if (const J* v = s.Get(k)) out.Set(k, *v);
		// (invocar3) "joinStateFilter=JOINED" (@0x13b4f80, the host's poll of who is in): only those players, as PSN does.
		// Before, a RESERVED player (invited by touching a sign, not in yet) was listed as already in.
		const auto f = query.find("joinStateFilter=");
		if (f != std::string::npos) {
			const std::string want = query.substr(f + 16, query.find('&', f) == std::string::npos ? std::string::npos : query.find('&', f) - f - 16);
			if (J* pl = Players(out)) {
				auto& v = pl->a;
				v.erase(std::remove_if(v.begin(), v.end(), [&](const J& m) { return m.Get("joinState")->AsStr() != want; }), v.end());
			}
		}
		return out;
	}
	static std::vector<std::string> SplitIds(std::string v) {
		std::vector<std::string> ids;
		size_t at = 0;
		while (at <= v.size()) {
			const size_t e = std::min(v.find(',', at), v.size());
			std::string id = v.substr(at, e - at);
			while (!id.empty() && id.front() == ' ') id.erase(id.begin());
			while (!id.empty() && id.back() == ' ') id.pop_back();
			if (!id.empty()) ids.push_back(id);
			at = e + 1;
		}
		return ids;
	}
	void TryMatch(const std::string& new_ticket) { // tickets of the same ruleset: both reserved into one new session
		J&                tk  = psn.tickets[new_ticket];
		const std::string rs  = tk.Get("ruleset")->AsStr();
		const std::string acc = tk.Get("account")->AsStr();
		for (auto& [id, other]: psn.tickets) {
			if (id == new_ticket || other.Get("ruleset")->AsStr() != rs || other.Get("account")->AsStr() == acc) continue;
			const std::string host = other.Get("account")->AsStr(), sid = Uuid();
			J s = J::Obj();
			s.Set("sessionId", J::Str(sid));
			s.Set("createdTimestamp", J::Str(std::to_string(static_cast<long long>(Now() * 1000))));
			s.Set("maxPlayers", J::Int(4));
			J mm = J::Obj(); mm.Set("ticketIds", J::Arr()); s.Set("matchmaking", mm);
			J rep = J::Obj(); rep.Set("accountId", J::Str(host)); rep.Set("platform", J::Str("PS5")); s.Set("representative", rep);
			J players = J::Arr();
			for (const std::string& a: {host, acc}) { J in = J::Obj(); in.Set("accountId", J::Str(a)); players.Push(Player(in, a, "RESERVED")); }
			J member = J::Obj(); member.Set("players", players); s.Set("member", member);
			psn.sessions[sid] = s;
			Log("matchmaking: tickets " + id + " + " + new_ticket + " (" + rs + ") -> sesion " + sid);
			psn.tickets.erase(id);
			psn.tickets.erase(new_ticket);
			return;
		}
	}
	// Routes of the PSN-like WebAPI and the emulator helpers; *status: the HTTP status. known: a route matched.
	J WebApi(const std::string& method, const std::string& full_path, const std::map<std::string, std::string>& headers, const J& p, int* status, bool* known) {
		*known = true;
		*status = 200;
		const std::string me   = AccountOf(headers);
		if (!me.empty()) psn.seen[me] = Now();
		const auto        q    = full_path.find('?');
		const std::string path = full_path.substr(0, q);
		const std::string query = q == std::string::npos ? "" : full_path.substr(q + 1);
		const auto ids_header = [&]() {
			auto it = headers.find("x-psn-session-manager-session-ids");
			return it == headers.end() ? std::vector<std::string>() : SplitIds(it->second);
		};
		if (path == "/v1/users/me/gameSessions" && method == "GET") {
			const bool reserved_only = query.find("joinStateFilter=RESERVED") != std::string::npos;
			J list = J::Arr();
			for (auto& [id, s]: psn.sessions)
				if (J* pl = Players(s))
					for (const auto& m: pl->a)
						if (m.Get("accountId")->AsStr() == me && (!reserved_only || m.Get("joinState")->AsStr() == "RESERVED")) {
							J e = J::Obj(); e.Set("sessionId", J::Str(id)); list.Push(e);
							break;
						}
			J out = J::Obj(); out.Set("gameSessions", list); return out;
		}
		if (path == "/v1/gameSessions" && method == "GET") {
			J list = J::Arr();
			for (const auto& id: ids_header())
				if (auto it = psn.sessions.find(id); it != psn.sessions.end()) list.Push(View(it->second, query));
			J out = J::Obj(); out.Set("gameSessions", list); return out;
		}
		if (path == "/v1/gameSessions" && method == "POST") {
			J list = J::Arr();
			const J* in = p.Get("gameSessions");
			const size_t n = (in && in->t == J::T::Arr && !in->a.empty()) ? in->a.size() : 1;
			for (size_t k = 0; k < n; k++) {
				const J     req = (in && in->t == J::T::Arr && k < in->a.size()) ? in->a[k] : J::Obj();
				const std::string sid = Uuid();
				J s = J::Obj();
				s.Set("sessionId", J::Str(sid));
				s.Set("createdTimestamp", J::Str(std::to_string(static_cast<long long>(Now() * 1000))));
				s.Set("maxPlayers", J::Int(req.Get("maxPlayers") ? req.Get("maxPlayers")->AsInt(4) : 4));
				s.Set("joinDisabled", J::Bool(req.Get("joinDisabled") && req.Get("joinDisabled")->t == J::T::Bool && req.Get("joinDisabled")->b));
				if (const J* cd = req.Get("customData1")) s.Set("customData1", *cd);
				J rep = J::Obj(); rep.Set("accountId", J::Str(me)); rep.Set("platform", J::Str("PS5")); s.Set("representative", rep);
				J players = J::Arr();
				const J* mem = req.Get("member");
				const J* pls = mem ? mem->Get("players") : nullptr;
				if (pls && pls->t == J::T::Arr) for (const auto& pl: pls->a) players.Push(Player(pl, me, "JOINED"));
				if (players.a.empty()) players.Push(Player(J::Obj(), me, "JOINED"));
				J member = J::Obj(); member.Set("players", players); s.Set("member", member);
				psn.sessions[sid] = s;
				J e = J::Obj(); e.Set("sessionId", J::Str(sid)); list.Push(e);
				Log("sesion creada " + sid + " por " + me);
				Ev("sesion de juego creada " + sid.substr(0, 8) + " por " + Nombre(me));
			}
			J out = J::Obj(); out.Set("gameSessions", list); return out;
		}
		if (path == "/v1/tickets" && method == "POST") {
			const std::string tid = Uuid();
			J t = J::Obj();
			t.Set("account", J::Str(me)); t.Set("ruleset", J::Str(p.Get("rulesetName") ? p.Get("rulesetName")->AsStr() : "")); t.Set("body", p); t.Set("t", J::Num(Now()));
			psn.tickets[tid] = t;
			Log("ticket " + tid + " de " + me + ": " + Dump(p).substr(0, 300));
			TryMatch(tid);
			J out = J::Obj(); out.Set("ticketId", J::Str(tid)); return out;
		}
		if (path.rfind("/v1/tickets/", 0) == 0) {
			const std::string tid = path.substr(12);
			if (method == "DELETE") { psn.tickets.erase(tid); *status = 200; return J::Obj(); }
			auto it = psn.tickets.find(tid);
			if (it == psn.tickets.end()) { *status = 404; return J::Obj(); }
			J out = J::Obj(); out.Set("ticketId", J::Str(tid)); out.Set("status", J::Str("SEARCHING")); return out;
		}
		if (path.rfind("/v1/gameSessions/", 0) == 0) {
			std::string rest = path.substr(17);
			const auto  sl   = rest.find('/');
			const std::string sid = rest.substr(0, sl), sub = sl == std::string::npos ? "" : rest.substr(sl);
			auto it = psn.sessions.find(sid);
			if (it == psn.sessions.end()) { *status = 404; J e = J::Obj(); e.Set("error", J::Str("sesion no encontrada")); return e; }
			J& s = it->second;
			if (sub.empty() && method == "PATCH") {
				for (const auto& kv: p.o) s.Set(kv.first, kv.second);
				*status = 200;
				return J::Obj();
			}
			if (sub.empty() && method == "GET") return View(s, query);
			if (sub.empty() && method == "DELETE") { Ev("fin de sesion de juego " + sid.substr(0, 8) + " (la cierra " + Nombre(me) + ")"); RondaFin(sid, "sesion cerrada"); psn.sessions.erase(it); *status = 200; return J::Obj(); }
			if (sub == "/member/players" && method == "POST") {
				J* pl = Players(s);
				const J* in = p.Get("players");
				J added = J::Arr();
				if (pl && in && in->t == J::T::Arr)
					for (const auto& one: in->a) {
						J np = Player(one, me, "JOINED");
						const std::string id = np.Get("accountId")->AsStr();
						bool replaced = false;
						for (auto& m: pl->a) if (m.Get("accountId")->AsStr() == id) { m = np; replaced = true; }
						if (!replaced) pl->Push(np);
						J a = J::Obj(); a.Set("accountId", J::Str(id)); added.Push(a);
						Log("sesion " + sid + ": jugador " + id + " " + np.Get("joinState")->AsStr());
						if (!replaced) Ev("entra en el mundo: " + Nombre(id) + " se une a la sesion " + sid.substr(0, 8) + " (" + std::to_string(pl->a.size()) + " jugadores)");
					}
				RondaMiembros(sid, s); // (ronda1)
				J out = J::Obj(); out.Set("players", added); return out;
			}
			if ((sub == "/members/me" || sub == "/member/players/me") && method == "DELETE") {
				if (J* pl = Players(s)) {
					auto& v = pl->a;
					v.erase(std::remove_if(v.begin(), v.end(), [&](const J& m) { return m.Get("accountId")->AsStr() == me; }), v.end());
					Ev("sale del mundo: " + Nombre(me) + " deja la sesion " + sid.substr(0, 8) + (v.empty() ? " (sesion terminada)" : ""));
					RondaFin(sid, "se va " + (psn.names.count(me) ? psn.names[me] : me)); // (ronda1) one of them leaves: the round ends
					if (v.empty()) psn.sessions.erase(it);
				}
				*status = 200;
				return J::Obj();
			}
			if (sub == "/sessionMessage" && method == "POST") {
				const J* to = p.Get("to");
				J data = J::Obj();
				data.Set("gameSessionId", J::Str(sid));
				if (const J* pl = p.Get("payload")) data.Set("payload", *pl);
				J from = J::Obj(); from.Set("accountId", J::Str(me)); from.Set("platform", J::Str("PS5")); data.Set("from", from);
				if (to && to->t == J::T::Arr)
					for (const auto& t: to->a)
						if (const J* a = t.Get("accountId")) Push(a->AsStr(), "sessionManager", "psn:sessionManager:gs:sessionMessage:created", data, me);
				*status = 200;
				return J::Obj();
			}
		}
		*known = false;
		*status = 200;
		return J::Obj();
	}

	std::string Nombre(const std::string& id) { return psn.names.count(id) ? psn.names[id] : id; }
	// (servlog1) Every ~5 s from the event log's thread: who is in the game (F3 list polled in the last 15 s) and who
	// dropped (no request in 90 s: disconnected or session expired). Logs only changes.
	void EvBarrido() {
		std::lock_guard   lock(store.m);
		const double      now = Now();
		std::set<std::string> en, con;
		for (const auto& [n, t]: inv_seen) if (now - t < kInvEnJuego) en.insert(n);
		for (const auto& [id, t]: psn.seen) if (now - t < 90) con.insert(Nombre(id));
		for (const auto& n: en)
			if (!ev_en_juego.count(n)) Ev("entra en el juego: " + n + " (grupo " + GrupoTxt(inv_grupo[n]) + (inv_sala[n].empty() ? "" : ", sala randomizer") + ")");
		for (const auto& n: ev_en_juego)
			if (!en.count(n)) Ev("sale del juego: " + n + " (sin noticias en 15 s)");
		if (en != ev_en_juego) {
			std::string l;
			for (const auto& n: en) l += (l.empty() ? "" : ", ") + n;
			Ev("en el juego ahora: " + std::to_string(en.size()) + (en.empty() ? "" : " (" + l + ")"));
		}
		for (const auto& n: ev_conectados)
			if (!con.count(n)) Ev("desconexion / sesion caducada: " + n + " (sin peticiones en 90 s)");
		ev_en_juego   = std::move(en);
		ev_conectados = std::move(con);
	}
	std::string EvResumen() {
		std::lock_guard lock(store.m);
		std::set<std::string> con;
		for (const auto& [id, t]: psn.seen) if (Now() - t < 90) con.insert(Nombre(id));
		for (const auto& [n, t]: inv_seen) if (Now() - t < kInvEnJuego) con.insert(n);
		std::string l;
		for (const auto& n: con) l += (l.empty() ? "" : ", ") + n;
		return "resumen: conectados ahora: " + std::to_string(con.size()) + (con.empty() ? "" : " (" + l + ")") + "; sesiones de juego: " + std::to_string(psn.sessions.size()) +
		       "; peticiones atendidas: " + std::to_string(requests.load());
	}
	void Log(const std::string& line) {
		std::lock_guard lock(log_m);
		std::ofstream   out(log_path, std::ios::binary | std::ios::app);
		out << line << "\n";
	}

	// (telemetria1) POST /kyty/telemetria: a player's anonymous performance summary (ds-telemetria.cpp), one JSON file per
	// session in <data>\telemetria\AAAAMMDD-HHMMSS-<id>.json. At most 64 KB per request and 3000 files / 64 MB per day
	// (nobody fills the disk); only a JSON object is kept (re-written by Dump: nothing but JSON); never the caller's IP,
	// and the body never goes to peticiones.log (only its size). The HTTP status: 200 kept, 400 not JSON, 413 too big,
	// 429 the day is full, 500 could not write.
	std::mutex  tele_m;
	std::string tele_day;
	long long   tele_day_files = 0, tele_day_bytes = 0;
	int Telemetria(const std::string& method, const std::string& body) {
		constexpr size_t    kMaxBody   = 64u * 1024u;
		constexpr long long kDayFiles  = 3000;
		constexpr long long kDayBytes  = 64LL * 1024 * 1024;
		char when[32], day[16], stamp[24];
		const std::time_t now = std::time(nullptr);
		const std::tm     lt  = *std::localtime(&now);
		std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", &lt);
		std::strftime(day, sizeof(day), "%Y%m%d", &lt);
		std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &lt);
		if (method != "POST" || body.empty() || body.size() > kMaxBody) {
			Log(std::string(when) + " telemetria rechazada: " + std::to_string(body.size()) + " bytes (" + method + "; maximo 65536)");
			return body.size() > kMaxBody ? 413 : 400;
		}
		J p;
		if (!Parse(body, &p) || p.t != J::T::Obj) {
			Log(std::string(when) + " telemetria rechazada: no es un objeto JSON (" + std::to_string(body.size()) + " bytes)");
			return 400;
		}
		// (telemetria2) The summary's format: v1 (one set of figures) and v2 (also by phase, zone and multiplayer). Another
		// version is refused (400: the client drops it, no retries).
		const long long version = p.Get("v") != nullptr ? p.Get("v")->AsInt(0) : 0;
		if (version != 1 && version != 2) {
			Log(std::string(when) + " telemetria rechazada: version del formato " + std::to_string(version) + " (se aceptan 1 y 2)");
			return 400;
		}
		for (const char* k: {"ip", "IP", "client", "cliente"}) // (never an address in the file, even if a client sent one)
			p.o.erase(std::remove_if(p.o.begin(), p.o.end(), [k](const auto& kv) { return kv.first == k; }), p.o.end());
		std::string id = p.Get("id") ? p.Get("id")->AsStr() : std::string();
		id.erase(std::remove_if(id.begin(), id.end(), [](char c) { return !std::isalnum(static_cast<unsigned char>(c)); }), id.end());
		if (id.size() > 32) id.resize(32);
		if (id.empty()) id = "anonimo";
		const std::string text = Dump(p);
		std::lock_guard lock(tele_m);
		const std::filesystem::path folder = store.dir / "telemetria";
		std::error_code ec;
		std::filesystem::create_directories(folder, ec);
		if (tele_day != day) { // the day's count from the folder (a restart of the server keeps the limit)
			tele_day = day;
			tele_day_files = tele_day_bytes = 0;
			for (std::filesystem::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
				if (it->path().filename().string().rfind(day, 0) == 0) {
					tele_day_files++;
					tele_day_bytes += static_cast<long long>(it->file_size(ec));
				}
		}
		if (tele_day_files >= kDayFiles || tele_day_bytes + static_cast<long long>(text.size()) > kDayBytes) {
			Log(std::string(when) + " telemetria rechazada: limite del dia (" + std::to_string(tele_day_files) + " ficheros, " + std::to_string(tele_day_bytes) + " bytes)");
			return 429;
		}
		std::filesystem::path file = folder / (std::string(stamp) + "-" + id + ".json");
		for (int n = 2; std::filesystem::exists(file, ec) && n < 100; n++) file = folder / (std::string(stamp) + "-" + id + "-" + std::to_string(n) + ".json");
		const std::filesystem::path tmp = std::filesystem::path(file).concat(".tmp");
		{
			std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
			out << text << "\n";
			if (!out) {
				Log(std::string(when) + " telemetria: no se pudo escribir en la carpeta telemetria");
				return 500;
			}
		}
		std::filesystem::rename(tmp, file, ec);
		if (ec) { std::filesystem::remove(tmp, ec); Log(std::string(when) + " telemetria: no se pudo escribir en la carpeta telemetria"); return 500; }
		tele_day_files++;
		tele_day_bytes += static_cast<long long>(text.size());
		Log(std::string(when) + " telemetria guardada (v" + std::to_string(version) + ") " + std::to_string(text.size()) + " bytes");
		return 200;
	}

	// One HTTP request (body JSON) -> the response body.
	std::string Handle(const std::string& method, const std::string& path, const std::string& host, const std::string& client,
	                   const std::string& body) {
		requests++;
		J p;
		if (!Parse(body, &p) || p.t != J::T::Obj) p = J::Obj();
		std::string cmd = p.Get("cmd") ? p.Get("cmd")->AsStr() : "";
		if (cmd.empty() && path.find("/dsmaster/ss") != std::string::npos) cmd = "getServerState";
		bool known = false;
		J    data;
		try {
			data = Command(cmd, p, host, &known);
		} catch (const std::exception& e) {
			Ev(std::string("ERROR del servidor en ") + (cmd.empty() ? path : cmd) + ": " + e.what());
			data = J::Obj();
		} catch (...) {
			Ev("ERROR del servidor en " + (cmd.empty() ? path : cmd) + " (excepcion desconocida)");
			data = J::Obj();
		}
		char when[32];
		const std::time_t now = std::time(nullptr);
		std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
		Log(std::string(when) + " " + client + " " + method + " " + path + " cmd=" + (cmd.empty() ? "-" : cmd) +
		    (known ? "" : " (desconocido: respuesta vacia)") + " bytes=" + std::to_string(body.size()) + (cmd.find("BloodMessage") != std::string::npos || cmd.find("SummonSign") != std::string::npos || cmd == "getReplayList" || cmd == "addReplayData" ? " block=" + std::to_string(Block(p)) : std::string()));
		J env = J::Obj();
		env.Set("ServerState", J::Int(0));
		env.Set("data", data);
		return Dump(env);
	}
};

// ---- HTTP over sockets --------------------------------------------------------------------------------------------
#if defined(_WIN32)
using sock_t = SOCKET;
inline void CloseSock(sock_t s) { closesocket(s); }
constexpr sock_t kBadSock = INVALID_SOCKET;
#else
using sock_t = int;
inline void CloseSock(sock_t s) { close(s); }
constexpr sock_t kBadSock = -1;
#endif

// (ping-tcp) The caller's round trip as the system's TCP measured it on this connection (the handshake and the request):
// ms, -1 unknown. Windows 10 1703+: SIO_TCP_INFO -> TCP_INFO_v0.RttUs; Linux: TCP_INFO tcpi_rtt. Same PC: ~0.
inline double TcpRttMs(sock_t c) {
#if defined(_WIN32)
#if defined(SIO_TCP_INFO)
	DWORD       ver  = 0, got = 0;
	TCP_INFO_v0 info {};
	if (WSAIoctl(c, SIO_TCP_INFO, &ver, sizeof(ver), &info, sizeof(info), &got, nullptr, nullptr) == 0 && got >= sizeof(info)) return info.RttUs / 1000.0;
#endif
	(void)c;
	return -1;
#else
	tcp_info  info {};
	socklen_t len = sizeof(info);
	if (getsockopt(c, IPPROTO_TCP, TCP_INFO, &info, &len) == 0 && len > 0) return info.tcpi_rtt / 1000.0;
	return -1;
#endif
}
inline void ServeClient(Server* srv, sock_t c, std::string client) {
#if defined(_WIN32)
	DWORD tmo = 30000;
#else
	timeval tmo {30, 0};
#endif
	setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tmo), sizeof(tmo));
	setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&tmo), sizeof(tmo));
	std::string raw;
	char        buf[16384];
	size_t      header_end = std::string::npos;
	size_t      need       = 0;
	for (;;) {
		const int n = static_cast<int>(recv(c, buf, sizeof(buf), 0));
		if (n <= 0) break;
		raw.append(buf, static_cast<size_t>(n));
		if (raw.size() > 64u * 1024u * 1024u) break;
		if (header_end == std::string::npos) {
			header_end = raw.find("\r\n\r\n");
			if (header_end != std::string::npos) {
				std::string low = raw.substr(0, header_end);
				for (auto& ch: low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				const auto cl = low.find("\ncontent-length:");
				need          = header_end + 4 + (cl != std::string::npos ? static_cast<size_t>(std::strtoull(low.c_str() + cl + 16, nullptr, 10)) : 0);
			}
		}
		if (header_end != std::string::npos && raw.size() >= need) break;
	}
	const double rtt_ms = header_end != std::string::npos ? TcpRttMs(c) : -1; // (ping-tcp) taken before the answer (a long poll waits)
	if (header_end != std::string::npos) {
		const std::string head = raw.substr(0, header_end);
		const auto        sp1  = head.find(' ');
		const auto        sp2  = head.find(' ', sp1 + 1);
		const std::string method = head.substr(0, sp1);
		const std::string path   = (sp1 != std::string::npos && sp2 != std::string::npos) ? head.substr(sp1 + 1, sp2 - sp1 - 1) : "/";
		std::map<std::string, std::string> headers;
		for (size_t at = head.find("\r\n"); at != std::string::npos && at < head.size();) {
			const size_t e    = head.find("\r\n", at + 2);
			const std::string line = head.substr(at + 2, (e == std::string::npos ? head.size() : e) - at - 2);
			const auto colon = line.find(':');
			if (colon != std::string::npos) {
				std::string k = line.substr(0, colon), v = line.substr(colon + 1);
				for (auto& ch: k) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				while (!v.empty() && v.front() == ' ') v.erase(v.begin());
				headers[k] = v;
			}
			at = e;
		}
		std::string host = headers.count("host") ? headers["host"] : "127.0.0.1:" + std::to_string(srv->port);
		const std::string body = raw.size() > header_end + 4 ? raw.substr(header_end + 4) : std::string();
		int         status = 200;
		std::string out;
		const std::string bare = path.substr(0, path.find('?'));
		if (bare == "/kyty/telemetria") { // (telemetria1) its own path: no store lock, never its body in peticiones.log
			status = srv->Telemetria(method, body);
			srv->requests++;
			J res = J::Obj();
			res.Set("ok", J::Bool(status == 200));
			out = Dump(res);
		} else if (bare.rfind("/cuenta/", 0) == 0 || bare.rfind("/v1/", 0) == 0 || bare == "/kyty/push" || bare == "/kyty/estado" || bare == "/kyty/miembros" || bare == "/kyty/chat" || bare == "/kyty/invocar" || bare == "/kyty/ranking") {
			J p;
			if (!Parse(body, &p) || p.t != J::T::Obj) p = J::Obj();
			J    res;
			bool known = true;
			{
				std::unique_lock lock(srv->store.m);
				if (bare.rfind("/cuenta/", 0) == 0) {
					srv->cur_client = client;
					res = srv->Account(bare, p, &status);
				} else if (bare == "/kyty/push") { // long poll: the push events of the caller (the emulator's thread)
					const std::string me = srv->AccountOf(headers);
					if (!me.empty()) srv->psn.seen[me] = Now();
					int espera = 20;
					if (const auto q = path.find("espera="); q != std::string::npos) espera = std::clamp(std::atoi(path.c_str() + q + 7), 0, 20);
					srv->push_cv.wait_for(lock, std::chrono::seconds(espera), [&] { return me.empty() || !srv->psn.push[me].empty(); });
					J list = J::Arr();
					if (!me.empty()) {
						for (auto& e: srv->psn.push[me]) list.Push(e);
						srv->psn.push[me].clear();
					}
					res = J::Obj();
					res.Set("events", list);
				} else if (bare == "/kyty/chat") { // (chat1)
					res = srv->Chat(p, &status);
				} else if (bare == "/kyty/ranking") { // (ranking1) read only, no account: the launcher's ranking
					res = srv->Ranking(p);
				} else if (bare == "/kyty/invocar") { // (invocar1)
					res = srv->Invocar(p, &status);
				} else if (bare == "/kyty/miembros") { // the players of a session, flat (the emulator's session signaling)
					const auto q = path.find("sesion=");
					const std::string sid = q == std::string::npos ? "" : path.substr(q + 7, 36);
					J list = J::Arr();
					if (auto it = srv->psn.sessions.find(sid); it != srv->psn.sessions.end())
						if (J* pl = Server::Players(it->second))
							for (const auto& m: pl->a) {
								J e = J::Obj();
								e.Set("accountId", J::Str(m.Get("accountId")->AsStr()));
								e.Set("joinState", J::Str(m.Get("joinState")->AsStr()));
								list.Push(e);
							}
					res = J::Obj();
					res.Set("jugadores", list);
				} else if (bare == "/kyty/estado") {
					res = J::Obj();
					J players = J::Arr();
					for (const auto& [id, t]: srv->psn.seen)
						if (Now() - t < 90) players.Push(J::Str(srv->psn.names.count(id) ? srv->psn.names[id] : id));
					res.Set("jugadores", players);
					J ses = J::Arr();
					for (const auto& [id, s]: srv->psn.sessions) {
						J e = J::Obj();
						e.Set("sessionId", J::Str(id));
						int n = 0;
						if (const J* m = s.Get("member")) if (const J* pl = m->Get("players")) n = static_cast<int>(pl->a.size());
						e.Set("jugadores", J::Int(n));
						ses.Push(e);
					}
					res.Set("sesiones", ses);
					res.Set("mensajes", J::Int(static_cast<long long>(srv->store.mensajes.a.size())));
					res.Set("manchas", J::Int(static_cast<long long>(srv->store.replays.a.size())));
					res.Set("peticiones", J::Int(srv->requests.load()));
				} else {
					res = srv->WebApi(method, path, headers, p, &status, &known);
				}
				if (rtt_ms >= 0 && status == 200) { // (ping-tcp) the caller's account: its name (chat, invocar...) or its token (/v1/, push)
					std::string id;
					if (const J* n = p.Get("name"); n != nullptr && bare != "/cuenta/registro")
						if (const J* acc = srv->psn.accounts.Get(n->AsStr())) id = acc->Get("accountId")->AsStr();
					if (id.empty()) id = srv->AccountOf(headers);
					if (!id.empty()) {
						auto& tr = srv->psn.tcp_rtt[id];
						tr.ms    = (tr.ms < 0 || Now() - tr.t > 60) ? rtt_ms : tr.ms * 0.7 + rtt_ms * 0.3;
						tr.t     = Now();
					}
				}
			}
			srv->requests++;
			if (bare != "/kyty/push" && bare != "/kyty/chat" && bare != "/kyty/invocar") // (chat1, invocar1: every 2-3 s per player, and its body has the password)
				srv->Log(client + " " + method + " " + path + " -> " + std::to_string(status) + (known ? "" : " (ruta desconocida: respuesta vacia)") + " " + body.substr(0, 400));
			out = (status == 204) ? std::string() : Dump(res);
		} else {
			out = srv->Handle(method, path, host, client, body);
		}
		const char* text = status == 200 ? "OK" : status == 201 ? "Created" : status == 204 ? "No Content" : status == 404 ? "Not Found" : "Error";
		const std::string resp = "HTTP/1.1 " + std::to_string(status) + " " + text + "\r\nContent-Type: application/json; charset=utf-8\r\nContent-Length: " +
		                         std::to_string(out.size()) + "\r\nConnection: close\r\n\r\n" + out;
		size_t sent = 0;
		while (sent < resp.size()) {
			const int n = static_cast<int>(send(c, resp.data() + sent, static_cast<int>(resp.size() - sent), 0));
			if (n <= 0) break;
			sent += static_cast<size_t>(n);
		}
	}
	CloseSock(c);
}

// Listens on 0.0.0.0:port until *stop. false: the port could not be opened.
inline bool Listen(Server* srv, std::atomic<bool>* stop, std::string* error, int port = 0) {
	if (port == 0) port = srv->port;
#if defined(_WIN32)
	WSADATA wsa {};
	WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
	sock_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (s == kBadSock) { *error = "socket"; return false; }
#if !defined(_WIN32)
	int yes = 1;
	setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
#endif
	sockaddr_in addr {};
	addr.sin_family      = AF_INET;
	addr.sin_port        = htons(static_cast<uint16_t>(port));
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || listen(s, 64) != 0) {
		*error = std::string(I18n::T("el puerto ")) + std::to_string(port) + I18n::T(" ya está en uso");
		CloseSock(s);
		return false;
	}
	while (!stop->load()) {
		fd_set rs;
		FD_ZERO(&rs);
		FD_SET(s, &rs);
		timeval wait {0, 300000};
		if (select(static_cast<int>(s + 1), &rs, nullptr, nullptr, &wait) <= 0) continue;
		sockaddr_in from {};
		socklen_t   len = sizeof(from);
		sock_t      c   = accept(s, reinterpret_cast<sockaddr*>(&from), &len);
		if (c == kBadSock) continue;
		char ip[64] = "?";
		inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
		std::thread(ServeClient, srv, c, std::string(ip)).detach();
	}
	CloseSock(s);
	return true;
}


// ---- (online5) UDP relay (port 3758): the P2P packets of the game between players, no port open at the players'.
//   up:   "DSR\x01" + token              (hello, every few seconds: this endpoint is that account)
//   up:   "DSR\x02" + u64 dst account + payload
//   down: "DSR\x02" + u64 src account + payload
// (voz1) Voice chat between the players of the same game session (the port's own: the game has none; its eboot imports
// no libSceVoice / libSceAudioIn). A voice endpoint is a socket of its own (not the game's), registered apart:
//   up:   "DSR\x04" + u32 client ms + token     (voice hello, every 2 s while the voice chat is on)
//   down: "DSR\x04" + u32 client ms (echo: the RTT) + u8 n + n * (u64 account + u8 len + name)   (who shares a session
//         with me, JOINED both, and has the voice on: the only ones my voice goes to)
//   up:   "DSR\x05"                             (voice off: this endpoint is forgotten at once)
//   up:   "DSR\x03" + frame                     (one 20 ms voice frame; at most 600 bytes, 60 per second)
//   down: "DSR\x03" + u64 src account + frame   (to each of those players' voice endpoints)
// The server keeps no audio: a frame is forwarded and forgotten. Old servers ignore 3/4/5 (no answer to the hello: the
// client knows there is no voice); old clients never register a voice endpoint, so they never get a voice frame.
// (ping1) The ping of the F3 list (ds-ping.cpp), its own endpoint too:
//   up:   "DSR\x06" + u32 seq + u16 rtt ms + u8 loss % + u16 jitter ms + token   (every 2 s: 0xFFFF / 0xFF none)
//   down: "DSR\x06" + u32 seq                                                    (echo: its RTT to the relay)
//   up:   "DSR\x07" + u64 dst account + u8 kind + u32 seq   down: the same with the src account (end-to-end echo)
// The rtt / jitter / loss it reports are published in /kyty/invocar ("ping"). Old servers ignore 6/7 (the client shows
// "—"); old clients never send them.
inline bool Relay(Server* srv, std::atomic<bool>* stop, std::string* error, int port) {
#if defined(_WIN32)
	{ WSADATA wsa {}; WSAStartup(MAKEWORD(2, 2), &wsa); } // (online8) this thread may run before the TCP ones start Winsock
#endif
	sock_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == kBadSock) { *error = "socket udp"; return false; }
	sockaddr_in addr {};
	addr.sin_family      = AF_INET;
	addr.sin_port        = htons(static_cast<uint16_t>(port));
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) { *error = std::string(I18n::T("el puerto UDP ")) + std::to_string(port) + I18n::T(" ya está en uso"); CloseSock(s); return false; }
	std::map<uint64_t, sockaddr_in> where;   // account -> endpoint
	std::map<uint64_t, uint64_t>    who;     // endpoint key -> account
	const auto key = [](const sockaddr_in& a) { return (static_cast<uint64_t>(a.sin_addr.s_addr) << 16) | a.sin_port; };
	std::vector<char> buf(65536 + 16);
	long long         forwarded = 0, dropped = 0;
	double            last_log  = Now();
	struct VoiceEnd { // (voz1)
		sockaddr_in           addr {};
		double                seen = 0;     // last hello
		std::vector<uint64_t> peers;        // the players it talks to (refreshed at each hello)
		double                bucket_t = 0; // rate limit: 60 frames a second, a burst of 30
		double                bucket   = 30;
	};
	std::map<uint64_t, VoiceEnd> voice;      // account -> its voice endpoint
	std::map<uint64_t, uint64_t> voice_who;  // endpoint key -> account
	long long                    voice_fwd = 0, voice_drop = 0;
	struct PingEnd { // (ping1)
		sockaddr_in addr {};
		double      seen = 0, bucket_t = 0, bucket = 40;
	};
	std::map<uint64_t, PingEnd>  ping_end;   // account -> its ping endpoint
	std::map<uint64_t, uint64_t> ping_who;   // endpoint key -> account
	while (!stop->load()) {
		fd_set rs;
		FD_ZERO(&rs);
		FD_SET(s, &rs);
		timeval wait {0, 300000};
		if (select(static_cast<int>(s + 1), &rs, nullptr, nullptr, &wait) <= 0) continue;
		sockaddr_in from {};
		socklen_t   len = sizeof(from);
		const int   n   = static_cast<int>(recvfrom(s, buf.data(), static_cast<int>(buf.size()), 0, reinterpret_cast<sockaddr*>(&from), &len));
		if (n < 4 || std::memcmp(buf.data(), "DSR", 3) != 0) continue;
		if (buf[3] == 1) {
			const std::string token(buf.data() + 4, static_cast<size_t>(n - 4));
			std::lock_guard lock(srv->store.m);
			auto it = srv->psn.tokens.find(token);
			if (it == srv->psn.tokens.end()) continue;
			const uint64_t acc = std::strtoull(it->second.c_str(), nullptr, 10);
			where[acc]         = from;
			who[key(from)]     = acc;
			srv->psn.seen[it->second] = Now();
			char ack[4] = {'D', 'S', 'R', 1};
			sendto(s, ack, 4, 0, reinterpret_cast<sockaddr*>(&from), sizeof(from));
		} else if (buf[3] == 4 && n > 8) { // (voz1) voice hello: who I may talk to
			const std::string token(buf.data() + 8, static_cast<size_t>(n - 8));
			std::string       me;
			std::vector<std::pair<uint64_t, std::string>> peers;
			{
				std::lock_guard lock(srv->store.m);
				auto it = srv->psn.tokens.find(token);
				if (it == srv->psn.tokens.end()) continue;
				me = it->second;
				for (auto& [sid, ses]: srv->psn.sessions) {
					J* pl = Server::Players(ses);
					if (pl == nullptr) continue;
					bool in = false;
					for (const auto& m: pl->a) in = in || (m.Get("accountId")->AsStr() == me && m.Get("joinState")->AsStr() == "JOINED");
					if (!in) continue;
					for (const auto& m: pl->a) {
						const std::string id = m.Get("accountId")->AsStr();
						if (id == me || m.Get("joinState")->AsStr() != "JOINED") continue;
						const uint64_t a = std::strtoull(id.c_str(), nullptr, 10);
						bool           have = false;
						for (const auto& p: peers) have = have || p.first == a;
						if (!have && a != 0) peers.emplace_back(a, srv->psn.names.count(id) ? srv->psn.names[id] : id);
					}
				}
			}
			const uint64_t acc = std::strtoull(me.c_str(), nullptr, 10);
			auto&          v   = voice[acc];
			if (v.seen != 0 && key(v.addr) != key(from)) voice_who.erase(key(v.addr));
			v.addr = from;
			v.seen = Now();
			voice_who[key(from)] = acc;
			v.peers.clear();
			std::string out("DSR\x04", 4);
			out.append(buf.data() + 4, 4); // the client's clock, back (its RTT)
			std::string list;
			uint8_t     count = 0;
			for (const auto& [a, name]: peers) {
				auto pv = voice.find(a);
				if (pv == voice.end() || Now() - pv->second.seen > 6) continue; // its voice is off (or an old client)
				v.peers.push_back(a);
				if (count == 255) continue;
				count++;
				list.append(reinterpret_cast<const char*>(&a), 8);
				const std::string nm = name.substr(0, 40);
				list.push_back(static_cast<char>(nm.size()));
				list += nm;
			}
			out.push_back(static_cast<char>(count));
			out += list;
			sendto(s, out.data(), static_cast<int>(out.size()), 0, reinterpret_cast<sockaddr*>(&from), sizeof(from));
		} else if (buf[3] == 6 && n > 13) { // (ping1) ping hello: echo + what it measured
			const std::string token(buf.data() + 13, static_cast<size_t>(n - 13));
			std::string       me;
			{
				std::lock_guard lock(srv->store.m);
				auto it = srv->psn.tokens.find(token);
				if (it == srv->psn.tokens.end()) continue;
				me = it->second;
				uint16_t ms = 0, jt = 0;
				std::memcpy(&ms, buf.data() + 8, 2);
				std::memcpy(&jt, buf.data() + 11, 2);
				const uint8_t ls = static_cast<uint8_t>(buf[10]);
				auto&         pi = srv->psn.ping[me];
				pi.ms     = ms == 0xFFFF ? -1 : ms;
				pi.jitter = jt == 0xFFFF ? -1 : jt;
				pi.loss   = ls == 0xFF ? -1 : std::min<int>(ls, 100);
				pi.t      = Now();
			}
			const uint64_t acc = std::strtoull(me.c_str(), nullptr, 10);
			auto&          pe  = ping_end[acc];
			if (pe.seen != 0 && key(pe.addr) != key(from)) ping_who.erase(key(pe.addr));
			pe.addr = from;
			pe.seen = Now();
			ping_who[key(from)] = acc;
			sendto(s, buf.data(), 8, 0, reinterpret_cast<sockaddr*>(&from), sizeof(from));
		} else if (buf[3] == 7 && n == 17) { // (ping1) an end-to-end echo: to the other player's ping endpoint
			auto w = ping_who.find(key(from));
			if (w == ping_who.end()) continue;
			auto& src = ping_end[w->second];
			const double mt = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
			src.bucket      = std::min(40.0, src.bucket + (mt - src.bucket_t) * 20.0); // 20 a second, a burst of 40
			src.bucket_t    = mt;
			if (src.bucket < 1.0) continue;
			src.bucket -= 1.0;
			uint64_t dst = 0;
			std::memcpy(&dst, buf.data() + 4, 8);
			auto to = ping_end.find(dst);
			if (to == ping_end.end() || Now() - to->second.seen > 10) continue;
			std::memcpy(buf.data() + 4, &w->second, 8);
			sendto(s, buf.data(), n, 0, reinterpret_cast<sockaddr*>(&to->second.addr), sizeof(to->second.addr));
		} else if (buf[3] == 5) { // (voz1) voice off
			if (auto w = voice_who.find(key(from)); w != voice_who.end()) {
				voice.erase(w->second);
				voice_who.erase(w);
			}
		} else if (buf[3] == 3 && n > 4 && n <= 600) { // (voz1) a voice frame: to the players it shares a session with
			auto w = voice_who.find(key(from));
			if (w == voice_who.end()) { voice_drop++; continue; }
			auto& v = voice[w->second];
			const double t  = Now();
			const double mt = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); // (Now() is whole seconds)
			v.bucket        = std::min(30.0, v.bucket + (mt - v.bucket_t) * 60.0);
			v.bucket_t      = mt;
			if (v.bucket < 1.0 || t - v.seen > 6) { voice_drop++; continue; }
			v.bucket -= 1.0;
			std::string out("DSR\x03", 4);
			out.append(reinterpret_cast<const char*>(&w->second), 8);
			out.append(buf.data() + 4, static_cast<size_t>(n - 4));
			for (const uint64_t p: v.peers) {
				auto pv = voice.find(p);
				if (pv == voice.end() || t - pv->second.seen > 6) continue;
				// both ways: the listener must list me too (it shares my session and its voice is on)
				if (std::find(pv->second.peers.begin(), pv->second.peers.end(), w->second) == pv->second.peers.end()) continue;
				sendto(s, out.data(), static_cast<int>(out.size()), 0, reinterpret_cast<sockaddr*>(&pv->second.addr), sizeof(pv->second.addr));
				voice_fwd++;
			}
		} else if (buf[3] == 2 && n >= 12) {
			auto src = who.find(key(from));
			uint64_t dst = 0;
			std::memcpy(&dst, buf.data() + 4, 8);
			auto to = where.find(dst);
			if (src == who.end() || to == where.end()) { dropped++; continue; }
			std::memcpy(buf.data() + 4, &src->second, 8);
			sendto(s, buf.data(), n, 0, reinterpret_cast<sockaddr*>(&to->second), sizeof(to->second));
			forwarded++;
		}
		if (Now() - last_log > 60 && (forwarded || dropped || voice_fwd || voice_drop)) {
			if (forwarded || dropped) srv->Log("relay: " + std::to_string(forwarded) + " paquetes reenviados, " + std::to_string(dropped) + " descartados (destino sin conectar)");
			if (voice_fwd || voice_drop) // (voz1) counts only: no audio is kept
				srv->Log("voz: " + std::to_string(voice_fwd) + " paquetes de voz reenviados, " + std::to_string(voice_drop) + " descartados");
			forwarded = dropped = voice_fwd = voice_drop = 0;
			last_log = Now();
		}
	}
	CloseSock(s);
	return true;
}

// ---- share code: "DS-" + 10 base-32 characters of the IPv4 address and the port ------------------------------------
inline std::string MakeCode(const std::string& ip_port) {
	unsigned a, b, c, d, port;
	if (std::sscanf(ip_port.c_str(), "%u.%u.%u.%u:%u", &a, &b, &c, &d, &port) != 5 || a > 255 || b > 255 || c > 255 || d > 255 || port > 65535) return {};
	uint64_t           v      = (static_cast<uint64_t>(a) << 40) | (static_cast<uint64_t>(b) << 32) | (c << 24) | (d << 16) | port;
	const char*        digits = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // no 0/O, 1/I
	std::string        out;
	for (int k = 0; k < 10; k++) { out.insert(out.begin(), digits[v & 31]); v >>= 5; }
	return "DS-" + out.substr(0, 5) + "-" + out.substr(5);
}
// A code, or "IP:port", or "host:port", or a bare IP (port 8090) -> "host:port" (empty: not valid).
inline std::string ReadCode(std::string text) {
	text.erase(std::remove_if(text.begin(), text.end(), [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }), text.end());
	std::string up = Upper(text);
	if (up.rfind("DS-", 0) == 0) {
		up.erase(std::remove(up.begin(), up.end(), '-'), up.end());
		up = up.substr(2);
		if (up.size() != 10) return {};
		const char* digits = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
		uint64_t    v      = 0;
		for (char ch: up) {
			const char* f = std::strchr(digits, ch);
			if (f == nullptr) return {};
			v = (v << 5) | static_cast<uint64_t>(f - digits);
		}
		char buf[32];
		std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", static_cast<unsigned>((v >> 40) & 255), static_cast<unsigned>((v >> 32) & 255),
		              static_cast<unsigned>((v >> 24) & 255), static_cast<unsigned>((v >> 16) & 255), static_cast<unsigned>(v & 0xFFFF));
		return buf;
	}
	if (text.rfind("http://", 0) == 0) text = text.substr(7);
	while (!text.empty() && text.back() == '/') text.pop_back();
	if (text.empty() || text.find_first_of("+=;\"") != std::string::npos) return {};
	if (text.find(':') == std::string::npos) text += ":8090";
	return text;
}

} // namespace OnlineCore
