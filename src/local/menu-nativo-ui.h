// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (menu-nativo-ui) KYTY_MENU_NATIVO=1: the port's graphics settings as NATIVE entries of the game's own Options > Display
// page (its list, its font, its navigation), with no change to the game's code. Header-only; included by
// kernel/fileSystem.cpp and libs/libAmpr.cpp (file reads) and port/ds-menu.cpp (rows, values).
//
// [Ghidra, eboot 01.007.000; formato verificado con tools/port/cgpr (ida y vuelta identica en 27 .cgpr)]
// * The UI is data: ui/scripts/_cmn/uistartmenu.cgpr ('PRPG' v0x86, loader FUN_00ba35c0 -> FUN_00ba29b0):
//   components u32 N x {u32 class, LEB128 size, body} (FUN_008e2850), node tree {GUID16, name, u32 flags,
//   u32 K x {GUID16, u32 component index}, children} (FUN_008e32d0 / FUN_008e2bd0 / FUN_008e2ab0), footer
//   'PRPG' u32 0x86 u32 offset. Class / property ids are FNV-1a of their names (SettingsItemConfig 0x1b42aab5).
// * Options > Display is SettingsPages/SettingsPageBG/MenuContents (a MenuList): DisplayAdjust, StatSpacer, VisualMode,
//   MotionBlur, FilmGrain, Filters_List, FilterIntensity. We clone FilmGrain (Settings_Int + BooleanDataSource +
//   UISetting_bool) for on / off rows and VisualMode (IntegerDataSource + UISetting_int with named options) for the
//   rest; key strings keep their length (no nested size changes), the IntegerDataSource is rebuilt with our options.
// * Texts: text/common/_cmn/ui.<lang>.ctxt, lines "KEY:FNV1A_UPPER_HEX=text" (FUN_00863ff0); ours are appended.
// * Values: the game's UI settings object S (FUN_00bd0120, 0xd7b0 bytes, world+0xa155f0), also linked in the global list
//   whose head is q[eboot+0x2f87a20]: entries {u32 key FNV-1a-upper, u32 sub (-1), value} of 12 bytes in vectors
//   bool S+0x18/+0x20 (FUN_00c3a890), float-or-int S+0x40/+0x48 (FUN_00c241f0) and S+0x90/+0x98 (FUN_00c24cc0).
//   A change made in the menu reaches S through SettingsItemConfig (FUN_00fa5e60 -> FUN_000562a0, S's message queue);
//   the game's own listener FUN_000b4700 ignores our keys. The port polls S and applies.
#pragma once

