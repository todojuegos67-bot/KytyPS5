// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// "Demon's Souls" PC port: Boss Rush, the files' side (ds-bossrush.h).

#include "port/ds-bossrush.h"
#include "bossrush-soltar.h" // (BOSSRUSH-SOLTAR)
#include "libs/saveDataInfo.h" // (rando-partida) SaveRoot

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iterator>
#include <sstream>

namespace Port::BossRushFiles {

namespace fs = std::filesystem;

namespace {

std::string U8(const fs::path& p) {
	const auto s = p.u8string();
	return std::string(s.begin(), s.end());
}
fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string ReadAll(const fs::path& path) {
	std::ifstream in(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
uint32_t Fnv1a(const std::string& data) {
	uint32_t hash = 0x811c9dc5u;
	for (const char c: data) hash = (hash ^ static_cast<uint8_t>(c)) * 0x01000193u;
	return hash;
}
std::string Stamp() {
	const std::time_t now = std::time(nullptr);
	std::tm           local {};
#if defined(_WIN32)
	localtime_s(&local, &now);
#else
	localtime_r(&now, &local);
#endif
	char text[32] {};
	std::strftime(text, sizeof(text), "%Y%m%d-%H%M%S", &local);
	return text;
}
bool IsProfile(const fs::path& p) { return U8(p.filename()).find("PlayerProfile") != std::string::npos; }

} // namespace

fs::path MarkerFile(const fs::path& root) { return root / "_SaveData" / "port-bossrush.ini"; }

bool Read(const fs::path& root, Marker* m) {
	*m = Marker {};
	std::error_code ec;
	if (!fs::is_regular_file(MarkerFile(root), ec)) return false;
	std::istringstream in(ReadAll(MarkerFile(root)));
	std::string        line;
	const auto         list = [](const std::string& v) {
		std::vector<long long> out;
		std::istringstream     s(v);
		std::string            item;
		while (std::getline(s, item, ','))
			if (!item.empty()) out.push_back(std::stoll(item));
		return out;
	};
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		const auto eq = line.find('=');
		if (line.empty() || line[0] == ';' || eq == std::string::npos) continue;
		const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
		try {
			if (k == "estado") m->estado = v;
			else if (k == "copia") m->copia = v;
			else if (k == "titulo") m->titulo = v;
			else if (k == "derrotados") for (auto x: list(v)) m->derrotados.push_back(static_cast<uint32_t>(x));
			else if (k == "niveles") for (auto x: list(v)) m->niveles.push_back(static_cast<int>(x));
			else if (k == "dados") m->dados = v == "1";
			else if (k == "diferencias") m->diferencias = std::stoi(v);
			else if (k == "vivo" && (v == "_SaveData" || v == "_SaveData-trucos" || v == "_SaveData-randomizer")) m->vivo = v;
		} catch (...) {
		}
	}
	m->niveles.resize(m->derrotados.size(), 1);
	return !m->estado.empty();
}

bool Write(const fs::path& root, const Marker& m) {
	std::ostringstream o;
	o << "; Demon's Souls PC: Boss Rush. activo = la partida de _SaveData es la del Boss Rush (al arrancar se restaura la copia).\n"
	  << "; restaurado = partida devuelta a como estaba; faltan por dar las recompensas. No lo borres a mano.\n"
	  << "estado=" << m.estado << "\ncopia=" << m.copia << "\ntitulo=" << m.titulo << "\nderrotados=";
	for (size_t i = 0; i < m.derrotados.size(); i++) o << (i ? "," : "") << m.derrotados[i];
	o << "\nniveles=";
	for (size_t i = 0; i < m.niveles.size(); i++) o << (i ? "," : "") << m.niveles[i];
	o << "\ndados=" << (m.dados ? 1 : 0) << "\ndiferencias=" << m.diferencias << "\nvivo=" << m.vivo << "\n";
	const fs::path file = MarkerFile(root);
	fs::path       tmp  = file;
	tmp += ".tmp";
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out) return false;
		out << o.str();
		out.flush();
		if (!out) return false;
	}
	std::error_code ec;
	fs::rename(tmp, file, ec);
	if (ec) fs::remove(tmp, ec);
	return !ec;
}

