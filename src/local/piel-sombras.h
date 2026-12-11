// (piel-sombras) Contrato entre el skinning nativo (rn-piel-pura / pielPura.inc) y las sombras nativas (rn-sombras-puras).
//
// [Ghidra] 0xabe120 (cola de 0x2f662a8+0x228ef8, llamada en 0xa16a68 desde 0xa16a20) corre en el hilo del juego ANTES de
// los jobs de las cascadas (0xa14cd0 -> 0xa16a20 frente a 0xa14d98 -> ... -> 0xa13e60). El compute de skinning del juego
// (0x9f8930 / 0x9f8b30, desde 0xabe910 / 0xabebf0) escribe la copia de vertices por fotograma de la submalla
// (sub+0x30 + k*0x60, tabla de V# en +0x58, posicion en +0x10) y queda en la DCB ANTES del ancla de la cascada.
//
// ORDEN: las sombras graban su lista en el hilo del juego (al volver de 0xa13e60) y la ejecutan en el ancla de la DCB; el
// skinning nativo se ejecuta cuando el emulador procesa esa DCB, DESPUES de grabar las sombras pero ANTES del ancla en la
// GPU (mismo orden de la DCB, barrera compute -> vertex de e69242027 al abrir la lista).
//
// (12-09f) VIA ELEGIDA (b): sin bufer propio ni segunda escritura. El destino del compute de skinning es el bufer REAL de
// la cache (ObtainBuffer de la base48 del V# de posicion = *(sub+0x30)+k*0x60 -> tabla +0x58 -> V# +0x10). Esa direccion
// es fija por (submalla, k) mientras viva la submalla (doble copia k = 0/1 que alterna), y el bufer de la cache que la
// cubre tambien, salvo que la cache lo borre/sustituya (DeleteBuffer: GC, JoinOverlap, defrag, spill). La sombra lee como
// vertex buffer la salida del compute de ESTE fotograma en ese mismo VkBuffer: no hay copia.
//  - Clave: base48 de la salida de posicion (identifica (sub, k); la misma de native/piel-pura-hecho.h).
//  - Alta (hilo de render, tras cada dispatch nativo): VkBuffer + offset de la cache para esa base.
//  - "Este fotograma": la sombra exige en el hilo del juego sello == fot (0x9f8930 encolo el compute de (sub, k) en ESTE
//    fotograma, antes del ancla) y aqui que el skinning nativo de esa base sea del fotograma de render actual o el
//    anterior (el compute nativo de este fotograma aun no se ha procesado cuando se graba la sombra).
//  - Ciclo de vida: BufferCache::DeleteBuffer llama a Muere(handle): ninguna sombra nueva lo coge. Las listas en vuelo lo
//    tienen fijado (Fijar/Soltar por handle, soltado en AlReciclar cuando la GPU acabo con la lista) y EraseRetired NO
//    destruye un VkBuffer fijado (Fijado(handle)): nunca un bufer liberado. Defrag y spill no mueven un bufer fijado.
//  - Pose de otro fotograma: solo si la cache sustituye el bufer entre la grabacion y el ancla (JoinOverlap del mismo
//    rango); Muere cuenta esos casos en `sustituidos` (log) para verlo.
#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <map>
#include <unordered_map>

#if !defined(VK_NULL_HANDLE)
#include <vulkan/vulkan.h>
#endif