#include "kernel/memory.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include "local/juego-fs.h"
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace MenuNativoUi {

struct Row {
	std::string id;      // <= 15 characters (store keys keep the templates' lengths)
	bool        is_bool = false;
	std::string es, en, tip_es, tip_en;                    // the entry's caption and tooltip
	std::vector<std::pair<std::string, std::string>> opts; // (es, en) for an int row
	int         def = 0;                                   // the value settings.ini has now (index / 0-1)
	int         tab = 1;                                   // (menu-tab) 0 REESCALADO, 1 AJUSTES, 2 EFECTOS
	bool        button = false;                            // (boton-aplicar 2) APLICAR: a pressed entry when the hook is in
};

inline std::mutex        g_mutex;
inline std::vector<Row>  g_rows;
inline std::atomic<bool> g_on {false};

constexpr uint32_t FnvUpper(std::string_view s) { // FUN_00dd45d0 / FUN_00863ff0
	uint32_t v = 0x811c9dc5u;
	for (unsigned char c: s) v = (static_cast<uint32_t>(c >= 'a' && c <= 'z' ? c - 0x20 : c) ^ v) * 0x1000193u;
	return v;
}
inline uint32_t Fnv(std::string_view s) { // class / property names
	uint32_t v = 0x811c9dc5u;
	for (unsigned char c: s) v = (c ^ v) * 0x1000193u;
	return v;
}

// (boton-aplicar 2) [Ghidra] The Display page's "Ajuste de pantalla" (DisplayAdjust) is a Selectable (class 0x2211bded)
// whose cgpr event list, on "Selected" (0xb4cc2434), sends ShowDisplayAdjustments (0x22316b6e) to the SettingsCP11
// component (class 0x1083c5f5) of SettingsPages; its message handler FUN_0159d510 (vtable 0x263c6b0 slot 5) compares
// the message's hash ([rsi+0x50]) with its five and returns on any other. The APLICAR button is a copy of DisplayAdjust
// whose entry sends kApplyMsg instead: the game ignores it, local/menu-aplicar.h's hook at the handler's entry counts it.
constexpr uint32_t kApplyMsg = FnvUpper("PORTAPPLY");
static_assert(kApplyMsg == 0x4c00a21eu && kApplyMsg != 0x22316b6eu && kApplyMsg != 0x28b68a2du && kApplyMsg != 0xb83f8cb8u &&
              kApplyMsg != 0x52471954u && kApplyMsg != 0x9a6c9f47u, "the button's message is none of SettingsCP11's own");
inline std::atomic<bool>     g_apply_hook {false}; // the hook at FUN_0159d510 is in (set before the game reads its UI)
inline std::atomic<uint32_t> g_apply_presses {0};  // presses of APLICAR seen by the hook
inline bool                  AsButton(const Row& r) { return r.button && g_apply_hook.load(std::memory_order_relaxed); }

inline std::string Pad(const std::string& s, size_t n) { return s.size() >= n ? s.substr(0, n) : s + std::string(n - s.size(), '_'); }

// The template strings and the lengths our copies keep.
constexpr const char* kBoolKey   = "Setting_GameplayFilmGrain";
constexpr const char* kBoolTip   = "SETTINGS_TOOLTIP_DISPLAY_FILM_GRAIN";
constexpr const char* kBoolEntry = "UI_PHOTO_MODE_FILTER_FILM_GRAIN";
constexpr const char* kIntKey    = "Setting_VisualMode";
constexpr const char* kIntTip    = "SETTINGS_TOOLTIP_DISPLAY_VISUAL_MODE";
constexpr const char* kIntEntry  = "SETTINGS_ENTRY_VISUAL_MODE";
constexpr const char* kBtnTip    = "SETTINGS_TOOLTIP_DISPLAY_BRIGHTNESS_ADJ"; // (boton-aplicar 2) DisplayAdjust's
constexpr const char* kBtnEntry  = "SETTINGS_ENTRY_DISPLAY_ADJUST";
inline std::string StoreKey(const Row& r) { return Pad("SP_" + r.id, std::strlen(r.is_bool ? kBoolKey : kIntKey)); }
inline std::string TipKeyAs(const Row& r, bool button) { return Pad("SP_T_" + r.id, std::strlen(button ? kBtnTip : r.is_bool ? kBoolTip : kIntTip)); }
inline std::string EntryKeyAs(const Row& r, bool button) { return Pad("SP_E_" + r.id, std::strlen(button ? kBtnEntry : r.is_bool ? kBoolEntry : kIntEntry)); }
inline std::string TipKey(const Row& r) { return TipKeyAs(r, AsButton(r)); }
inline std::string EntryKey(const Row& r) { return EntryKeyAs(r, AsButton(r)); }
inline std::string OptKey(const Row& r, size_t i) { return "SP_O_" + r.id + "_" + std::to_string(i); }

// The port, before the game starts (KYTY_MENU_NATIVO=1).
inline void SetRows(std::vector<Row> rows) {
	std::scoped_lock lock(g_mutex);
	g_rows = std::move(rows);
	g_on   = !g_rows.empty();
}

namespace Detail {

using Bytes = std::vector<uint8_t>;

struct Reader {
	const Bytes& d;
	size_t       o   = 0;
	bool         bad = false;
	uint32_t     U32() {
        if (o + 4 > d.size()) {
            bad = true;
            return 0;
        }
        uint32_t v;
        std::memcpy(&v, d.data() + o, 4);
        o += 4;
        return v;
	}
	uint16_t U16() {
		if (o + 2 > d.size()) {
			bad = true;
			return 0;
		}
		uint16_t v;
		std::memcpy(&v, d.data() + o, 2);
		o += 2;
		return v;
	}
	uint32_t Leb() {
		uint32_t v = 0;
		int      s = 0;
		for (;;) {
			if (o >= d.size() || s > 28) {
				bad = true;
				return 0;
			}
			const uint8_t b = d[o++];
			v |= static_cast<uint32_t>(b & 0x7f) << s;
			s += 7;
			if (b < 0x80) return v;
		}
	}
	Bytes Take(size_t n) {
		if (o + n > d.size()) {
			bad = true;
			return {};
		}
		Bytes b(d.begin() + static_cast<std::ptrdiff_t>(o), d.begin() + static_cast<std::ptrdiff_t>(o + n));
		o += n;
		return b;
	}
};
inline void PutU32(Bytes& b, uint32_t v) {
	const auto* p = reinterpret_cast<const uint8_t*>(&v);
	b.insert(b.end(), p, p + 4);
}
inline void PutU16(Bytes& b, uint16_t v) {
	const auto* p = reinterpret_cast<const uint8_t*>(&v);
	b.insert(b.end(), p, p + 2);
}
inline void PutLeb(Bytes& b, uint32_t v) {
	for (;;) {
		const uint8_t x = v & 0x7f;
		v >>= 7;
		if (v != 0) {
			b.push_back(static_cast<uint8_t>(x | 0x80));
		} else {
			b.push_back(x);
			return;
		}
	}
}
inline void  Put(Bytes& b, const Bytes& x) { b.insert(b.end(), x.begin(), x.end()); }
inline Bytes Str(const std::string& s) {
	Bytes b;
	PutLeb(b, static_cast<uint32_t>(s.size()));
	b.insert(b.end(), s.begin(), s.end());
	return b;
}

struct Node {
	Bytes                                   guid, name;
	uint32_t                                flags = 0;
	std::vector<std::pair<Bytes, uint32_t>> comps;
	std::vector<Node>                       kids;
};
struct File {
	std::vector<std::pair<uint32_t, Bytes>> comps;
	std::vector<Node>                       nodes;
	uint32_t                                version = 0;
};

inline bool ReadNode(Reader& r, Node& n, int depth) {
	if (depth > 64) return false;
	n.guid  = r.Take(16);
	n.name  = r.Take(r.Leb());
	n.flags = r.U32();
	const uint32_t k = r.U32();
	if (r.bad || k > 4096) return false;
	for (uint32_t i = 0; i < k; i++) {
		auto           g   = r.Take(16);
		const uint32_t idx = r.U32();
		n.comps.emplace_back(std::move(g), idx);
	}
	const uint32_t c = r.U32();
	if (r.bad || c > 100000) return false;
	n.kids.resize(c);
	for (auto& kid: n.kids)
		if (!ReadNode(r, kid, depth + 1)) return false;
	return !r.bad;
}
inline bool Parse(const Bytes& d, File& f) {
	Reader         r {d};
	const uint32_t n = r.U32();
	if (n > 1000000) return false;
	for (uint32_t i = 0; i < n && !r.bad; i++) {
		const uint32_t t = r.U32();
		f.comps.emplace_back(t, r.Take(r.Leb()));
	}
	const uint32_t m = r.U32();
	if (r.bad || m > 100000) return false;
	f.nodes.resize(m);
	for (auto& x: f.nodes)
		if (!ReadNode(r, x, 0)) return false;
	const uint32_t magic = r.U32();
	f.version            = r.U32();
	const uint32_t off   = r.U32();
	return !r.bad && magic == 0x47505250u && off == r.o - 12 && r.o == d.size();
}
inline void WriteNode(Bytes& b, const Node& n) {
	Put(b, n.guid);
	PutLeb(b, static_cast<uint32_t>(n.name.size()));
	Put(b, n.name);
	PutU32(b, n.flags);
	PutU32(b, static_cast<uint32_t>(n.comps.size()));
	for (const auto& [g, i]: n.comps) {
		Put(b, g);
		PutU32(b, i);
	}
	PutU32(b, static_cast<uint32_t>(n.kids.size()));
	for (const auto& k: n.kids) WriteNode(b, k);
}
inline Bytes Write(const File& f) {
	Bytes b;
	PutU32(b, static_cast<uint32_t>(f.comps.size()));
	for (const auto& [t, body]: f.comps) {
		PutU32(b, t);
		PutLeb(b, static_cast<uint32_t>(body.size()));
		Put(b, body);
	}
	PutU32(b, static_cast<uint32_t>(f.nodes.size()));
	for (const auto& n: f.nodes) WriteNode(b, n);
	const uint32_t off = static_cast<uint32_t>(b.size());
	PutU32(b, 0x47505250u);
	PutU32(b, f.version);
	PutU32(b, off);
	return b;
}

inline bool  NameIs(const Node& n, std::string_view name) { return std::string_view(reinterpret_cast<const char*>(n.name.data()), n.name.size()) == name; }
inline Node* Find(std::vector<Node>& nodes, std::string_view name) {
	for (auto& n: nodes) {
		if (NameIs(n, name)) return &n;
		if (Node* x = Find(n.kids, name)) return x;
	}
	return nullptr;
}
inline Node* Parent(std::vector<Node>& nodes, const Node* child) {
	for (auto& n: nodes) {
		for (auto& k: n.kids)
			if (&k == child) return &n;
		if (Node* x = Parent(n.kids, child)) return x;
	}
	return nullptr;
}
inline void ReplaceAll(Bytes& b, const Bytes& from, const Bytes& to) {
	if (from.empty() || from == to) return;
	size_t at = 0;
	for (;;) {
		const auto it = std::search(b.begin() + static_cast<std::ptrdiff_t>(at), b.end(), from.begin(), from.end());
		if (it == b.end()) return;
		at = static_cast<size_t>(it - b.begin());
		b.erase(it, it + static_cast<std::ptrdiff_t>(from.size()));
		b.insert(b.begin() + static_cast<std::ptrdiff_t>(at), to.begin(), to.end());
		at += to.size();
	}
}

// Property lists: u16 count; {u32 hash, LEB128 size, payload}.
using Props = std::vector<std::pair<uint32_t, Bytes>>;
inline bool ParseProps(const Bytes& b, Props& out) {
	Reader         r {b};
	const uint16_t n = r.U16();
	for (uint16_t i = 0; i < n && !r.bad; i++) {
		const uint32_t h = r.U32();
		out.emplace_back(h, r.Take(r.Leb()));
	}
	return !r.bad && r.o == b.size();
}
inline Bytes PropsBytes(const Props& p) {
	Bytes b;
	PutU16(b, static_cast<uint16_t>(p.size()));
	for (const auto& [h, x]: p) {
		PutU32(b, h);
		PutLeb(b, static_cast<uint32_t>(x.size()));
		Put(b, x);
	}
	return b;
}
inline Bytes Typed(const char* type, const Props& p) {
	Bytes b;
	PutU32(b, Fnv(type));
	Put(b, PropsBytes(p));
	return b;
}
inline Bytes I32(int32_t v) {
	Bytes b;
	PutU32(b, static_cast<uint32_t>(v));
	return b;
}
inline Bytes       ConstInt(int v) { return Typed("Const_int", {{Fnv("Value"), I32(v)}}); }
constexpr uint32_t kName = 0xeb93826d, kSettingProp = 0xc1277787, kSettingSub = 0x709828bc, kOptions = 0xbe5e3fad;
constexpr uint32_t kLocA = 0x9ea8be9e, kLocB = 0xc7771387, kInts = 0x3b8e9522;
constexpr uint32_t kWriteStore = 0x024d7ca4;
// [Ghidra] CCPLdrUIBehaviorMenuList::ApplyProperties (FUN_00e27e40): the properties only the Help page's list (74 entries,
// it scrolls) has: 0xc212136f -> +0xd4, 0x77f68be0 -> +0xd8 (visible height), 0xb5bbe643 -> +0xdc, 0x3fc6c5a4 -> +0x125,
// 0xc4fe0b47 -> +0x128 (scroll step, used by FUN_00e2a8d0 for the offset at +0x3c0), 0xe7576a04 / 0xeee8549d (margins).
constexpr uint32_t kScrollProps[] = {0xc212136f, 0x77f68be0, 0xb5bbe643, 0x3fc6c5a4, 0xc4fe0b47, 0xe7576a04, 0xeee8549d};
inline Bytes       UiKey(const std::string& k) { return Typed("UIKey_int", {{kName, Str(k)}}); }

// The IntegerDataSource body: the template's single entry with our key, default, range and options.
inline bool IntDataSource(const Bytes& body, const Row& row, Bytes& out) {
	Props top;
	if (!ParseProps(body, top) || top.size() != 1 || top[0].first != kInts || top[0].second.size() < 2) return false;
	const Bytes& arr = top[0].second;
	if (arr[0] != 1 || arr[1] != 0) return false;
	Props entry;
	if (!ParseProps(Bytes(arr.begin() + 2, arr.end()), entry)) return false;
	const std::string key   = StoreKey(row);
	const Bytes       loc_b = I32(0x29e0cfbe); // (the value the template's options carry; kept)
	for (auto& [h, p]: entry) {
		if (h == Fnv("Key")) {
			p = UiKey(key);
		} else if (h == kSettingProp) {
			p = Typed("UISetting_int", {{Fnv("Key"), UiKey(key)}, {kSettingSub, I32(0)}, {Fnv("DefaultValue"), ConstInt(row.def)}});
		} else if (h == Fnv("MinValue")) {
			p = ConstInt(0);
		} else if (h == Fnv("MaxValue")) {
			p = ConstInt(static_cast<int>(row.opts.size()) - 1);
		} else if (h == kOptions) {
			Bytes a;
			PutU16(a, static_cast<uint16_t>(row.opts.size()));
			for (size_t i = 0; i < row.opts.size(); i++)
				Put(a, PropsBytes({{Fnv("Value"), ConstInt(static_cast<int>(i))},
				                   {Fnv("Description"), Typed("Loc_string", {{Fnv("Key"), Str(OptKey(row, i))}, {kLocA, I32(0)}, {kLocB, loc_b}})}}));
			p = std::move(a);
		}
	}
	Bytes e;
	PutU16(e, 1);
	Put(e, PropsBytes(entry));
	out = PropsBytes({{kInts, e}});
	return true;
}

struct Cloner {
	File&    f;
	uint32_t n           = 0;
	int      button_msgs = 0; // (boton-aplicar 2) Selectables of APLICAR copies sending kApplyMsg
	Bytes    Guid(const Bytes& old) { // deterministic, unique per copy
		Bytes          g    = old;
		const uint32_t salt = 0x4b595459u ^ (++n * 0x9e3779b9u);
		for (size_t i = 0; i < g.size(); i++) g[i] = static_cast<uint8_t>(g[i] ^ (salt >> ((i % 4) * 8)) ^ (n >> (i % 3)));
		return g;
	}
	bool Clone(const Node& t, const Row& row, Node& out) {
		const bool                                 button  = AsButton(row);
		const std::vector<std::pair<Bytes, Bytes>> strings = button ? std::vector<std::pair<Bytes, Bytes>> {{Str(kBtnTip), Str(TipKey(row))}, {Str(kBtnEntry), Str(EntryKey(row))}}
		                                                            : std::vector<std::pair<Bytes, Bytes>> {{Str(row.is_bool ? kBoolKey : kIntKey), Str(StoreKey(row))},
		                                                                                                    {Str(row.is_bool ? kBoolTip : kIntTip), Str(TipKey(row))},
		                                                                                                    {Str(row.is_bool ? kBoolEntry : kIntEntry), Str(EntryKey(row))}};
		std::vector<std::pair<Bytes, Bytes>>        guids;
		const std::function<void(const Node&)>      collect = [&](const Node& x) {
            guids.emplace_back(x.guid, Guid(x.guid));
            for (const auto& c: x.comps) guids.emplace_back(c.first, Guid(c.first));
            for (const auto& k: x.kids) collect(k);
		};
		collect(t);
		std::map<uint32_t, uint32_t> cmap;
		bool                         ok   = true;
		const auto                   comp = [&](uint32_t i) -> uint32_t {
            if (auto it = cmap.find(i); it != cmap.end()) return it->second;
            if (i >= f.comps.size()) {
                ok = false;
                return i;
            }
            const uint32_t cls  = f.comps[i].first;
            Bytes          b    = f.comps[i].second;
            const Bytes    orig = b;
            for (const auto& [o, nw]: strings) ReplaceAll(b, o, nw);
            for (const auto& [o, nw]: guids) ReplaceAll(b, o, nw);
            // body = u32 subclass, LEB128 size, props, tail
            Reader         r {b};
            const uint32_t sub = r.U32();
            const uint32_t sz  = r.Leb();
            const size_t   at  = r.o;
            if (!r.bad && at + sz <= b.size()) {
                const Bytes body(b.begin() + static_cast<std::ptrdiff_t>(at), b.begin() + static_cast<std::ptrdiff_t>(at + sz));
                const Bytes tail(b.begin() + static_cast<std::ptrdiff_t>(at + sz), b.end());
                Bytes       nb;
                bool        edited = false;
                if (button && sub == Fnv("Selectable")) {
                    // (boton-aplicar 2) its event list's ShowDisplayAdjustments (once, in the tail) -> kApplyMsg
                    Bytes from, to;
                    PutU32(from, 0x22316b6eu);
                    PutU32(to, kApplyMsg);
                    const auto it = std::search(tail.begin(), tail.end(), from.begin(), from.end());
                    if (it == tail.end() || std::search(it + 4, tail.end(), from.begin(), from.end()) != tail.end()) {
                        ok = false;
                    } else {
                        Bytes nt = tail;
                        std::copy(to.begin(), to.end(), nt.begin() + (it - tail.begin()));
                        b.clear();
                        PutU32(b, sub);
                        PutLeb(b, static_cast<uint32_t>(body.size()));
                        Put(b, body);
                        Put(b, nt);
                        button_msgs++;
                    }
                } else if (sub == Fnv("SettingsItemConfig")) {
                    // [Ghidra] property 0x024d7ca4 -> config +0xc0 (FUN_00fa4a00): FUN_00fa5e60 then writes each change into
                    // the game's settings object S at once (FUN_000562a0), so the port sees it while the page is open.
                    Props pr;
                    if (ParseProps(body, pr)) {
                        bool has = false;
                        for (auto& [h, x]: pr)
                            if (h == kWriteStore) has = true, x = Bytes {1};
                        if (!has) pr.emplace_back(kWriteStore, Bytes {1});
                        nb     = PropsBytes(pr);
                        edited = true;
                    }
                } else if (!row.is_bool && sub == Fnv("IntegerDataSource")) {
                    if (IntDataSource(body, row, nb)) edited = true;
                    else ok = false;
                } else if (row.is_bool && sub == Fnv("BooleanDataSource")) {
                    // DefaultValue Const_bool {Value: 1 byte} -> settings.ini's value
                    Bytes pat;
                    PutU32(pat, Fnv("Const_bool"));
                    PutU16(pat, 1);
                    PutU32(pat, Fnv("Value"));
                    pat.push_back(1);
                    const auto it = std::search(body.begin(), body.end(), pat.begin(), pat.end());
                    if (it != body.end() && static_cast<size_t>(it - body.begin()) + pat.size() < body.size()) {
                        nb                                                     = body;
                        nb[static_cast<size_t>(it - body.begin()) + pat.size()] = static_cast<uint8_t>(row.def != 0 ? 1 : 0);
                        edited                                                 = true;
                    } else {
                        ok = false;
                    }
                }
                if (edited) {
                    b.clear();
                    PutU32(b, sub);
                    PutLeb(b, static_cast<uint32_t>(nb.size()));
                    Put(b, nb);
                    Put(b, tail);
                }
            }
            uint32_t r_i = i;
            if (b != orig) {
                f.comps.emplace_back(cls, std::move(b));
                r_i = static_cast<uint32_t>(f.comps.size() - 1);
            }
            cmap[i] = r_i;
            return r_i;
		};
		size_t                                     gi = 0;
		const std::function<Node(const Node&, bool)> cl = [&](const Node& x, bool top) {
			Node y;
			y.guid               = guids[gi++].second;
			const std::string nm = "SP_" + row.id;
			y.name               = top ? Bytes(nm.begin(), nm.end()) : x.name;
			y.flags              = x.flags;
			for (const auto& c: x.comps) {
				Bytes g = guids[gi++].second;
				y.comps.emplace_back(std::move(g), comp(c.second));
			}
			for (const auto& k: x.kids) y.kids.push_back(cl(k, false));
			return y;
		};
		out = cl(t, true);
		return ok;
	}
};

} // namespace Detail

// (menu-tab) The tab "AJUSTES": a copy of the Display tab (its button in SettingsSubMenuNew/SettingsButtonTabs and its
// page SettingsPages/SettingsPageBG, whose Scene is "DisplaySettings") with every GUID new, holding our rows; the
// Display page itself is left exactly as the game's. [cgpr] The button's Selectable references the page's Scene
// component by its GUID (comp ref), and the menu's Scene "Settings" (SettingsSubMenuNew) lists each page's Scene in
// its tail (two 38-byte entries per page: u32, GUID, u32, u32, u8, u32 hash, evaluator none = ffffffff 00): those
// entries are copied with the new GUID. Tail = LEB128 size, u32 count, entries, u32 0 (FUN_008e4520 / FUN_008defd0).
constexpr const char* kTabScene = "DisplaySettings", *kTabHeading = "SETTINGS_HEADING_DISPLAY", *kTabTip = "SETTINGS_TOOLTIP_DISPLAY_TAB";
// (two tabs: AJUSTES and EFECTOS, each fitting without scrolling as the game's Audio page; a list scrolled with the Help
// page's switches drew its values over the tab column, captures 93f79f93 / e7f9154b)
// (reescalado-vivo 9) Three tabs (log/usuario: 14 rows in AJUSTES did not fit and the game's list does not scroll there;
// a scrolled list drew over the tab column, above): 0 REESCALADO (6 rows), 1 AJUSTES (9), 2 EFECTOS (9); every one at or
// under the 9 / 12 rows already seen whole in game (EFECTOS 8 + Aplicar, AJUSTES 11 + Aplicar).
constexpr int      kTabs = 3;
inline std::string TabHeadingKey(int t) { return Pad(t == 0 ? "SP_TAB_REESCALA" : t == 1 ? "SP_TAB_AJUSTES" : "SP_TAB_EFECTOS", std::strlen(kTabHeading)); }
inline std::string TabTipKey(int t) { return Pad(t == 0 ? "SP_TAB_TT3" : t == 1 ? "SP_TAB_TT" : "SP_TAB_TT2", std::strlen(kTabTip)); }
inline std::string TabScene(int t) { return Pad(t == 0 ? "PortReescalaUI" : t == 1 ? "PortAjustesUI" : "PortEfectosUI", std::strlen(kTabScene)); }

namespace Detail {
// A subtree copied with new GUIDs (`gmap` collects old -> new for every node and component ref), `strings` replaced;
// components that hold a replaced string or a mapped GUID are duplicated, the rest shared.
inline void CollectGuids(Cloner& cl, const Node& t, std::vector<std::pair<Bytes, Bytes>>& gmap) {
	gmap.emplace_back(t.guid, cl.Guid(t.guid));
	for (const auto& c: t.comps) gmap.emplace_back(c.first, cl.Guid(c.first));
	for (const auto& k: t.kids) CollectGuids(cl, k, gmap);
}
// (`gmap` holds every copied subtree's GUIDs already, CollectGuids in tree order; `first`: where this tree's start)
inline Node CopyTree(File& f, const Node& t, const std::vector<std::pair<Bytes, Bytes>>& strings,
                     const std::vector<std::pair<Bytes, Bytes>>& gmap, size_t first, std::map<uint32_t, uint32_t>& cmap,
                     const Bytes& top_name) {
	size_t gi = first;
	const auto comp = [&](uint32_t i) -> uint32_t {
		if (auto it = cmap.find(i); it != cmap.end()) return it->second;
		if (i >= f.comps.size()) return i;
		Bytes       b    = f.comps[i].second;
		const Bytes orig = b;
		for (const auto& [o, nw]: strings) ReplaceAll(b, o, nw);
		for (const auto& [o, nw]: gmap) ReplaceAll(b, o, nw);
		uint32_t r = i;
		if (b != orig) {
			f.comps.emplace_back(f.comps[i].first, std::move(b));
			r = static_cast<uint32_t>(f.comps.size() - 1);
		}
		cmap[i] = r;
		return r;
	};
	const std::function<Node(const Node&, bool)> cp = [&](const Node& x, bool top) {
		Node y;
		y.guid  = gmap[gi++].second;
		y.name  = top && !top_name.empty() ? top_name : x.name;
		y.flags = x.flags;
		for (const auto& c: x.comps) {
			Bytes g = gmap[gi++].second;
			y.comps.emplace_back(std::move(g), comp(c.second));
		}
		for (const auto& k: x.kids) y.kids.push_back(cp(k, false));
		return y;
	};
	return cp(t, true);
}

// In a component OUTSIDE the copies: each tail entry naming an old GUID gets a twin naming the new one. False: a
// tail of another shape (nothing changed).
inline bool TwinTailEntries(Bytes& b, const std::vector<std::pair<Bytes, Bytes>>& gmap, int* added) {
	Reader r {b};
	r.U32();
	const uint32_t sz = r.Leb();
	if (r.bad || r.o + sz > b.size()) return false;
	const size_t tail_at = r.o + sz;
	Reader       t {b};
	t.o                 = tail_at;
	const uint32_t len  = t.Leb();
	const size_t   cnt_at = t.o;
	const uint32_t cnt  = t.U32();
	if (t.bad || cnt_at + len != b.size() || len != 4u + cnt * 38u + 4u) return false;
	Bytes extra;
	int   n = 0;
	for (uint32_t e = 0; e < cnt; e++) {
		const size_t at = cnt_at + 4 + e * 38u;
		const Bytes  g(b.begin() + static_cast<std::ptrdiff_t>(at + 4), b.begin() + static_cast<std::ptrdiff_t>(at + 20));
		for (const auto& [o, nw]: gmap)
			if (g == o) {
				Bytes entry(b.begin() + static_cast<std::ptrdiff_t>(at), b.begin() + static_cast<std::ptrdiff_t>(at + 38));
				std::copy(nw.begin(), nw.end(), entry.begin() + 4);
				Put(extra, entry);
				n++;
			}
	}
	if (n == 0) return true;
	Bytes nb(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(tail_at));
	PutLeb(nb, len + static_cast<uint32_t>(extra.size()));
	PutU32(nb, cnt + static_cast<uint32_t>(n));
	nb.insert(nb.end(), b.begin() + static_cast<std::ptrdiff_t>(cnt_at + 4), b.end() - 4);
	Put(nb, extra);
	nb.insert(nb.end(), b.end() - 4, b.end());
	b = std::move(nb);
	*added += n;
	return true;
}
} // namespace Detail

// uistartmenu.cgpr with the tab "AJUSTES" (our rows) after the game's tabs. False: left as the game's (`why` logged).
inline bool BuildCgpr(const std::vector<uint8_t>& in, std::vector<uint8_t>* out, std::string* why) {
	using namespace Detail;
	File f;
	if (!Parse(in, f)) {
		*why = "formato no reconocido";
		return false;
	}
	Node* fg   = Find(f.nodes, "FilmGrain");
	Node* vm   = Find(f.nodes, "VisualMode");
	Node* menu = fg != nullptr ? Parent(f.nodes, fg) : nullptr;                 // the Display page's MenuContents
	Node* page = menu != nullptr ? Parent(f.nodes, menu) : nullptr;             // its SettingsPageBG
	Node* btn  = Find(f.nodes, "DisplayButton");
	if (fg == nullptr || vm == nullptr || menu == nullptr || page == nullptr || btn == nullptr || !NameIs(*menu, "MenuContents") ||
	    !NameIs(*page, "SettingsPageBG")) {
		*why = "no estan FilmGrain / VisualMode / MenuContents / SettingsPageBG / DisplayButton";
		return false;
	}
	std::vector<Row> rows;
	{
		std::scoped_lock lock(g_mutex);
		rows = g_rows;
	}
	// (boton-aplicar 2) APLICAR as a copy of the page's DisplayAdjust, tried first on a scratch copy of the file: if it
	// is missing or its event list is not the expected one, APLICAR stays the row moved left / right.
	Node* da = Find(menu->kids, "DisplayAdjust");
	Node  tda;
	if (da != nullptr) tda = *da;
	if (g_apply_hook.load()) {
		std::string bad;
		if (da == nullptr) {
			bad = "no esta DisplayAdjust en la pagina Pantalla";
		} else {
			File   trial = f;
			Cloner tc {trial};
			Row    probe;
			probe.id     = "APLICAR";
			probe.button = true;
			Node scratch;
			if (!tc.Clone(tda, probe, scratch) || tc.button_msgs != 1) bad = "la lista de eventos de DisplayAdjust no es la esperada";
		}
		if (!bad.empty()) {
			g_apply_hook.store(false);
			std::printf("[menu-nativo] boton APLICAR: %s; queda la fila < APLICAR CAMBIOS >\n", bad.c_str());
			std::fflush(stdout);
		}
	}
	const Node tb = *fg, ti = *vm, tpage = *page, tbtn = *btn; // (copies: the tree grows below)
	Cloner     cl {f};
	int twins = 0;
	size_t guids = 0;
	for (int tab = 0; tab < kTabs; tab++) {
		// 1. this tab's rows (from the Display page's own FilmGrain / VisualMode: the same layout components)
		std::vector<Node> added;
		for (const auto& r: rows) {
			if (r.tab != tab) continue;
			Node n;
			if (!cl.Clone(AsButton(r) ? tda : r.is_bool ? tb : ti, r, n)) {
				*why = "no se pudo clonar " + r.id;
				return false;
			}
			added.push_back(std::move(n));
		}
		// 2. the tab: button + page, one GUID map (the button names the page's Scene by its GUID)
		const std::vector<std::pair<Bytes, Bytes>> strings = {{Str(kTabScene), Str(TabScene(tab))},
		                                                      {Str(kTabHeading), Str(TabHeadingKey(tab))},
		                                                      {Str(kTabTip), Str(TabTipKey(tab))}};
		std::vector<std::pair<Bytes, Bytes>> gmap;
		std::map<uint32_t, uint32_t>         cmap;
		const std::string                    bn = tab == 0 ? "PortButton3" : tab == 1 ? "PortButton" : "PortButton2", pn = "SettingsPageBG";
		CollectGuids(cl, tbtn, gmap);
		const size_t page_first = gmap.size();
		CollectGuids(cl, tpage, gmap);
		Node nbtn  = CopyTree(f, tbtn, strings, gmap, 0, cmap, Bytes(bn.begin(), bn.end()));
		Node npage = CopyTree(f, tpage, strings, gmap, page_first, cmap, Bytes(pn.begin(), pn.end()));
		Node* nmenu = nullptr;
		for (auto& k: npage.kids)
			if (NameIs(k, "MenuContents")) nmenu = &k;
		if (nmenu == nullptr) {
			*why = "la copia de la pagina no tiene MenuContents";
			return false;
		}
		nmenu->kids = std::move(added); // (its MenuList as the Display page's: no scroll switches)
		// 3. the menu's Scene learns the new page
		std::set<uint32_t> copies; // (the copies, and the originals the copied subtrees use)
		for (const auto& [o, nidx]: cmap) copies.insert(nidx), copies.insert(o);
		int tw = 0;
		for (uint32_t i = 0; i < f.comps.size(); i++) {
			if (copies.count(i) != 0) continue;
			bool names_old = false;
			for (const auto& [o, nw]: gmap)
				if (std::search(f.comps[i].second.begin(), f.comps[i].second.end(), o.begin(), o.end()) != f.comps[i].second.end()) names_old = true;
			if (!names_old) continue;
			if (!TwinTailEntries(f.comps[i].second, gmap, &tw)) {
				*why = "una referencia a la pestana Pantalla con otra forma (componente " + std::to_string(i) + ")";
				return false;
			}
		}
		if (tw == 0) {
			*why = "ninguna escena enlaza la pagina nueva";
			return false;
		}
		twins += tw;
		guids += gmap.size();
		// 4. into the tree: the button before Salir (ExitGameButton), the page after the last page
		Node* tabs  = Parent(f.nodes, Find(f.nodes, "DisplayButton"));
		Node* pages = Parent(f.nodes, Parent(f.nodes, Parent(f.nodes, Find(f.nodes, "FilmGrain"))));
		if (tabs == nullptr || pages == nullptr) {
			*why = "no estan SettingsButtonTabs / SettingsPages";
			return false;
		}
		auto at = tabs->kids.end();
		for (auto it = tabs->kids.begin(); it != tabs->kids.end(); ++it)
			if (NameIs(*it, "ExitGameButton")) at = it;
		tabs->kids.insert(at, std::move(nbtn));
		size_t last_page = 0;
		for (size_t i = 0; i < pages->kids.size(); i++)
			if (NameIs(pages->kids[i], "SettingsPageBG")) last_page = i + 1;
		pages->kids.insert(pages->kids.begin() + static_cast<std::ptrdiff_t>(last_page), std::move(npage));
	}
	*out = Write(f);
	File check;
	if (!Parse(*out, check)) {
		*why = "el resultado no se vuelve a leer";
		return false;
	}
	std::printf("[menu-nativo] pestanas REESCALADO, AJUSTES y EFECTOS: %zu entradas, %d enlaces de escena, %zu GUIDs nuevos, %d botones APLICAR\n", rows.size(), twins, guids,
	            cl.button_msgs);
	return true;
}

// ui.<lang>.ctxt with our captions, tooltips and option names appended (es / es-419: Spanish; else English).
inline std::vector<uint8_t> BuildCtxt(std::vector<uint8_t> in, bool spanish) {
	std::vector<Row> rows;
	{
		std::scoped_lock lock(g_mutex);
		rows = g_rows;
	}
	std::string add;
	if (!in.empty() && in.back() != '\n') add += '\n';
	// (12-11, el usuario) La ayuda del juego es UNA linea centrada abajo: si pasa de ~95 letras se sale del recuadro y tapa
	// el menu de la izquierda. Se corta en el ultimo final de frase que quepa (o en el ultimo espacio, con "...").
	const auto corta = [](const std::string& t) {
		constexpr size_t kMax = 95;
		size_t letras = 0, i = 0, frase = std::string::npos, espacio = std::string::npos;
		for (; i < t.size() && letras <= kMax; i++) {
			const unsigned char c = static_cast<unsigned char>(t[i]);
			if ((c & 0xC0) != 0x80) letras++; // (UTF-8: una letra por byte de inicio)
			if (letras > kMax) break;
			if (c == '.' && (i + 1 == t.size() || t[i + 1] == ' ')) frase = i + 1;
			if (c == ' ') espacio = i;
		}
		if (i >= t.size()) return t;
		if (frase != std::string::npos && frase >= 30) return t.substr(0, frase);
		return t.substr(0, espacio != std::string::npos ? espacio : i) + "...";
	};
	const auto line = [&](const std::string& key, const std::string& text0) {
		const std::string text = (key.rfind("SP_T_", 0) == 0 || key.rfind("SP_TAB_TT", 0) == 0) ? corta(text0) : text0;
		char h[16];
		std::snprintf(h, sizeof(h), "%08X", FnvUpper(key));
		add += key + ":" + h + "=" + text + "\n";
	};
	line(TabHeadingKey(0), spanish ? "REESCALADO" : "PC UPSCALING");
	// (boton-aplicar) The first row of each tab applies: moved left or right (a press of X cannot reach the port, see
	// kAplicar in port/ds-menu-nativo.inc).
	const bool btn = g_apply_hook.load(); // (boton-aplicar 2) X / Enter on APLICAR CAMBIOS
	line(TabTipKey(0), btn ? (spanish ? "Reescalador, calidad, resolución 3D, modelo DLSS y frame generation. Se aplican al pulsar \"APLICAR CAMBIOS\" (X / Enter)." : "Upscaler, quality, 3D resolution, DLSS model and frame generation. Applied when you press \"APPLY CHANGES\" (X / Enter).")
	                       : (spanish ? "Reescalador, calidad, resolución 3D, modelo DLSS y frame generation. Se aplican con la primera fila: izquierda o derecha en \"APLICAR CAMBIOS\"." : "Upscaler, quality, 3D resolution, DLSS model and frame generation. Applied with the first row: left or right on \"APPLY CHANGES\"."));
	line(TabHeadingKey(1), spanish ? "AJUSTES" : "PC SETTINGS");
	line(TabTipKey(1), btn ? (spanish ? "Ajustes gráficos del port. Se aplican al pulsar \"APLICAR CAMBIOS\" (X / Enter)." : "The port's graphics settings. Applied when you press \"APPLY CHANGES\" (X / Enter).")
	                       : (spanish ? "Ajustes gráficos del port. Se aplican con la primera fila: izquierda o derecha en \"APLICAR CAMBIOS\"." : "The port's graphics settings. Applied with the first row: left or right on \"APPLY CHANGES\"."));
	line(TabHeadingKey(2), spanish ? "EFECTOS" : "PC EFFECTS");
	line(TabTipKey(2), btn ? (spanish ? "Filtrado, nitidez y efectos del port. Se aplican al pulsar \"APLICAR CAMBIOS\" (X / Enter)." : "The port's filtering, sharpness and effects. Applied when you press \"APPLY CHANGES\" (X / Enter).")
	                       : (spanish ? "Filtrado, nitidez y efectos del port. Se aplican con la primera fila: izquierda o derecha en \"APLICAR CAMBIOS\"." : "The port's filtering, sharpness and effects. Applied with the first row: left or right on \"APPLY CHANGES\"."));
	std::set<std::string> said; // (the three APLICAR twins share their keys)
	for (const auto& r: rows) {
		if (r.button && said.insert(r.id).second) { // (boton-aplicar 2) the button's keys (DisplayAdjust's lengths), always
			line(EntryKeyAs(r, true), spanish ? "APLICAR CAMBIOS" : "APPLY CHANGES");
			line(TipKeyAs(r, true), spanish ? "Pulsa X / Enter: aplica de una vez los cambios pendientes de las pestañas del port, en el orden del lanzador." : "Press X / Enter: applies every pending change of the port's tabs at once, in the launcher's order.");
		}
		line(EntryKeyAs(r, false), spanish ? r.es : r.en);
		line(TipKeyAs(r, false), spanish ? r.tip_es : r.tip_en);
		for (size_t i = 0; i < r.opts.size(); i++) line(OptKey(r, i), spanish ? r.opts[i].first : r.opts[i].second);
	}
	in.insert(in.end(), add.begin(), add.end());
	return in;
}

// ---- File reads (kernel/fileSystem.cpp, libs/libAmpr.cpp) ----
namespace Detail {
inline std::string Lower(std::string s) {
	for (auto& c: s) c = static_cast<char>(c == '\\' ? '/' : (c >= 'A' && c <= 'Z' ? c + 32 : c));
	return s;
}
inline std::map<std::string, std::filesystem::path>& Cache() {
	static std::map<std::string, std::filesystem::path> m;
	return m;
}
inline std::mutex& CacheMutex() {
	static std::mutex m;
	return m;
}
} // namespace Detail

// The host file a read-only open of `real` should open instead (empty: `real` itself).
inline std::filesystem::path RedirectRead(const std::filesystem::path& real) {
	if (!g_on.load(std::memory_order_relaxed)) return {};
	const auto        u8   = real.generic_u8string();
	const std::string p    = Detail::Lower(std::string(u8.begin(), u8.end()));
	const bool        cgpr = p.size() > 32 && p.compare(p.size() - 32, 32, "ui/scripts/_cmn/uistartmenu.cgpr") == 0;
	const auto        cut  = p.rfind('/');
	const std::string base = cut == std::string::npos ? p : p.substr(cut + 1);
	const bool ctxt = !cgpr && p.find("text/common/_cmn/") != std::string::npos && base.rfind("ui.", 0) == 0 && base.size() > 8 &&
	                  base.compare(base.size() - 5, 5, ".ctxt") == 0 && base != "ui.global.ctxt";
	if (!cgpr && !ctxt) return {};
	std::scoped_lock lock(Detail::CacheMutex());
	if (auto it = Detail::Cache().find(p); it != Detail::Cache().end()) return it->second;
	std::filesystem::path out_path;
	std::vector<uint8_t>  in;
	{
		if (JuegoFs::InImage(real)) { // (exfat) the game from an image
			if (!JuegoFs::ReadImageFile(real, &in)) in.clear();
		} else {
			std::ifstream f(real, std::ios::binary);
			in.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
		}
	}
	std::vector<uint8_t> out;
	std::string          why;
	bool                 ok = !in.empty();
	if (ok && cgpr) ok = BuildCgpr(in, &out, &why);
	else if (ok) out = BuildCtxt(in, base == "ui.es.ctxt" || base == "ui.es-419.ctxt");
	if (ok) {
		std::error_code ec;
		const auto      dir = std::filesystem::temp_directory_path(ec) / "kyty-menu-nativo";
		std::filesystem::create_directories(dir, ec);
		// (A name of this run's own: the copy of an earlier game still open, or a read-only one, cannot stop this one.
		// Log 20261129-233749-270: "uistartmenu.cgpr: SIN cambios" with no reason, the .ctxt written: the old copy locked.)
		static const std::string run = std::to_string(static_cast<unsigned long long>(
		    std::chrono::steady_clock::now().time_since_epoch().count() & 0xffffffffffull));
		static bool cleaned = false; // (the copies of earlier runs: removed when they can be; a locked one stays)
		if (!cleaned) {
			cleaned = true;
			for (const auto& e: std::filesystem::directory_iterator(dir, ec))
				if (e.path().filename().string().rfind(run + "-", 0) != 0) std::filesystem::remove(e.path(), ec);
		}
		out_path = dir / (run + "-" + base);
		std::ofstream o(out_path, std::ios::binary | std::ios::trunc);
		o.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
		ok = o.good();
		if (!ok) why = "no se pudo escribir la copia en " + Detail::Lower(std::string(out_path.generic_u8string().begin(), out_path.generic_u8string().end()));
	}
	std::printf("[menu-nativo] %s: %s (%zu -> %zu bytes)%s%s\n", base.c_str(), ok ? "con las opciones del port" : "SIN cambios", in.size(),
	            ok ? out.size() : in.size(), why.empty() ? "" : ": ", why.c_str());
	std::fflush(stdout);
	if (!ok) out_path.clear();
	Detail::Cache()[p] = out_path;
	return out_path;
}
// A stat of `real`: the size of the copy a read would get (nothing: its own).
inline std::optional<uint64_t> RedirectedSize(const std::filesystem::path& real) {
	const auto p = RedirectRead(real);
	if (p.empty()) return std::nullopt;
	std::error_code ec;
	const auto      n = std::filesystem::file_size(p, ec);
	if (ec) return std::nullopt;
	return static_cast<uint64_t>(n);
}

// ---- The values (the port's present thread) ----
constexpr uint64_t kEboot = 0x900000000ull, kSettingsList = kEboot + 0x2f87a20ull;
struct Entry {
	uint32_t key = 0, sub = 0, value = 0;
};
// The game's settings object, or 0.
inline uint64_t Store() {
	uint64_t s = 0;
	if (!Libs::LibKernel::Memory::NativeGuardedRead(&s, reinterpret_cast<const void*>(kSettingsList), 8) || s < 0x10000 || s == kSettingsList) return 0;
	return s;
}
// One vector of S ({begin, end} at `off`): its entries (at most 4096).
inline bool Table(uint64_t s, uint32_t off, std::vector<Entry>* out) {
	out->clear();
	uint64_t be[2] {};
	if (!Libs::LibKernel::Memory::NativeGuardedRead(be, reinterpret_cast<const void*>(s + off), 16) || be[1] < be[0] ||
	    (be[1] - be[0]) % 12 != 0 || (be[1] - be[0]) / 12 > 4096)
		return false;
	out->resize(static_cast<size_t>((be[1] - be[0]) / 12));
	return out->empty() || Libs::LibKernel::Memory::NativeGuardedRead(out->data(), reinterpret_cast<const void*>(be[0]), be[1] - be[0]);
}

} // namespace MenuNativoUi