bool Begin(const fs::path& root, const std::string& title, const std::vector<uint8_t>& flags, std::string* where, std::string* err) {
	std::error_code ec;
	const fs::path  src = root / Libs::SaveData::SaveRoot(); // (rando-partida) the save in use
	if (title.empty() || !fs::is_directory(src / P(title), ec)) {
		*err = "no hay partida guardada";
		return false;
	}
	const fs::path dir  = root / "_SaveData-copias";
	const fs::path done = dir / ("BossRush-" + Stamp());
	fs::path       tmp  = done;
	tmp += ".tmp";
	fs::create_directories(tmp, ec);
	// Everything but the emulator's own rolling backups (.kyty-backup) and the port's ini files.
	for (const auto& e: fs::directory_iterator(src, ec)) {
		const std::string n = U8(e.path().filename());
		if (n == ".kyty-backup" || n.rfind("port-", 0) == 0) continue;
		fs::copy(e.path(), tmp / e.path().filename(), fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
		if (ec) break;
	}
	if (!ec && !flags.empty()) {
		std::ofstream out(tmp / "banderas.bin", std::ios::binary | std::ios::trunc);
		out.write(reinterpret_cast<const char*>(flags.data()), static_cast<std::streamsize>(flags.size()));
		if (!out) ec = std::make_error_code(std::errc::io_error);
	}
	// The copy must equal the live saves now (a save written during the copy would make it torn: refused).
	for (const auto& e: fs::directory_iterator(src / P(title), ec)) {
		if (ec || !e.is_directory()) continue;
		const fs::path live = e.path() / "USR-DATA", copy = tmp / P(title) / e.path().filename() / "USR-DATA";
		std::error_code e2;
		if (fs::is_regular_file(live, e2) && Fnv1a(ReadAll(live)) != Fnv1a(ReadAll(copy))) {
			*err = "la partida cambió mientras se copiaba (el juego estaba guardando); prueba otra vez";
			fs::remove_all(tmp, ec);
			return false;
		}
	}
	if (ec) {
		*err = "la copia de _SaveData falló: " + ec.message();
		fs::remove_all(tmp, ec);
		return false;
	}
	fs::rename(tmp, done, ec);
	if (ec) {
		*err = "la copia de _SaveData falló: " + ec.message();
		fs::remove_all(tmp, ec);
		return false;
	}
	{ // the Boss Rush copies: the newest 5 kept (names sort by time)
		std::vector<fs::path> copies;
		for (const auto& e: fs::directory_iterator(dir, ec))
			if (const std::string n = U8(e.path().filename()); n.rfind("BossRush-", 0) == 0 && n.find(".tmp") == std::string::npos) copies.push_back(e.path());
		std::sort(copies.begin(), copies.end());
		while (copies.size() > 5) {
			fs::remove_all(copies.front(), ec);
			copies.erase(copies.begin());
		}
		ec.clear();
	}
	Marker m;
	m.estado = "activo";
	m.copia  = U8(fs::absolute(done, ec));
	m.titulo = title;
	m.vivo   = Libs::SaveData::SaveRoot();
	if (!Write(root, m)) {
		*err = "no se pudo escribir _SaveData\\port-bossrush.ini";
		return false;
	}
	*where = m.copia;
	std::printf("[bossrush] copia de seguridad: %s (banderas %zu bytes); marca activo\n", m.copia.c_str(), flags.size());
	std::fflush(stdout);
	return true;
}

bool AddDefeated(const fs::path& root, uint32_t flag, int tier) {
	Marker m;
	if (!Read(root, &m) || m.estado != "activo") return false;
	for (const auto f: m.derrotados)
		if (f == flag) return true; // (once per rush)
	m.derrotados.push_back(flag);
	m.niveles.push_back(tier);
	return Write(root, m);
}

bool RestoreNow(const fs::path& root, std::string* err) {
	Marker m;
	if (!Read(root, &m)) {
		*err = "sin marca de Boss Rush";
		return false;
	}
	std::error_code ec;
	const fs::path  copy = P(m.copia), live = root / P(m.vivo); // (rando-partida)
	if (m.titulo.empty() || !fs::is_directory(copy / P(m.titulo), ec)) {
		*err = "no se encuentra la copia " + m.copia;
		return false;
	}
	int restored = 0;
	for (const auto& e: fs::directory_iterator(copy / P(m.titulo), ec)) {
		if (!e.is_directory() || U8(e.path().filename()).find(".bossrush-") != std::string::npos) continue; // every save slot (the character and the system)
		const fs::path dst = live / P(m.titulo) / e.path().filename();
		fs::path       tmp = dst, old = dst;
		tmp += ".bossrush-tmp";
		old += ".bossrush-old";
		std::error_code e2;
		fs::remove_all(tmp, e2);
		fs::remove_all(old, e2);
		fs::copy(e.path(), tmp, fs::copy_options::recursive, e2);
		if (e2 || Fnv1a(ReadAll(tmp / "USR-DATA")) != Fnv1a(ReadAll(e.path() / "USR-DATA"))) { // (no USR-DATA: both empty)
			*err = "copia de " + U8(e.path().filename()) + " fallida" + (e2 ? ": " + e2.message() : "");
			fs::remove_all(tmp, e2);
			return false;
		}
		if (fs::exists(dst, e2)) fs::rename(dst, old, e2);
		if (e2) {
			*err = "no se pudo apartar " + U8(dst) + ": " + e2.message();
			fs::remove_all(tmp, e2);
			return false;
		}
		fs::rename(tmp, dst, e2);
		if (e2) { // put the rush's one back where it was: the marker stays activo, the next start retries
			std::error_code e3;
			fs::rename(old, dst, e3);
			*err = "no se pudo poner " + U8(dst) + ": " + e2.message();
			return false;
		}
		fs::remove_all(old, e2);
		// The save list's texts of that slot (.kyty-param), if the copy has them.
		const fs::path param = copy / ".kyty-param" / P(m.titulo) / (U8(e.path().filename()) + ".param");
		if (fs::is_regular_file(param, e2))
			fs::copy_file(param, live / ".kyty-param" / P(m.titulo) / param.filename(), fs::copy_options::overwrite_existing, e2);
		// Check: byte for byte.
		if (Fnv1a(ReadAll(dst / "USR-DATA")) != Fnv1a(ReadAll(e.path() / "USR-DATA"))) {
			*err = "la partida restaurada no coincide con la copia (" + U8(e.path().filename()) + ")";
			return false;
		}
		if (IsProfile(e.path())) restored++;
	}
	if (restored == 0) {
		*err = "la copia no tiene ninguna partida de personaje";
		return false;
	}
	m.estado = "restaurado";
	if (!Write(root, m)) {
		*err = "no se pudo escribir la marca";
		return false;
	}
	std::printf("[bossrush] partida restaurada desde %s (todas las ranuras; %d personaje(s), comprobados byte a byte); recompensas pendientes: %zu jefe(s)\n",
	            m.copia.c_str(), restored, m.derrotados.size());
	std::fflush(stdout);
	return true;
}

std::vector<uint8_t> EntryFlags(const Marker& m) {
	const std::string s = ReadAll(P(m.copia) / "banderas.bin");
	return {s.begin(), s.end()};
}

void RecoverAtStart(const fs::path& root) {
	std::error_code ec0; // (bossrush2) the save sandbox of a rush left open: thrown away (never part of the saves)
	if (fs::remove_all(root / "_SaveData-bossrush", ec0) > 0) std::printf("[bossrush] guardados desviados de un Boss Rush anterior descartados (_SaveData-bossrush)\n");
	Marker m;
	if (!Read(root, &m) || m.estado != "activo") return;
	std::string err;
	if (RestoreNow(root, &err)) std::printf("[bossrush] el Boss Rush quedo abierto (cierre o fallo del juego): partida restaurada antes de arrancar\n");
	else std::printf("[bossrush] AVISO: el Boss Rush quedo abierto y NO se pudo restaurar la copia (%s): copia en %s\n", err.c_str(), m.copia.c_str());
	std::fflush(stdout);
}

void Finish(const fs::path& root) {
	std::error_code ec;
	fs::path        done = MarkerFile(root);
	done += ".hecho";
	fs::remove(done, ec);
	fs::rename(MarkerFile(root), done, ec);
}

fs::path CompletedFile(const fs::path& root) { return root / "_SaveData" / "port-bossrush-completados.ini"; }

std::vector<uint32_t> ReadCompleted(const fs::path& root) {
	std::vector<uint32_t> out;
	std::istringstream    in(ReadAll(CompletedFile(root)));
	std::string           line;
	while (std::getline(in, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.rfind("completados=", 0) != 0) continue;
		std::istringstream s(line.substr(12));
		std::string        item;
		while (std::getline(s, item, ',')) {
			try {
				if (item.empty()) continue;
				const auto v = static_cast<uint32_t>(std::stoul(item));
				if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
			} catch (...) {
			}
		}
	}
	return out;
}

bool AddCompleted(const fs::path& root, uint32_t flag, bool* added) {
	auto list = ReadCompleted(root);
	if (added != nullptr) *added = false;
	if (std::find(list.begin(), list.end(), flag) != list.end()) return true;
	list.push_back(flag);
	std::ostringstream o;
	o << "; Demon's Souls PC: jefes completados en el Boss Rush (banderas de jefe derrotado). Fuera de la partida del juego.\n"
	  << "; Borrarlo pone a cero la lista del Boss Rush (el trofeo ya ganado se queda).\ncompletados=";
	for (size_t i = 0; i < list.size(); i++) o << (i ? "," : "") << list[i];
	o << "\n";
	std::error_code ec;
	const fs::path  file = CompletedFile(root);
	fs::create_directories(file.parent_path(), ec);
	fs::path tmp = file;
	tmp += ".tmp";
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out) return false;
		out << o.str();
		out.flush();
		if (!out) return false;
	}
	ec.clear();
	fs::rename(tmp, file, ec);
	if (ec) {
		fs::remove(tmp, ec);
		return false;
	}
	if (added != nullptr) *added = true;
	return true;
}

} // namespace Port::BossRushFiles