namespace PielSombras {

struct Salida {
	VkBuffer     buf    = VK_NULL_HANDLE;
	VkDeviceSize offset = 0;
	uint64_t     bytes  = 0;
	uint32_t     stride = 12;
	uint64_t     fot    = 0; // fotograma de render (+1) del ultimo dispatch nativo
};

struct Tabla {
	std::mutex                             mx;
	std::map<uint64_t, Salida>             t;     // base48 de la salida de posicion -> salida (12-09l: ordenada, busqueda por RANGO)
	std::unordered_map<uint64_t, uint32_t> fijas; // VkBuffer -> listas de sombras en vuelo que lo leen
	std::unordered_map<uint64_t, uint32_t> usos;  // VkBuffer -> entradas de t que lo usan (Muere rapido)
	std::atomic<uint64_t>                  sustituidos {0};
	std::atomic<bool>                      hay_fijas {false};
	// (12-10b) bases que una sombra busco sin encontrarlas (base -> bytes): el hilo de render las resuelve con el bufer
	// REGISTRADO de la cache que cubre el rango (PielPuraNat::ResolverPedidas)
	std::unordered_map<uint64_t, uint64_t> pedidas;
	std::atomic<bool>                      hay_pedidas {false};
	std::atomic<uint64_t>                  resueltas {0}, no_resueltas {0};
};
inline Tabla& G() {
	static Tabla g;
	return g;
}
inline uint64_t H(VkBuffer b) { return reinterpret_cast<uint64_t>(b); }
inline void     QuitaUso(Tabla& g, VkBuffer b) {
	if (auto u = g.usos.find(H(b)); u != g.usos.end() && --u->second == 0) g.usos.erase(u);
}

// (skinning nativo, hilo de render) la salida de posicion `base` quedo escrita por el compute nativo en buf+offset.
inline void Alta(uint64_t base, uint64_t fot, VkBuffer buf, VkDeviceSize offset, uint64_t bytes, uint32_t stride) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	// (12-09l) entradas de OTRA base que pisan este rango: alias viejos de la misma memoria; fuera (la busqueda por rango
	// solo mira la anterior a la base pedida y no debe dar un VkBuffer de otra escritura)
	// (12-10z) un alias COHERENTE (mismo VkBuffer y mismo desplazamiento relativo: las mismas direcciones de la GPU en el
	// mismo sitio del mismo bufer) no es viejo: se queda. Antes se borraba y la pedida de otra base (escena: otro flujo;
	// sombras: la clave del V# de la tabla) y el Alta del compute se borraban una a otra cada fotograma -> 'sin salida en
	// piel-sombras' a ratos = alternancia skin_gpu.
	const auto coherente = [&](const std::map<uint64_t, Salida>::iterator& it) {
		return it->second.buf == buf && static_cast<int64_t>(it->first - base) == static_cast<int64_t>(it->second.offset - offset);
	};
	for (auto it = g.t.lower_bound(base); it != g.t.end() && it->first < base + bytes;) {
		if (it->first == base || coherente(it)) {
			++it;
			continue;
		}
		QuitaUso(g, it->second.buf);
		it = g.t.erase(it);
	}
	if (auto it = g.t.lower_bound(base); it != g.t.begin()) {
		--it;
		if (it->first + it->second.bytes > base && !coherente(it)) {
			QuitaUso(g, it->second.buf);
			g.t.erase(it);
		}
	}
	Salida&         s = g.t[base];
	if (s.buf != buf) {
		if (s.buf != VK_NULL_HANDLE) QuitaUso(g, s.buf);
		++g.usos[H(buf)];
	}
	s.buf = buf, s.offset = offset, s.bytes = bytes, s.stride = stride, s.fot = fot;
	if (g.t.size() > 32768) { // (submallas que ya no se dibujan: fuera las de hace > 64 fotogramas)
		for (auto it = g.t.begin(); it != g.t.end();) {
			if (it->second.fot + 64 < fot) {
				QuitaUso(g, it->second.buf);
				it = g.t.erase(it);
			} else {
				++it;
			}
		}
	}
}
// kSoloGpu (bit 63 de los bytes de la pedida): solo si el rango esta ESCRITO POR LA GPU en la cache (destino de la copia
// de la cola: con la rama de CPU de CopyLinear el bufer quedaria viejo frente a la RAM y el nativo no lo sube).
inline constexpr uint64_t kSoloGpu = uint64_t {1} << 63u;
inline std::atomic<uint64_t> g_repedidas {0}; // (12-10n) salidas re-pedidas al morir su VkBuffer
// (12-10za) kObtener (bit 62): re-pedida al MORIR su VkBuffer (GC / retiro / paso a RAM de la cache). Si ningun bufer
// registrado cubre ya el rango, ResolverPedidas hace ObtainBuffer(base, bytes) como el draw del juego (sube de la RAM lo que
// la cache descargo al retirarlo: la misma pose que veria el juego) en vez de esperar a que alguien lo vuelva a crear
// (hasta 8 fotogramas sin salida = la sombra caia al juego y quedaba fija: 166 claves en el log 20261210-092707-876).
inline constexpr uint64_t    kObtener = uint64_t {1} << 62u;
inline std::atomic<uint64_t> g_obtenidas {0};
// (BufferCache::DeleteBuffer, hilo de render) el VkBuffer deja de ser el de su rango: nadie mas lo coge.
inline void Muere(VkBuffer buf) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	if (g.usos.find(H(buf)) == g.usos.end()) return;
	g.usos.erase(H(buf));
	for (auto it = g.t.begin(); it != g.t.end();) {
		if (it->second.buf == buf) {
			// (12-10n) el rango sigue siendo la salida de skinning: se vuelve a pedir YA (ResolverPedidas, en el proximo
			// dispatch del hilo de render, publica el bufer de la cache que lo cubre ahora = el que lee el draw del juego).
			// Antes la sombra lo descubria al fallar ("sin salida en piel-sombras") y caia al juego 1-2 fotogramas: alternancia.
			if (g.pedidas.size() < 4096) {
				g.pedidas[it->first] = it->second.bytes | kObtener; // (12-10za: como el draw del juego; antes kSoloGpu)
				g.hay_pedidas.store(true, std::memory_order_release);
				g_repedidas.fetch_add(1, std::memory_order_relaxed);
			}
			it = g.t.erase(it);
		} else {
			++it;
		}
	}
	if (g.fijas.find(H(buf)) != g.fijas.end()) g.sustituidos.fetch_add(1, std::memory_order_relaxed);
}
// (12-10, BufferCache::JoinOverlap, hilo de render) el rango de `viejo` pasa a `nuevo` (desplazado `delta` bytes) con
// su contenido COPIADO (CopyFrom antes de DeleteBuffer): las salidas siguen validas en el nuevo VkBuffer, con la misma
// pose. Antes Muere las borraba y las submallas sin nuevo dispatch (seleccion de 0xabbc90) iban al juego para siempre.
inline std::atomic<uint64_t> g_traspasadas {0};
inline void Traspasa(VkBuffer viejo, VkBuffer nuevo, uint64_t delta) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	const auto      u = g.usos.find(H(viejo));
	if (u == g.usos.end() || nuevo == VK_NULL_HANDLE || nuevo == viejo) return;
	const uint32_t n = u->second;
	g.usos.erase(u);
	for (auto& [base, sal]: g.t)
		if (sal.buf == viejo) {
			sal.buf = nuevo, sal.offset += delta;
			g_traspasadas.fetch_add(1, std::memory_order_relaxed);
		}
	g.usos[H(nuevo)] += n;
}
// (rt4k B, BufferCache::Defragment, hilo de render) el bufer `viejo` [ini, fin) de la guest se mueve a `nuevo` (mismo rango,
// contenido COPIADO con CopyFrom antes de DeleteBuffer): sus salidas pasan al nuevo VkBuffer, como Traspasa. Sus claves
// son direcciones dentro de [ini, fin): se recorre solo ese tramo del mapa (sin tirones); si no aparecen todas las del
// contador de usos, recorrido completo. false (y nada cambia): fijado por una lista de sombras en vuelo -> no mover.
inline bool TraspasaMovido(VkBuffer viejo, VkBuffer nuevo, uint64_t ini, uint64_t fin) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	if (g.fijas.find(H(viejo)) != g.fijas.end()) return false;
	const auto u = g.usos.find(H(viejo));
	if (u == g.usos.end() || nuevo == VK_NULL_HANDLE || nuevo == viejo) return true;
	const uint32_t n     = u->second;
	uint32_t       hecho = 0;
	auto           it    = g.t.lower_bound(ini);
	if (it != g.t.begin()) --it; // (una salida que empieza antes: Contiene)
	for (; it != g.t.end() && it->first < fin; ++it)
		if (it->second.buf == viejo) it->second.buf = nuevo, hecho++;
	if (hecho < n)
		for (auto& [base, sal]: g.t)
			if (sal.buf == viejo) sal.buf = nuevo, hecho++;
	g_traspasadas.fetch_add(hecho, std::memory_order_relaxed);
	g.usos.erase(u);
	g.usos[H(nuevo)] += n;
	return true;
}
// (rt4k B) true: una lista de sombras en vuelo lo tiene fijado (sin tomar nada).
inline bool FijadoAhora(VkBuffer buf) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	return g.fijas.find(H(buf)) != g.fijas.end();
}
// (12-10b) saca las pedidas (hilo de render)
inline void TomarPedidas(std::unordered_map<uint64_t, uint64_t>& out) {
	Tabla& g = G();
	if (!g.hay_pedidas.load(std::memory_order_acquire)) return;
	std::lock_guard lk(g.mx);
	out.swap(g.pedidas);
	g.pedidas.clear();
	g.hay_pedidas.store(false, std::memory_order_release);
}
// (BufferCache: EraseRetired / defrag / spill) true: una lista de sombras en vuelo aun lo lee; no destruir ni mover.
inline bool Fijado(VkBuffer buf) {
	Tabla& g = G();
	if (!g.hay_fijas.load(std::memory_order_acquire)) return false;
	std::lock_guard lk(g.mx);
	return g.fijas.find(H(buf)) != g.fijas.end();
}
// (BufferCache: defrag / spill) true: salida de skinning que las sombras leen (o fijada): no moverla de VkBuffer, que el
// compute del fotograma siguiente escribiria en el nuevo y una lista ya grabada leeria el viejo (pose de otro fotograma).
inline bool Usado(VkBuffer buf) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	return g.usos.find(H(buf)) != g.usos.end() || g.fijas.find(H(buf)) != g.fijas.end();
}
// (sombras, hilo del juego) la salida de `base` (VkBuffer de la cache que escribe su compute de skinning); fija el VkBuffer.
// `ficha` para Soltar. (12-09j) `ventana`: fotogramas de render que puede tener el ultimo Alta (antes 1: fallaba por el k
// que alterna y el desfase juego/render; lo que asegura la pose es que el VkBuffer siga siendo el del rango: Muere).
enum class Por : uint8_t { Ok, Tabla, Vieja, Bytes, Alinea };
// (12-09l) CLAVE NORMALIZADA: la sombra lee el V# de la tabla del draw (*(sub+0x30)+k*0x60 -> +0x58 -> +0x10, Ghidra
// 0x9f80a0) y el compute escribe el V# de *(sub+0x38)+0x30+k*0x60 (Ghidra 0x9f8930): son dos estructuras distintas y su
// base48 puede no ser la misma aunque el rango de memoria si lo sea (log 20261209-202452: 1.552.724 "sin salida" con el
// skinning 93 % nativo). Se busca la salida cuyo RANGO [base, base+bytes) CONTIENE [vbase, vbase+bytes): mismas
// direcciones de la GPU = mismo VkBuffer y la misma pose que lee el draw del juego; offset = el de la salida + desfase.
inline std::map<uint64_t, Salida>::iterator Contiene(Tabla& g, uint64_t base, uint64_t bytes) {
	auto it = g.t.upper_bound(base);
	if (it == g.t.begin()) return g.t.end();
	--it;
	if (base - it->first + bytes <= it->second.bytes) return it;
	if (it->first == base) return it; // (misma base, salida corta: Por::Bytes)
	return g.t.end();
}
inline bool Buscar(uint64_t base, uint64_t fr, uint64_t bytes, VkBuffer& b, VkDeviceSize& o, uint64_t& ficha, uint64_t ventana = 1,
                   Por* por = nullptr) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	auto            it = Contiene(g, base, bytes);
	Por             r  = Por::Ok;
	const uint64_t  d  = it != g.t.end() ? base - it->first : 0;
	if (it == g.t.end() || it->second.fot == 0 || it->second.buf == VK_NULL_HANDLE || it->second.stride != 12) r = Por::Tabla;
	else if (it->second.fot + ventana < fr) r = Por::Vieja;
	else if (it->second.bytes < d + bytes) r = Por::Bytes;
	else if ((it->second.offset + d) % 4 != 0) r = Por::Alinea;
	if (por != nullptr) *por = r;
	if (r == Por::Tabla && it == g.t.end() && g.pedidas.size() < 4096) { // (12-10b) que el hilo de render la resuelva
		g.pedidas.emplace(base, bytes);
		g.hay_pedidas.store(true, std::memory_order_release);
	}
	// (12-10m) VIEJA: la entrada existe pero su ultimo Alta es de hace mas de `ventana` fotogramas (submalla quieta sin dispatch,
	// o un flujo que no es la posicion -tangente- que solo entro por una pedida y nadie renueva). Se vuelve a pedir el rango
	// ENTERO de la entrada (misma base y bytes: Alta no la recorta ni pisa a otras): el hilo de render la publica con el bufer
	// REGISTRADO de la cache que cubre el rango -el que lee el draw del juego, misma pose- y el fotograma de ahora.
	if (r == Por::Vieja && g.pedidas.size() < 4096) {
		g.pedidas[it->first] = std::max<uint64_t>(it->second.bytes, d + bytes);
		g.hay_pedidas.store(true, std::memory_order_release);
	}
	if (r != Por::Ok) return false;
	b = it->second.buf, o = it->second.offset + d, ficha = H(b);
	++g.fijas[ficha];
	g.hay_fijas.store(true, std::memory_order_release);
	return true;
}
// (12-10z, sombras, hilo del juego) que el rango quede publicado (bufer registrado de la cache que lo cubre, el que lee el
// draw del juego) aunque hoy se sirva de otra forma: el dia que falte esa otra via, ya esta en la tabla (sin un fotograma
// al juego). Solo pide si no esta.
inline void Asegurar(uint64_t base, uint64_t bytes) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	if (Contiene(g, base, bytes) != g.t.end() || g.pedidas.size() >= 4096) return;
	g.pedidas[base] = bytes | kSoloGpu;
	g.hay_pedidas.store(true, std::memory_order_release);
}
// (12-09j) true si `base` es salida de un compute de skinning conocida (para clasificar submallas sin bit de mascara).
// (12-09l) por rango, como Buscar.
inline bool Conocida(uint64_t base, uint64_t bytes = 12) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	return Contiene(g, base, bytes) != g.t.end();
}
// (12-09l, diagnostico) las salidas registradas mas cercanas por debajo y por encima de `base` (0 si no hay).
inline void Cercanas(uint64_t base, uint64_t& lo, uint64_t& lo_bytes, uint64_t& lo_fot, uint64_t& hi, uint64_t& hi_fot, size_t& n) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	lo = lo_bytes = lo_fot = hi = hi_fot = 0, n = g.t.size();
	auto it = g.t.upper_bound(base);
	if (it != g.t.end()) hi = it->first, hi_fot = it->second.fot;
	if (it != g.t.begin()) --it, lo = it->first, lo_bytes = it->second.bytes, lo_fot = it->second.fot;
}
// (12-10zd, hilo de render) fija un VkBuffer resuelto al ejecutar la lista (Soltar(H(buf)) al reciclarla).
inline uint64_t Fijar(VkBuffer buf) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	++g.fijas[H(buf)];
	g.hay_fijas.store(true, std::memory_order_release);
	return H(buf);
}
inline void Soltar(uint64_t ficha) {
	Tabla&          g = G();
	std::lock_guard lk(g.mx);
	if (auto it = g.fijas.find(ficha); it != g.fijas.end() && --it->second == 0) g.fijas.erase(it);
	if (g.fijas.empty()) g.hay_fijas.store(false, std::memory_order_release);
}

} // namespace PielSombras
