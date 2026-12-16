// (kyty-base-multihilo, paso 2, docs §29) Modelo de los PreparedBindings en T: prueba mt/bindingsT.h::Compone (el MISMO
// codigo que usa descriptors.cpp) contra una "serie" que resuelve creando lo que falta y publica lo resuelto, como
// ResolveTexture / NativeSampler (+DescMtPublishSampler) / FindBuffer / RebindBuffers.
// Propiedad: si Compone devuelve Ok, el resultado es EXACTAMENTE el que la serie da para esa draw, siempre que entre la
// composicion T y la serie no haya cambiado nada (retirar imagen, borrar bufer). Con hilos (T compone por delante, como
// el hilo de la foto) la misma propiedad con el contador de cambios, y TSan.
// Controles (cada uno debe dar diferencias): textura sin mirar la epoca, decision de sampler sin las imagenes en la
// clave, desplazamiento empaquetado mal, bufer borrado aceptado, palabras de bufer sin escribir; con TSan: tabla sin
// atomicos.
// uso: g++ -std=c++20 -O2 -pthread -I src tests/BindingsTSim.cpp -o /tmp/bindt && /tmp/bindt 1000000 3
#include "graphics/guest_gpu/mt/bindingsT.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

namespace {
using namespace Libs::Graphics::Mt;

constexpr uint32_t NTex = 128, NSmp = 512, NBuf = 64;

// (log 20261216-011931) La vista la crea la M (AcquireImages) despues; T da id y rango de vista. `vista` no se compara
// salvo en el control `con_vista` (lo que hacia d48498552: 167 987 diferencias).
struct Img {
	uint32_t id = 0, rango = 0, vista = 0;
};
struct Src {
	uint64_t address = 0, size = 0;
	uint32_t id = 0;
	bool operator==(const Src&) const = default;
};
struct Vista {
	uint64_t buffer = 0, offset = 0, range = 0;
	bool operator==(const Vista&) const = default;
};
struct Prep {
	std::vector<Img>      images;
	std::vector<uint64_t> samplers;
	std::vector<Src>      buffer_sources;
	std::vector<Vista>    buffers;
	std::vector<uint32_t> shader_data;
	bool con_vista = false;
	bool operator==(const Prep& b) const {
		if (images.size() != b.images.size()) return false;
		for (size_t i = 0; i < images.size(); ++i)
			if (images[i].id != b.images[i].id || images[i].rango != b.images[i].rango || (con_vista && images[i].vista != b.images[i].vista))
				return false;
		return samplers == b.samplers && buffer_sources == b.buffer_sources && buffers == b.buffers && shader_data == b.shader_data;
	}
};
struct Draw {
	std::vector<uint32_t> tex, smp, ud;
	std::vector<uint64_t> buf; // direccion
	std::vector<uint64_t> tam; // 256 / 0x3000 (<= 16 KiB) / 0x10000
	std::vector<bool>     sucio; // (la CPU lo ensucio: lo decide la serie al resolver)
	std::vector<bool>     fmt; // con formato (texel): ObtainBuffer no prueba los caminos nativos
};

struct Opc {
	bool sin_epoca = false, sampler_sin_imagenes = false, desp_mal = false, bufer_borrado = false, sin_palabras = false;
	bool tabla_plana = false;
	bool con_vista = false;   // (control, log 20261216-011931: comparar la vista que pone la M)
	bool sin_nativo = false;
	bool sin_subida = false;
	bool m_ignora_sucio = false;     // (control d5: la M no mira si esta sucio: siempre la cache)
	bool anillo_sin_avance = false;  // (control d5: la reserva no avanza: huecos solapados)
	bool lleno_ignorado = false;     // (control d5: sin sitio y se da igual un hueco fuera del anillo)
	bool reutiliza_sin_esperar = false; // (control d5, hilos: el anillo vuelve al principio sin esperar a la M)
	uint64_t cap_anillo = uint64_t {1} << 20u;  // (control, log 20261216-015835: componer V# de lectura <= 16 KiB)  // (control, log 20261216-011931: componer V# que la serie toma de MallaNativa/FrameNativo2)
};

// Lo publicado por la serie (cualquier hilo lo lee). Una entrada de 64 bits: atomica (o plana en el control de TSan).
struct Tabla {
	std::array<std::atomic<uint64_t>, NTex> tex {};   // (valor << 32) | id
	std::array<std::atomic<uint32_t>, NTex> epoca {}; // la epoca viva de cada textura (sube al retirarla)
	std::array<std::atomic<uint64_t>, NTex> tex_epoca {};
	std::array<std::atomic<uint64_t>, NSmp> smp {};   // clave -> decision (clave << 8 | decision | 0x80)
	std::array<std::atomic<uint64_t>, NBuf> buf {};   // id << 1 | vivo
	uint64_t plano[NTex] {};
	std::atomic<uint64_t> cambios {0};
};

// Lo que la serie haria: resolver creando (y publicando).
inline bool Nativa(uint64_t a) { return a != 0 && (a / 4096u) % 10u == 0; } // (bloque de malla / arena importado)
struct Serie {
	Tabla&      t;
	const Opc&  o;
	uint32_t    sig_id = 1;
	uint32_t    sig_buf = 1;
	std::array<std::pair<uint32_t, uint32_t>, 1024> viva {};
	uint64_t    subida = 0;
	Img Textura(uint32_t v) {
		const uint32_t k = v % NTex;
		const uint32_t ep = t.epoca[k].load(std::memory_order_acquire);
		// (la cache de texturas de verdad: v -> imagen viva; la tabla publicada es solo una cache de lo resuelto, con huecos
		// compartidos: que otro T# ocupe el hueco no crea otra imagen)
		auto& [vid, vep] = viva[v % 1024u];
		const uint32_t id = vid != 0 && vep == ep ? vid : sig_id++;
		vid = id, vep = ep;
		t.tex_epoca[k].store(ep, std::memory_order_relaxed);
		t.tex[k].store((uint64_t {v} << 32u) | id, std::memory_order_release);
		if (o.tabla_plana) t.plano[k] = (uint64_t {v} << 32u) | id;
		return {id, v % 5u, 0};
	}
	static uint64_t ClaveSmp(uint32_t v, const std::vector<Img>& im, bool con_imagenes) {
		uint64_t h = v * 0x9e3779b97f4a7c15ull;
		if (con_imagenes)
			for (const auto& i: im) h = (h ^ i.id) * 0x100000001b3ull;
		return h & 0xffffffffffull;
	}
	uint64_t Sampler(uint32_t v, const std::vector<Img>& im) {
		const uint32_t dec = (im.empty() ? 0u : im[0].id & 3u); // (LOD bias / AF: dependen de las imagenes)
		const uint64_t c   = ClaveSmp(v, im, true);
		t.smp[c % NSmp].store((c << 8u) | 0x80u | dec, std::memory_order_release);
		return (uint64_t {v} << 4u) | dec;
	}
	uint32_t BuferId(uint64_t a) {
		const uint32_t k = static_cast<uint32_t>(a / 4096u) % NBuf;
		const uint64_t e = t.buf[k].load(std::memory_order_acquire);
		if ((e & 1u) != 0) return static_cast<uint32_t>(e >> 1u);
		const uint32_t id = sig_buf++;
		t.buf[k].store((uint64_t {id} << 1u) | 1u, std::memory_order_release);
		return id;
	}
	Prep Resuelve(const Draw& d) {
		Prep p;
		for (const auto v: d.tex) p.images.push_back(Textura(v));
		p.con_vista = o.con_vista;
		for (const auto v: d.smp) p.samplers.push_back(Sampler(v, p.images));
		p.shader_data = d.ud;
		p.shader_data.resize(d.ud.size() + 2 + d.buf.size()); // (desplazamientos: (nb+3)/4 = 2 palabras para nb <= 8)
		const size_t mo = d.ud.size();
		for (size_t i = 0; i < d.buf.size(); ++i) {
			const uint64_t a = d.buf[i];
			if (a == 0) {
				p.buffer_sources.push_back({});
			} else {
				p.buffer_sources.push_back({a, d.tam[i], BuferId(a)});
			}
		}
		for (size_t i = 0; i < d.buf.size(); ++i) {
			const auto&    s    = p.buffer_sources[i];
			uint32_t desp = static_cast<uint32_t>(s.address % 64u);
			// (ObtainBuffer, en su orden: MallaNativa::Lookup / FrameNativo2Obtain (sin formato), luego la copia de un rango
			// pequeno sucio al bufer de subida de shaders: desplazamiento alineado, ajuste 0)
			if (Nativa(s.address) && !d.fmt[i])
				p.buffers.push_back(Vista {0xabc000000ull + s.address / 4096u, s.address % 4096u - desp, s.size + desp});
			else if (s.address != 0 && s.size <= 0x4000u && d.sucio[i])
				desp = 0, p.buffers.push_back(Vista {0x5b0000000ull, (subida += 0x3100u), s.size});
			else
				p.buffers.push_back(s.address == 0 ? Vista {1, 0, 16} : Vista {uint64_t {s.id} * 1000u, s.address - desp, s.size + desp});
			p.shader_data[mo + i / 4u] |= desp << ((i % 4u) * 8u);
		}
		for (size_t i = 0; i < d.buf.size(); ++i) p.shader_data[mo + 2 + i] = static_cast<uint32_t>(d.buf[i] * 3u);
		for (auto& im: p.images) im.vista = im.id * 7u + 1u; // (RebindImages/AcquireImages: FindTexture crea la vista, M)
		return p;
	}
};

// La Fuente T (solo aciertos de lo publicado), con los controles.
struct FuenteT {
	const Draw& d;
	Tabla&      t;
	const Opc&  o;
	BindingsT::AnilloT*                 anillo = nullptr;
	std::vector<BindingsT::Pendiente>*  pend   = nullptr;
	bool Pequeno(uint32_t, const Src& s) const { return anillo != nullptr && !o.sin_subida && s.address != 0 && s.size <= 0x4000u; }
	bool Reserva(uint32_t i, const Src& s, Vista& v) const {
		uint64_t off = 0;
		const uint64_t marca = anillo->Marca();
		if (!anillo->Reserva(s.size, 64, off)) {
			if (!o.lleno_ignorado) return false;
			off = anillo->Marca() + (uint64_t {1} << 40u); // (fuera del anillo)
		}
		if (o.anillo_sin_avance) anillo->Vuelve(marca);
		v = Vista {0xa0000000ull, off, s.size};
		pend->push_back({i, s.address, s.size, off});
		return true;
	}
	uint32_t    NumImagenes() const { return static_cast<uint32_t>(d.tex.size()); }
	uint32_t    NumSamplers() const { return static_cast<uint32_t>(d.smp.size()); }
	uint32_t    NumBuferes() const { return static_cast<uint32_t>(d.buf.size()); }
	bool        Imagen(uint32_t i, Img& out) const {
        const uint32_t v = d.tex[i], k = v % NTex;
        const uint64_t e = o.tabla_plana ? t.plano[k] : t.tex[k].load(std::memory_order_acquire);
        if ((e >> 32u) != v || (e & 0xffffffffu) == 0) return false;
        if (!o.sin_epoca && t.tex_epoca[k].load(std::memory_order_acquire) != t.epoca[k].load(std::memory_order_acquire)) return false;
        out = {static_cast<uint32_t>(e), v % 5u, 0}; // (lo publicado: sin vista)
        return true;
	}
	bool Sampler(uint32_t i, const Prep& p, uint64_t& out) const {
		const uint64_t c = Serie::ClaveSmp(d.smp[i], p.images, !o.sampler_sin_imagenes);
		const uint64_t e = t.smp[c % NSmp].load(std::memory_order_acquire);
		if ((e & 0x80u) == 0 || (e >> 8u) != c) return false;
		out = (uint64_t {d.smp[i]} << 4u) | (e & 3u);
		return true;
	}
	void Datos(Prep& p) const {
		p.shader_data = d.ud;
		p.shader_data.resize(d.ud.size() + 2 + d.buf.size()); // (desplazamientos: (nb+3)/4 = 2 palabras para nb <= 8)
	}
	bool FuenteBufer(uint32_t i, Src& s) const {
		const uint64_t a = d.buf[i];
		if (a == 0) return s = {}, true;
		const uint64_t e = t.buf[static_cast<uint32_t>(a / 4096u) % NBuf].load(std::memory_order_acquire);
		if ((e & 1u) == 0 && !(o.bufer_borrado && (e >> 1u) != 0)) return false;
		s = {a, d.tam[i], static_cast<uint32_t>(e >> 1u)};
		return true;
	}
	// Como descriptors.cpp: con MallaNativa/FrameNativo2 encendidos, todo V# de solo lectura sin formato puede ir por ellos.
	bool Nativo(uint32_t i, const Src& s) const { return !o.sin_nativo && s.address != 0 && !d.fmt[i]; }
	bool Bufer(uint32_t, const Src& s, Vista& v, uint32_t& desp) const {
		if (!o.sin_subida && s.address != 0 && s.size <= 0x4000u) return false; // (descriptors.cpp: detalle 5)
		desp = static_cast<uint32_t>(s.address % 64u);
		v    = s.address == 0 ? Vista {1, 0, 16} : Vista {uint64_t {s.id} * 1000u, s.address - desp, s.size + desp};
		return true;
	}
	void Desplazamiento(Prep& p, uint32_t i, uint32_t desp) const {
		p.shader_data[d.ud.size() + i / 4u] |= desp << ((i % 4u) * (o.desp_mal ? 4u : 8u));
	}
	void Palabras(Prep& p) const {
		if (o.sin_palabras) return;
		for (size_t i = 0; i < d.buf.size(); ++i) p.shader_data[d.ud.size() + 2 + i] = static_cast<uint32_t>(d.buf[i] * 3u);
	}
};

Draw Genera(std::mt19937_64& r) {
	Draw d;
	const uint32_t nt = r() % 6, ns = r() % 4, nu = 1 + r() % 8, nb = r() % 7;
	for (uint32_t i = 0; i < nt; ++i) d.tex.push_back(1 + static_cast<uint32_t>(r() % 160));
	for (uint32_t i = 0; i < ns; ++i) d.smp.push_back(1 + static_cast<uint32_t>(r() % 40));
	for (uint32_t i = 0; i < nu; ++i) d.ud.push_back(static_cast<uint32_t>(r()));
	for (uint32_t i = 0; i < nb; ++i) d.buf.push_back(r() % 9 == 0 ? 0 : 4096u * (1 + r() % 200) + r() % 4096u), d.fmt.push_back(r() % 2 == 0), d.tam.push_back(r() % 3 == 0 ? 0x3000u : r() % 2 == 0 ? 256u : 0x10000u), d.sucio.push_back(r() % 3 == 0);
	return d;
}

// Cambios de la serie entre draws: retirar una textura (sube su epoca), borrar un bufer.
void Cambia(std::mt19937_64& r, Tabla& t, uint32_t raro = 1) {
	if (raro > 1 && r() % raro != 0) return;
	if (r() % 4 == 0) t.epoca[r() % NTex].fetch_add(1, std::memory_order_release), t.cambios.fetch_add(1, std::memory_order_release);
	if (r() % 6 == 0) {
		auto& b = t.buf[r() % NBuf];
		b.store(b.load(std::memory_order_relaxed) & ~uint64_t {1}, std::memory_order_release);
		t.cambios.fetch_add(1, std::memory_order_release);
	}
}

inline uint32_t Firma(uint64_t dir) { return static_cast<uint32_t>(dir * 0x9e3779b1u) | 1u; }
// La M del modelo (descriptors.cpp VerificaBindingsT: Mf), con el anillo de T.
struct MSim {
	const Draw&           d;
	const Opc&            o;
	uint8_t*              mem;
	uint64_t              cap;
	std::vector<uint8_t>& copiados;
	bool Sucio(const BindingsT::Pendiente& p) const { return !o.m_ignora_sucio && d.sucio[p.i]; }
	bool Copia(const BindingsT::Pendiente& p) {
		if (p.off + 4 > cap) return copiados[p.i] = 2, true; // (fuera del anillo: se marca invalido)
		const uint32_t f = Firma(p.dir);
		std::memcpy(mem + p.off, &f, 4);
		copiados[p.i] = 1;
		return true;
	}
	bool Cache(uint32_t, const Src& s, Vista& v, uint32_t& desp) const {
		desp = static_cast<uint32_t>(s.address % 64u);
		v    = Vista {uint64_t {s.id} * 1000u, s.address - desp, s.size + desp};
		return true;
	}
	void ReponeDesp(Prep& p, uint32_t i, uint32_t desp) const {
		auto& w = p.shader_data[d.ud.size() + i / 4u];
		w       = (w & ~(0xffu << ((i % 4u) * 8u))) | (desp << ((i % 4u) * 8u));
	}
};
// M + comparacion: true = igual a la serie.
bool MaterializaYCompara(const Draw& d, const Opc& o, uint8_t* mem, uint64_t cap, const std::vector<BindingsT::Pendiente>& pend,
                         Prep& pt, const Prep& ps) {
	std::vector<uint8_t> copiados(pt.buffers.size(), 0);
	MSim m {d, o, mem, cap, copiados};
	if (!BindingsT::MaterializaSubidas(m, std::span<const BindingsT::Pendiente>(pend), pt)) return false;
	for (const auto& p: pend) // (cada hueco copiado tiene SUS bytes: un hueco solapado o reutilizado se pisa)
		if (copiados[p.i] == 1) {
			uint32_t f = 0;
			std::memcpy(&f, mem + p.off, 4);
			if (f != Firma(p.dir)) return false;
		}
	for (size_t i = 0; i < copiados.size(); ++i)
		if (copiados[i] != 0) {
			if (copiados[i] == 2 || ps.buffers[i].buffer != 0x5b0000000ull || ps.buffers[i].range != pt.buffers[i].range) return false;
			pt.buffers[i] = ps.buffers[i]; // (la misma copia de los mismos bytes, en el anillo en vez del bufer de subida)
		}
	if (std::getenv("BDBG") != nullptr && !(pt == ps)) {
		static int n = 0;
		if (n++ < 3) {
			std::printf("DIF: imgs %d smp %d src %d buf %d sd %d\n", int(pt.images.size()==ps.images.size()), int(pt.samplers == ps.samplers), int(pt.buffer_sources == ps.buffer_sources), int(pt.buffers == ps.buffers), int(pt.shader_data == ps.shader_data));
			for (size_t i = 0; i < pt.buffers.size(); ++i) std::printf("  b%zu T %llx+%llx/%llx S %llx+%llx/%llx tam %llu sucio %d fmt %d cop %d\n", i, (unsigned long long)pt.buffers[i].buffer, (unsigned long long)pt.buffers[i].offset, (unsigned long long)pt.buffers[i].range, (unsigned long long)ps.buffers[i].buffer, (unsigned long long)ps.buffers[i].offset, (unsigned long long)ps.buffers[i].range, (unsigned long long)ps.buffer_sources[i].size, int(d.sucio[i]), int(d.fmt[i]), 0);
			for (size_t i = 0; i < pt.shader_data.size(); ++i) if (pt.shader_data[i] != ps.shader_data[i]) std::printf("  sd%zu %x %x\n", i, pt.shader_data[i], ps.shader_data[i]);
		}
	}
	return pt == ps;
}

// (determinista) Cada draw: 3 V# de 0x3000, sucios, sin formato pero fuera de los bloques nativos. Anillo de 96 KiB (8 V#):
// da la vuelta cada 2-3 draws; la "GPU" lee los huecos de la draw k cuando se materializa la k+8.
uint64_t HuecoReutilizado(uint64_t n, bool control) {
	Opc o;
	o.cap_anillo = 0x18000;
	o.reutiliza_sin_esperar = control;
	Tabla t;
	Serie s {t, o};
	std::vector<uint8_t> mem(o.cap_anillo + 16);
	BindingsT::AnilloT   anillo;
	anillo.Configura(mem.data(), o.cap_anillo);
	std::vector<std::vector<std::pair<uint64_t, uint32_t>>> leidos(n);
	uint64_t dif = 0, gpu_hecho = 0;
	const auto lee = [&](uint64_t j) {
		for (const auto& [off, f]: leidos[j]) {
			uint32_t x = 0;
			std::memcpy(&x, mem.data() + off, 4);
			if (x != f) ++dif;
		}
	};
	for (uint64_t k = 0; k < n; ++k) {
		Draw d;
		d.ud = {1u};
		for (uint32_t i = 0; i < 3; ++i) {
			const uint64_t a = 4096u * (1 + ((k * 3 + i) % 199)) + 64u * i;
			d.buf.push_back((a / 4096u) % 10u == 0 ? a + 4096u : a), d.tam.push_back(0x3000u), d.sucio.push_back(true), d.fmt.push_back(true);
		}
		for (const auto a: d.buf) (void)s.BuferId(a); // (registrados)
		if (anillo.Marca() + 0x10000 > o.cap_anillo) {
			if (control || gpu_hecho >= k) anillo.Reinicia();
		}
		std::vector<BindingsT::Pendiente> pend;
		const uint64_t marca = anillo.Marca();
		FuenteT        f {d, t, o, &anillo, &pend};
		Prep           pt;
		const auto     m = BindingsT::Compone(f, pt);
		if (m != BindingsT::Ok) anillo.Vuelve(marca), pend.clear();
		Prep ps = s.Resuelve(d);
		if (m == BindingsT::Ok) {
			if (!MaterializaYCompara(d, o, mem.data(), o.cap_anillo, pend, pt, ps)) ++dif;
			for (const auto& pe: pend) leidos[k].push_back({pe.off, Firma(pe.dir)});
		}
		if (k >= 8) lee(k - 8), gpu_hecho = k - 8 + 1;
		if (m != BindingsT::Ok) { // (la draw corto esperando la valla: la GPU termina lo enviado y la siguiente ya puede volver)
			for (uint64_t j = gpu_hecho; j < k; ++j) lee(j);
			gpu_hecho = k;
		}
	}
	return dif;
}

struct Res {
	uint64_t etapas = 0, compuestas = 0, iguales = 0, dif = 0, pend = 0, motivos[BindingsT::NumMotivos] {};
};

// Secuencial: T compone justo antes de la serie (como KYTY_MT_BINDT=1).
Res Secuencial(uint64_t semilla, uint64_t n, const Opc& o) {
	std::mt19937_64 r(semilla);
	Tabla           t;
	Serie           s {t, o};
	Res             res;
	Prep            pt;
	std::vector<uint8_t>              mem(o.cap_anillo + 16);
	BindingsT::AnilloT                anillo;
	anillo.Configura(mem.data(), o.cap_anillo);
	std::vector<BindingsT::Pendiente> pend;
	for (uint64_t k = 0; k < n; ++k) {
		Cambia(r, t);
		const Draw  d = Genera(r);
		if (anillo.Marca() + 0x10000 > o.cap_anillo) anillo.Reinicia(); // (vuelta: la M de las anteriores ya copio)
		const uint64_t marca = anillo.Marca();
		pend.clear();
		FuenteT     f {d, t, o, &anillo, &pend};
		const auto  m = BindingsT::Compone(f, pt);
		if (m != BindingsT::Ok) anillo.Vuelve(marca), pend.clear();
		Prep        ps = s.Resuelve(d);
		pt.con_vista   = o.con_vista;
		++res.etapas, ++res.motivos[m];
		res.pend += pend.size();
		if (m != BindingsT::Ok) continue;
		++res.compuestas;
		if (MaterializaYCompara(d, o, mem.data(), o.cap_anillo, pend, pt, ps)) ++res.iguales;
		else ++res.dif;
	}
	return res;
}

// Con hilos: T (hilo "foto") compone por delante una ventana de draws mientras la serie resuelve y cambia la tabla. Un
// resultado T se exige igual al de la serie si no hubo ningun cambio entre el principio de la composicion y la serie.
Res Hilos(uint64_t semilla, uint64_t n, const Opc& o) {
	std::mt19937_64   r(semilla);
	std::vector<Draw> draws(n);
	for (auto& d: draws) d = Genera(r);
	Tabla t;
	struct Hecho {
		Prep                  p;
		std::vector<BindingsT::Pendiente> pend;
		BindingsT::Motivo     m = BindingsT::Ok;
		uint64_t              cambios = 0;
		std::atomic<bool>     listo {false};
	};
	std::vector<Hecho> hechos(n);
	std::atomic<uint64_t> hecho_serie {0}, gpu_hecho {0};
	std::vector<uint8_t> mem(o.cap_anillo + 16);
	// (la "GPU": lee los huecos de cada draw 8 draws despues de su materializacion; un hueco pisado antes se ve)
	std::vector<std::vector<std::pair<uint64_t, uint32_t>>> leidos(n);
	BindingsT::AnilloT   anillo; // (de T; la M escribe en `mem` los huecos que T le dio)
	anillo.Configura(mem.data(), o.cap_anillo);
	std::thread        th([&] {
        for (uint64_t k = 0; k < n; ++k) {
            while (k > hecho_serie.load(std::memory_order_acquire) + 8) std::this_thread::yield(); // (ventana: 8 draws por delante)
            const uint64_t c0 = t.cambios.load(std::memory_order_acquire);
            if (anillo.Marca() + 0x10000 > o.cap_anillo) { // (vuelta: solo con todo lo anterior materializado por la M)
                if (!o.reutiliza_sin_esperar) // (la valla: la GPU ya leyo todo lo anterior)
                    while (gpu_hecho.load(std::memory_order_acquire) < k) std::this_thread::yield();
                anillo.Reinicia();
            }
            const uint64_t marca = anillo.Marca();
            FuenteT        f {draws[k], t, o, &anillo, &hechos[k].pend};
            hechos[k].m       = BindingsT::Compone(f, hechos[k].p);
            if (hechos[k].m != BindingsT::Ok) anillo.Vuelve(marca), hechos[k].pend.clear();
            hechos[k].cambios = c0;
            hechos[k].listo.store(true, std::memory_order_release);
        }
	});
	Serie s {t, o};
	Res   res;
	std::mt19937_64 rc(semilla ^ 0x5555);
	for (uint64_t k = 0; k < n; ++k) {
		auto lee_gpu = [&](uint64_t j) {
			for (const auto& [off, f]: leidos[j]) {
				uint32_t x = 0;
				std::memcpy(&x, mem.data() + off, 4);
				if (x != f) ++res.dif;
			}
		};
		if (!hechos[k].listo.load(std::memory_order_acquire)) { // (T espera a la GPU: la GPU termina todo lo enviado)
			for (uint64_t j = gpu_hecho.load(std::memory_order_relaxed); j < k; ++j) lee_gpu(j);
			gpu_hecho.store(k, std::memory_order_release);
			while (!hechos[k].listo.load(std::memory_order_acquire)) std::this_thread::yield();
		}
		const bool sin_cambios = t.cambios.load(std::memory_order_acquire) == hechos[k].cambios;
		const Prep ps          = s.Resuelve(draws[k]);
		++res.etapas, ++res.motivos[hechos[k].m];
		if (hechos[k].m == BindingsT::Ok && sin_cambios) {
			++res.compuestas;
			if (MaterializaYCompara(draws[k], o, mem.data(), o.cap_anillo, hechos[k].pend, hechos[k].p, ps)) ++res.iguales;
			else ++res.dif;
			for (const auto& pe: hechos[k].pend)
				if (draws[k].sucio[pe.i] && pe.off + 4 <= o.cap_anillo) leidos[k].push_back({pe.off, Firma(pe.dir)});
		}
		if (k >= 8 && gpu_hecho.load(std::memory_order_relaxed) <= k - 8) { // la GPU lee la draw k-8
			lee_gpu(k - 8);
			gpu_hecho.store(k - 8 + 1, std::memory_order_release);
		}
		Cambia(rc, t, 16);
		hecho_serie.store(k + 1, std::memory_order_release);
	}
	gpu_hecho.store(n, std::memory_order_release);
	th.join();
	return res;
}
} // namespace

