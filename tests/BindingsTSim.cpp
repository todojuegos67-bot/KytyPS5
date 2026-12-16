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
	bool sin_subida = false;  // (control, log 20261216-015835: componer V# de lectura <= 16 KiB)  // (control, log 20261216-011931: componer V# que la serie toma de MallaNativa/FrameNativo2)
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
		p.shader_data.resize(d.ud.size() + 1 + d.buf.size());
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
			const uint32_t desp = static_cast<uint32_t>(s.address % 64u);
			if (s.address != 0 && s.size <= 0x4000u && d.sucio[i]) // (ObtainBuffer: copia al bufer de subida de shaders)
				p.buffers.push_back(Vista {0x5b0000000ull, (subida += 0x3100u), s.size + desp});
			else if (Nativa(s.address) && !d.fmt[i]) // (ObtainBuffer: MallaNativa::Lookup / FrameNativo2Obtain, su VkBuffer propio)
				p.buffers.push_back(Vista {0xabc000000ull + s.address / 4096u, s.address % 4096u - desp, s.size + desp});
			else
				p.buffers.push_back(s.address == 0 ? Vista {1, 0, 16} : Vista {uint64_t {s.id} * 1000u, s.address - desp, s.size + desp});
			p.shader_data[mo + i / 4u] |= desp << ((i % 4u) * 8u);
		}
		for (size_t i = 0; i < d.buf.size(); ++i) p.shader_data[mo + 1 + i] = static_cast<uint32_t>(d.buf[i] * 3u);
		for (auto& im: p.images) im.vista = im.id * 7u + 1u; // (RebindImages/AcquireImages: FindTexture crea la vista, M)
		return p;
	}
};

// La Fuente T (solo aciertos de lo publicado), con los controles.
struct FuenteT {
	const Draw& d;
	Tabla&      t;
	const Opc&  o;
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
		p.shader_data.resize(d.ud.size() + 1 + d.buf.size());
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
		for (size_t i = 0; i < d.buf.size(); ++i) p.shader_data[d.ud.size() + 1 + i] = static_cast<uint32_t>(d.buf[i] * 3u);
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

struct Res {
	uint64_t etapas = 0, compuestas = 0, iguales = 0, dif = 0, motivos[BindingsT::NumMotivos] {};
};

// Secuencial: T compone justo antes de la serie (como KYTY_MT_BINDT=1).
Res Secuencial(uint64_t semilla, uint64_t n, const Opc& o) {
	std::mt19937_64 r(semilla);
	Tabla           t;
	Serie           s {t, o};
	Res             res;
	Prep            pt;
	for (uint64_t k = 0; k < n; ++k) {
		Cambia(r, t);
		const Draw  d = Genera(r);
		FuenteT     f {d, t, o};
		const auto  m = BindingsT::Compone(f, pt);
		Prep        ps = s.Resuelve(d);
		pt.con_vista   = o.con_vista;
		++res.etapas, ++res.motivos[m];
		if (m != BindingsT::Ok) continue;
		++res.compuestas;
		if (pt == ps) ++res.iguales;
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
		BindingsT::Motivo     m = BindingsT::Ok;
		uint64_t              cambios = 0;
		std::atomic<bool>     listo {false};
	};
	std::vector<Hecho> hechos(n);
	std::atomic<uint64_t> hecho_serie {0};
	std::thread        th([&] {
        for (uint64_t k = 0; k < n; ++k) {
            while (k > hecho_serie.load(std::memory_order_acquire) + 8) std::this_thread::yield(); // (ventana: 8 draws por delante)
            const uint64_t c0 = t.cambios.load(std::memory_order_acquire);
            FuenteT        f {draws[k], t, o};
            hechos[k].m       = BindingsT::Compone(f, hechos[k].p);
            hechos[k].cambios = c0;
            hechos[k].listo.store(true, std::memory_order_release);
        }
	});
	Serie s {t, o};
	Res   res;
	std::mt19937_64 rc(semilla ^ 0x5555);
	for (uint64_t k = 0; k < n; ++k) {
		while (!hechos[k].listo.load(std::memory_order_acquire)) std::this_thread::yield();
		const bool sin_cambios = t.cambios.load(std::memory_order_acquire) == hechos[k].cambios;
		const Prep ps          = s.Resuelve(draws[k]);
		++res.etapas, ++res.motivos[hechos[k].m];
		if (hechos[k].m == BindingsT::Ok && sin_cambios) {
			++res.compuestas;
			if (hechos[k].p == ps) ++res.iguales;
			else ++res.dif;
		}
		Cambia(rc, t, 16);
		hecho_serie.store(k + 1, std::memory_order_release);
	}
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
		std::printf("semilla %u: etapas %llu, compuestas en T %llu, iguales %llu, diferencias %llu | sin componer: textura %llu, "
		            "sampler %llu, V# fuente %llu\n",
		            k, (unsigned long long)x.etapas, (unsigned long long)x.compuestas, (unsigned long long)x.iguales,
		            (unsigned long long)x.dif, (unsigned long long)x.motivos[BindingsT::Textura],
		            (unsigned long long)x.motivos[BindingsT::Sampler], (unsigned long long)x.motivos[BindingsT::BuferFuente]);
		ok = ok && x.dif == 0 && x.compuestas > x.etapas / 50;
	}
	{
		const Res x = Hilos(7, n / 3 + 1000, {});
		std::printf("T en su hilo (por delante, como la foto): compuestas sin cambios por medio %llu, diferencias %llu -> %s\n",
		            (unsigned long long)x.compuestas, (unsigned long long)x.dif, x.dif == 0 && x.compuestas > 0 ? "OK" : "FALLO");
		ok = ok && x.dif == 0 && x.compuestas > 0;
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
	           {"control (log 20261216-015835): componer V# de lectura <= 16 KiB (la serie los copia al bufer de subida)", {.sin_subida = true}}};
	for (const auto& c: ctl) {
		const Res  x   = Secuencial(99, n / 3 + 1000, c.o);
		const bool det = x.dif != 0;
		std::printf("%s: diferencias %llu -> %s\n", c.nombre, (unsigned long long)x.dif, det ? "DETECTADO" : "NO DETECTADO");
		ok = ok && det;
	}
	std::printf("RESULTADO: %s\n", ok ? "OK" : "FALLO");
	return ok ? 0 : 1;
}