int main(int argc, char** argv) {
	const uint64_t n       = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1000000;
	const uint32_t semillas = argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : 3;
	const char*    sola    = std::getenv("BINDT_CONTROL");
	bool           ok      = true;
	if (sola != nullptr && std::strcmp(sola, "tabla_plana") == 0) { // (TSan: la tabla sin atomicos)
		Opc o;
		o.tabla_plana = true;
		const Res x   = Hilos(1, n, o);
		std::printf("control tabla plana con hilos: compuestas %llu\n", static_cast<unsigned long long>(x.compuestas));
		return 0;
	}
	for (uint32_t k = 0; k < semillas; ++k) {
		const Res x = Secuencial(k, n, {});
		std::printf("semilla %u: etapas %llu, compuestas en T %llu, iguales %llu, diferencias %llu (V# por el anillo %llu) | sin componer: textura %llu, "
		            "sampler %llu, V# fuente %llu\n",
		            k, (unsigned long long)x.etapas, (unsigned long long)x.compuestas, (unsigned long long)x.iguales,
		            (unsigned long long)x.dif, (unsigned long long)x.pend, (unsigned long long)x.motivos[BindingsT::Textura],
		            (unsigned long long)x.motivos[BindingsT::Sampler], (unsigned long long)x.motivos[BindingsT::BuferFuente]);
		ok = ok && x.dif == 0 && x.compuestas > x.etapas / 50;
	}
	{
		const Res x = Hilos(7, n / 3 + 1000, {});
		std::printf("T en su hilo (por delante, como la foto): compuestas sin cambios por medio %llu, diferencias %llu -> %s\n",
		            (unsigned long long)x.compuestas, (unsigned long long)x.dif, x.dif == 0 && x.compuestas > 0 ? "OK" : "FALLO");
		ok = ok && x.dif == 0 && x.compuestas > 0;
	}
	{
		Opc o;
		o.cap_anillo = 0x8000;
		const Res x  = Secuencial(5, n / 3 + 1000, o);
		std::printf("anillo pequeno (32 KiB): cortes por V# %llu, diferencias %llu -> %s\n", (unsigned long long)x.motivos[BindingsT::Bufer],
		            (unsigned long long)x.dif, x.dif == 0 && x.motivos[BindingsT::Bufer] > 0 ? "OK" : "FALLO");
		ok = ok && x.dif == 0 && x.motivos[BindingsT::Bufer] > 0;
		o.cap_anillo = 0x18000; // (vuelve casi en cada draw)
		const Res y  = Hilos(8, n / 3 + 1000, o);
		std::printf("hilos con anillo de 96 KiB (vueltas esperando a la valla de la GPU): diferencias %llu -> %s\n", (unsigned long long)y.dif, y.dif == 0 ? "OK" : "FALLO");
		ok = ok && y.dif == 0;
		// Hueco reutilizado, determinista: draws con todos sus V# pequenos y sucios, la GPU lee cada draw 8 despues; el anillo
		// (96 KiB) da la vuelta cada pocas draws. Bien: la vuelta solo con la valla (si no, la draw corta). Control: vuelve
		// sin esperar -> un hueco que la GPU aun no leyo se pisa.
		for (const bool control: {false, true}) {
			const uint64_t dif = HuecoReutilizado(n / 30 + 2000, control);
			if (!control) {
				std::printf("hueco del anillo con la valla de la GPU (determinista): diferencias %llu -> %s\n", (unsigned long long)dif, dif == 0 ? "OK" : "FALLO");
				ok = ok && dif == 0;
			} else {
				std::printf("control d5: el anillo vuelve sin esperar a la GPU (hueco reutilizado, determinista): diferencias %llu -> %s\n",
				            (unsigned long long)dif, dif != 0 ? "DETECTADO" : "NO DETECTADO");
				ok = ok && dif != 0;
			}
		}
	}
	struct {
		const char* nombre;
		Opc         o;
	} ctl[] = {{"control: textura sin mirar la epoca", {.sin_epoca = true}},
	           {"control: decision de sampler sin las imagenes en la clave", {.sampler_sin_imagenes = true}},
	           {"control: desplazamiento de V# empaquetado mal", {.desp_mal = true}},
	           {"control: bufer borrado aceptado", {.bufer_borrado = true}},
	           {"control: palabras de V# sin escribir", {.sin_palabras = true}},
	           {"control (log 20261216-011931): comparar la vista que crea la M", {.con_vista = true}},
	           {"control (log 20261216-011931): componer V# que la serie toma de MallaNativa/FrameNativo2", {.sin_nativo = true}},
	           {"control (log 20261216-015835): componer V# de lectura <= 16 KiB sin anillo (la serie los copia al bufer de subida)", {.sin_subida = true}},
	           {"control d5: la M no mira si esta sucio", {.m_ignora_sucio = true}},
	           {"control d5: la reserva del anillo no avanza (huecos solapados)", {.anillo_sin_avance = true}},
	           {"control d5: anillo lleno ignorado", {.lleno_ignorado = true, .cap_anillo = 0x8000}}};
	for (const auto& c: ctl) {
		const Res  x   = Secuencial(99, n / 3 + 1000, c.o);
		const bool det = x.dif != 0;
		std::printf("%s: diferencias %llu -> %s\n", c.nombre, (unsigned long long)x.dif, det ? "DETECTADO" : "NO DETECTADO");
		ok = ok && det;
	}
	std::printf("RESULTADO: %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
