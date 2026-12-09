// =====================================================================================================================
// (ESCENA NATIVA, etapas 2 y 3; KYTY_ESCENA_NATIVA=2/3, APAGADO por defecto; native/rn/rn-escena.h) Incluido en
// renderDraw.cpp justo antes de ExecutePreparedDraw (usa ResolvedDynamicState / EmitGraphicsDynamicParams /
// UsesIndexedViewports / PreparedVertexBuffers / PreparedIndexBuffer de ese archivo).
//
//  (2a) HILO DE RENDER, APRENDER (RnEscenaDrawHecho, desde ExecutePreparedDraw con los recursos ya comprometidos): por
//       cada draw del tramo GBuffer que se traduce, su nota (clave de ESTADO del hilo del juego) y:
//        - ESTRUCTURA (por clave de estado, hasta 4 variantes): programas, la TRAZA lineal de la SRT de cada etapa
//          (PipelineCache::TraceStage: lecturas estructurales con su base -par de user data o dos lecturas anteriores-,
//          lecturas de datos al SRT aplanado, palabras de descriptor que alimentan), mascara de clave por lectura (las
//          de puntero no cuentan; las de V#/T# sin los bits de direccion) y que user data cuenta (UserDataUse).
//        - RECETA (por clave COMPLETA = estado + valores de la traza enmascarados + user data que no es puntero):
//          pipeline (VkPipeline, layout, push o set), descriptores aprendidos (V#/T#/S#, vistas, samplers, shader data,
//          SRT aplanado), entrada de vertices (solo sin buferes de vertices), RT (RenderState + imagenes), estado
//          dinamico (ResolvedDynamicState), topologia/reinicio (en el pipeline), forma del draw.
//  (2b) HILO DEL JUEGO, GRABAR (RnEscenaGrabar, g_grabar al cerrarse el ambito): por draw, la estructura de su clave de
//       estado; la traza se repite con SU user data (RenderNativo::Lee: punteros nuevos, mismas palabras de estructura);
//       clave completa -> receta; V# que cambian: FindStorageBufferMt (o, <= 4 KiB sin bufer registrado, copia al anillo
//       de rn-envio); T#/S# que cambian: ResolveTextureMt / ResolveSamplerMt; SRT aplanado y shader data al anillo;
//       descriptores con DescriptorSetBuilderMt (AppendNativeWrites, la misma disposicion que CommitBindings); indices y
//       argumentos indirectos con su VkBuffer real (drawIndexedIndirect). Todo en un secundario de rn-envio. Un draw que
//       no se puede: el pase ENTERO al emulador (la lista se descarta en el acto: sin doble coste).
//  (3)  HILO DE RENDER, ANTES (RnEscenaInicio, graphicsRun.cpp al llegar al primer paquete del tramo): estado previo
//       (hash, hasta 4 por receta), pipelines vivos (BindPipelineHandle), texturas (FindTexture si hay subida pendiente +
//       transicion), RT (vivos, vista, sin clear de HTile/DCC pendiente, transicion), buferes (ObtainBuffer, con memo
//       entre fotogramas: mismo VkBuffer y sin escritura de la CPU desde la ultima vez -> no se vuelve a pedir); barrera
//       global; RnEnvio::Enviar. Despues el tramo se recorre aplicando solo registros y saltando draws.
//  =3: 1 de cada KYTY_ESCENA_VERIFICAR_N pases no se sustituye: se traduce y cada draw se compara con lo que grabo el
//       hilo del juego en 9 grupos (pipeline, vertices, indices, argumentos, RT, texturas, samplers, buferes, datos).
// =====================================================================================================================

namespace RnEsc {
using Trace     = ShaderRecompiler::IR::SrtReadTrace;
using Program   = ShaderRecompiler::IR::CompiledShaderInfo;
using DescValue = ShaderRecompiler::IR::DescriptorValue;
using BKind     = ShaderRecompiler::IR::DescriptorBindingKind;
using RnEscena::Mezcla;

constexpr uint64_t Mask48 = 0x0000ffffffffffffull;

struct EtapaE {
	const Program*                             program = nullptr;
	std::vector<Trace::Read>                   lect;      // estructurales (valor aprendido)
	std::vector<uint32_t>                      mascara;   // bits de cada lectura que van a la clave
	std::vector<uint8_t>                       fija;      // 1: su valor tiene que ser el aprendido (direccion, computo...)
	std::vector<std::pair<uint32_t, uint64_t>> datos;     // (palabra del SRT aplanado, direccion)
	std::vector<Trace::Base>                   datos_base;
	std::vector<Trace::Feed>                   feeds;
	std::vector<std::pair<uint32_t, uint32_t>> flat_feeds;
	std::vector<uint32_t>                      ud;        // user data aprendido
	uint32_t                                   ud_clave = 0, ud_necesita = 0;
	uint32_t                                   flat_words = 0;
	uint64_t                                   base = 0; // (12-08e11) shader_base de la SRT (PrepareProgram(...).Base())
};
struct Estructura {
	uint64_t forma = 0;
	uint32_t n     = 0;
	EtapaE   e[2];
};
struct Grupo { // (inmutable: anadir = grupo nuevo)
	uint32_t          n = 0;
	const Estructura* e[4] {};
};

struct EtapaR {
	const Program*                          program = nullptr;
	std::vector<DescValue>                  buf_v, img_v, smp_v;
	std::vector<PreparedBindings::BufferSource> buf_src;
	std::vector<vk::DescriptorBufferInfo>   buf_view;
	std::vector<uint32_t>                   buf_ajuste;
	std::vector<TextureBinding>             img;
	std::vector<vk::Sampler>                smp;
	std::vector<uint32_t>                   shader_data, flat;
	bool                                    flat_bind = false, sd_bind = false;
	// (12-08e11) El plan lineal de la SRT que evalua el emulador (shared_ptr: vive aunque el programa saque su plan de la
	// memoria). El grabador lo evalua con el user data del draw: los descriptores y el SRT aplanado salen IGUAL que en el
	// emulador, no reconstruidos desde la traza (que solo sigue las palabras copiadas de una lectura).
	std::shared_ptr<const ShaderRecompiler::IR::LinearSrtPlan> plan;
};
struct Adjunto {
	ImageId                 id;
	TextureCache::ImageDesc desc;
	ImageSubresourceRange   rango;
	vk::ImageLayout         layout = vk::ImageLayout::eUndefined;
	vk::AccessFlags2        acceso;
	vk::ImageView           vista = nullptr;
	uint64_t                meta  = 0;
	uint32_t                capa  = 0;
};
struct Receta {
	uint64_t                       clave = 0, forma = 0;
	const PipelineCache::Pipeline* pipe  = nullptr;
	vk::Pipeline                   vk_pipe;
	vk::PipelineLayout             layout;
	ResolvedDynamicState           dyn;
	bool                           feedback_on = false;
	vk::ImageAspectFlags           feedback;
	RenderState                    rendering;
	std::vector<Adjunto>           adj;
	uint32_t                       n = 0;
	EtapaR                         e[2];
	bool                           fetch_embedded = false;
	int32_t                        vofs = -1, iofs = -1; // (indice de user data del VS)
	uint32_t                       inst = 1, geoff = 0;
	int32_t                        itype = -1; // (12-08e2) el tipo de indice con el que el emulador lo dibujo (0 16, 1 32 bits)
	// (12-08e6) =3 VERIFICAR vio un draw suyo distinto del emulador: en adelante sus draws son huecos (nunca sustituidos)
	mutable std::atomic<bool>      mala {false};
	mutable std::atomic<bool>      buena {false}; // (12-08e7) =3 vio al menos un draw suyo IGUAL al emulador
	uint64_t                       align = 256, max_range = 0;
	vk::Buffer                     null_buf;
	// (solo el hilo de render) estados previos con los que se aprendio
	uint64_t pre[4] {};
	uint32_t pre_n = 0, pre_cur = 0;
	void     NotaPre(uint64_t h) {
		for (uint32_t i = 0; i < pre_n; ++i)
			if (pre[i] == h) return;
		if (pre_n < 4) pre[pre_n++] = h;
		else pre[pre_cur++ % 4] = h;
	}
};

// Lo que el grabador deja para ANTES / VERIFICAR (Pase::datos).
struct Datos {
	RnEnvio::Lista* lista   = nullptr;
	bool            enviada = false;
	std::vector<std::pair<const PipelineCache::Pipeline*, vk::Pipeline>> pipes;
	struct Buf {
		uint64_t   addr = 0, size = 0;
		vk::Buffer h;
		uint64_t   off = 0;
		bool       texel = false; // (12-08e4: ObtainBuffer con is_texel_buffer, como el emulador: sin MALLA-NATIVA)
		// (12-08e8) el mismo rango leido como bufer de texel y como SSBO / indices da dos VkBuffer legitimos (ObtainBuffer con
		// is_texel_buffer no usa MALLA-NATIVA): son dos entradas, no un conflicto
		bool operator<(const Buf& o) const { return addr != o.addr ? addr < o.addr : size != o.size ? size < o.size : texel < o.texel; }
		bool operator==(const Buf& o) const { return addr == o.addr && size == o.size && texel == o.texel; }
	};
	std::vector<Buf> bufs;
	struct Img {
		ImageId               id;
		const TextureBinding* tb = nullptr;
	};
	std::vector<Img>                   imgs;
	std::deque<TextureBinding>         tb_propias;
	std::vector<const Adjunto*>        adj;
	std::vector<Receta*>               recetas;
	std::vector<uint64_t>              args; // (12-08d) argumentos indirectos (ANTES: que no sean de una imagen)
	int32_t                            itype_her = -1; // (12-08e2) tipo de indice heredado que la lista dio por hecho
	std::vector<std::array<uint64_t, 9>> huellas; // (=3)
	struct VDat { // (12-08e6, =3) lo grabado por draw para localizar una diferencia de "datos" y marcar la receta
		const Receta*         r = nullptr;
		std::vector<uint32_t> sd[2], fl[2];
	};
	std::vector<VDat>                  vdat;
	// (12-08e7) Palabras de DATOS del SRT aplanado ya en el anillo, con su direccion en la memoria del juego: ANTES las
	// vuelve a leer justo antes de ejecutar la lista (el emulador las lee al traducir el draw, en el hilo de render).
	struct Relee {
		uint32_t* dst;
		uint64_t  addr;
		uint32_t  st = 0, w = 0; // (=3: etapa y palabra, para releer en la copia de VERIFICAR sin tocar el anillo)
	};
	std::vector<Relee> relee;
	std::vector<std::pair<uint32_t, uint32_t>> relee_draw; // (=3: tramo de relee de cada draw)
	std::vector<uint8_t>               huella_ok;
	uint32_t                           draws = 0;
};

struct Retiro {
	uint64_t fot;
	void (*fn)(const void*);
	const void* p;
};
inline std::vector<Retiro> g_retiro; // (hilo de render)
inline void Retirar(const void* p, void (*fn)(const void*)) {
	if (p != nullptr) g_retiro.push_back({RnEscena::g_fot.load(std::memory_order_relaxed), fn, p});
}

// (12-08d) Una tabla que se VACIA al llenarse: el escritor (hilo de render) pone una tabla nueva vacia y la vieja, con lo
// que tenga, se libera 8 fotogramas despues (los lectores del hilo del juego que la cargaron ya acabaron: ninguna lista
// vive mas de 2 fotogramas). Antes la tabla de recetas se quedaba llena para siempre (log 20261208-110402: recetas
// 65536, "tabla llena" ~11900 por ventana, nuevas 0): ninguna receta nueva se podia publicar.
class TablaRot {
public:
	TablaRot(uint32_t log2, void (*borrar)(const void*)) : m_log2(log2), m_borrar(borrar), m_t(new RnEscena::Tabla(log2)) {}
	TablaRot(const TablaRot&)            = delete;
	TablaRot& operator=(const TablaRot&) = delete;
	[[nodiscard]] const void* Buscar(uint64_t k) const { return m_t.load(std::memory_order_acquire)->Buscar(k); }
	// (solo el escritor) como Tabla::Poner; a 3/4 (o llena) rota antes de poner.
	const void* Poner(uint64_t k, const void* v, bool* lleno) {
		auto* t = m_t.load(std::memory_order_relaxed);
		if (t->Tamano() >= t->Capacidad() / 4u * 3u) t = Rotar();
		const void* prev = t->Poner(k, v, lleno);
		if (*lleno) { // (64 sondeos ocupados antes de 3/4: rota y lo pone en la nueva)
			t    = Rotar();
			prev = t->Poner(k, v, lleno);
		}
		return prev;
	}
	[[nodiscard]] uint32_t Tamano() const { return m_t.load(std::memory_order_relaxed)->Tamano(); }

private:
	struct Vieja {
		RnEscena::Tabla* t;
		void (*borrar)(const void*);
	};
	static void BorrarVieja(const void* p) {
		const auto* v = static_cast<const Vieja*>(p);
		if (v->borrar != nullptr) v->t->ParaCada(v->borrar);
		delete v->t;
		delete v;
	}
	RnEscena::Tabla* Rotar() {
		auto* nueva = new RnEscena::Tabla(m_log2);
		auto* vieja = m_t.exchange(nueva, std::memory_order_acq_rel);
		Retirar(new Vieja {vieja, m_borrar}, BorrarVieja);
		RnEscena::Suma(RnEscena::CPRotaciones);
		return nueva;
	}
	uint32_t                      m_log2;
	void (*m_borrar)(const void*);
	std::atomic<RnEscena::Tabla*> m_t;
};
inline void BorrarEstructura(const void* p) { delete static_cast<const Estructura*>(p); }
inline void BorrarGrupo(const void* p) { delete static_cast<const Grupo*>(p); }
inline void BorrarReceta(const void* p) { delete static_cast<const Receta*>(p); }

// ---- tablas (un escritor: el hilo de render) ----
// (las estructuras no rotan: un grupo nuevo copia las estructuras del viejo; ~470 en una partida de 2 h, tabla de 16384)
inline RnEscena::Tabla g_estr(14);
inline TablaRot        g_rec(16, BorrarReceta);
// (12-08c) Claves de estado de draws que no pueden llevar receta (APRENDER: no valida): el grabador los deja como HUECO.
inline TablaRot g_novalida(14, nullptr);
// (12-08c) Lo mismo por POSICION (clave de estado + indice del draw en su tramo) para lo que depende del momento (el
// primer draw tras un clear, una textura que es RT, una disposicion de feedback): valor = fotograma + 1; caduca a los
// 600 fotogramas (el grabador vuelve a intentarlo y, si sigue igual, APRENDER lo vuelve a apuntar).
inline TablaRot g_novalida_pos(14, nullptr);
// (12-08e3) T# y S# de la ESCENA, publicados por APRENDER (el hilo de render, con lo que acaba de resolver el camino
// normal para ese draw). La tabla de desc-mt (4096 huecos directos, DescMtState::tex) la reescribe cualquier draw de
// cualquier pase del fotograma que pase por ResolveTexture: un T# del GBuffer, que fuera de aprender va por la tabla XPR
// (no publica), quedaba pisado antes de que el hilo del juego lo buscara (log 20261208-224034: "sin entrada" 25424 con
// 1570 aprendidos cada 5 s). Esta tabla es solo de la escena: clave (recurso del programa, T#) -> imagen y vista.
struct TexE {
	ShaderRecompiler::IR::DescriptorValue value;
	TextureBinding                        binding;
	uint64_t                              epoch = 0;
};
inline void BorrarTexE(const void* p) { delete static_cast<const TexE*>(p); }
inline TablaRot g_tex_esc(16, BorrarTexE);
// (12-08e12, diagnostico de "sin entrada") Copias de lo publicado por (recurso, direccion base del T#) y por recurso solo
// (la ultima): para volcar, junto al T# buscado, la entrada publicada mas parecida y que palabras difieren.
inline TablaRot g_tex_dir(15, BorrarTexE);
inline TablaRot g_tex_res(13, BorrarTexE);
[[nodiscard]] inline uint64_t DirT(const DescValue& v) { return (uint64_t {v.dwords[0]} | (uint64_t {v.dwords[1] & 0xffu} << 32u)) << 8u; }
inline void PonerCopia(TablaRot& t, uint64_t k, const TexE& e) {
	bool        lleno = false;
	const void* prev  = t.Poner(k | 1u, new TexE(e), &lleno);
	Retirar(prev, BorrarTexE);
}
// S#: clave (programa, indice, S#, vistas de las imagenes del draw) -> vk::Sampler (los de la cache de samplers viven
// toda la partida).
inline TablaRot g_smp_esc(15, nullptr);
// (12-09) El T# por IMAGEN: sin MIP_STATS_CNT_EN (palabra 5 bit 25) ni MIP_STATS_CNT_ID (palabra 6 bits 0-7). Log
// 20261209-041340 ([escena-tex], 272 "sin entrada"): con la misma direccion la entrada publicada difiere solo en la
// palabra 6 (187) o en la 5 y la 6 (65) = esos dos campos (el contador de estadisticas de mip que el juego cambia por
// draw). En el emulador solo los usa la palabra LOD stats del shader data (descriptors.cpp 2420, table-xpr.inc 1754),
// que el grabador ya calcula con el T# nuevo; la imagen, la vista y la disposicion no dependen de ellos (las
// comprobaciones de codificacion de profundidad/almacenamiento, que si miran las palabras 5/6 enteras, no son del camino
// de texturas muestreadas de color que publica esta tabla). BASE/LAST_LEVEL (palabra 3) SI cambian la vista: siguen
// en la clave.
[[nodiscard]] inline DescValue TexImagen(DescValue v) {
	if (v.dword_count >= 8) {
		v.dwords[5] &= ~(1u << 25u);
		v.dwords[6] &= ~0xffu;
	}
	return v;
}
[[nodiscard]] inline uint64_t ClaveTex(const ShaderRecompiler::IR::ImageResource& res, const DescValue& v0) {
	const DescValue v = TexImagen(v0);
	uint64_t k = Mezcla(0x7e5u, reinterpret_cast<uint64_t>(&res));
	for (const auto w: v.dwords) k = Mezcla(k, w);
	return k | 1u;
}
[[nodiscard]] inline uint64_t ClaveSmp(const Program& prog, uint32_t i, const DescValue& v, std::span<const TextureBinding> imgs) {
	uint64_t k = Mezcla(Mezcla(0x5a3u, reinterpret_cast<uint64_t>(&prog)), i);
	for (const auto w: v.dwords) k = Mezcla(k, w);
	for (const auto& t: imgs) k = Mezcla(k, reinterpret_cast<uint64_t>(static_cast<VkImageView>(t.image_view)));
	return k | 1u;
}
// (12-08e12) Volcado de "sin entrada": 20 por cada 5 s. El T# buscado, la entrada publicada del mismo recurso y la misma
// direccion (si hay), la ultima del mismo recurso, y la mascara de palabras que difieren.
inline void VolcarSinEntrada(const Program& prog, uint32_t i, const DescValue& v, int pk) {
	static std::atomic<uint64_t> ventana {0};
	static std::atomic<uint32_t> n {0};
	const uint64_t               w = RnEnvio::AhoraNs() / 5000000000ull;
	if (ventana.exchange(w, std::memory_order_relaxed) != w) n.store(0, std::memory_order_relaxed);
	if (n.fetch_add(1, std::memory_order_relaxed) >= 20) return;
	const auto& res  = prog.info.images[i];
	const auto  dif  = [&](const TexE* e) {
        uint32_t m = 0;
        if (e != nullptr)
            for (uint32_t k = 0; k < 8; ++k) m |= (e->value.dwords[k] != v.dwords[k] ? 1u : 0u) << k;
        return m;
	};
	const auto* por_dir = static_cast<const TexE*>(g_tex_dir.Buscar(Mezcla(reinterpret_cast<uint64_t>(&res), DirT(v)) | 1u));
	const auto* por_res = static_cast<const TexE*>(g_tex_res.Buscar(Mezcla(0x7e7u, reinterpret_cast<uint64_t>(&res)) | 1u));
	char        b[3][96];
	const auto  hex = [](char* o, const DescValue* d) {
        if (d == nullptr) {
            std::snprintf(o, 96, "(ninguna)");
            return;
        }
        std::snprintf(o, 96, "%08x %08x %08x %08x %08x %08x %08x %08x", d->dwords[0], d->dwords[1], d->dwords[2], d->dwords[3],
                      d->dwords[4], d->dwords[5], d->dwords[6], d->dwords[7]);
	};
	hex(b[0], &v);
	hex(b[1], por_dir != nullptr ? &por_dir->value : nullptr);
	hex(b[2], por_res != nullptr ? &por_res->value : nullptr);
	std::printf("[escena-tex] sin entrada: prog %p img %u (escena: %s) | buscado %s | misma direccion %s dif %02x | ultima del "
	            "recurso %s dif %02x\n",
	            static_cast<const void*>(&prog), i,
	            pk == -1 ? "sin entrada" : pk == -2 ? "otro T# en su hueco" : pk == 0 ? "imagen ya no vale" : "otra", b[0], b[1],
	            dif(por_dir), b[2], dif(por_res));
}

// Presupuesto de trozos de aprender por fotograma (hilo de render): el aprender de un draw va por el camino normal.
inline uint32_t g_trozos_fot = 0;
inline uint32_t g_verif_fot  = 0; // (12-09b) tramos de VERIFICAR traducidos este fotograma
[[nodiscard]] inline uint64_t ClavePos(uint64_t clave_estado, int64_t idx) { return Mezcla(clave_estado, 0x9e5u + static_cast<uint64_t>(idx)) | 1u; }
[[nodiscard]] inline bool EsHueco(uint64_t clave_estado, int64_t idx, bool* por_posicion) {
	*por_posicion = false;
	if (g_novalida.Buscar(clave_estado) != nullptr) return true;
	const auto v = reinterpret_cast<uintptr_t>(g_novalida_pos.Buscar(ClavePos(clave_estado, idx)));
	if (v == 0) return false;
	*por_posicion = true;
	return static_cast<uint64_t>(v) + 600u > RnEscena::g_fot.load(std::memory_order_relaxed);
}
// (cualquier hilo) libera los datos de un pase: la lista sin enviar se descarta.
inline void LiberarDatos(void* p) {
	auto* d = static_cast<Datos*>(p);
	if (d == nullptr) return;
	if (d->lista != nullptr && !d->enviada) RnEnvio::Descartar(d->lista);
	delete d;
}

// ---- traza ----
[[nodiscard]] inline uint64_t Par(uint32_t lo, uint32_t hi) { return (uint64_t {hi} << 32u | lo) & Mask48; }
// La direccion de una lectura con la base nueva (ReadAddress: base alineada a 4 + desplazamiento que no depende de ella).
[[nodiscard]] inline uint64_t Reubicar(uint64_t addr, uint64_t base_vieja, uint64_t base_nueva) {
	return ((base_nueva & ~uint64_t {3}) + (addr - (base_vieja & ~uint64_t {3}))) & Mask48;
}
[[nodiscard]] inline bool Lee4(uint64_t addr, uint32_t* v) { return RenderNativo::Lee(addr, v, 4); }
// (12-08e11) Lectores del plan de la SRT en el grabador (como ReadShaderRawGuestMemory / ReadShaderMemorySpan del
// emulador: la pagina nula y lo de fuera de la memoria del juego leen 0; lo demas, la memoria del juego).
inline bool LeeSrt(void*, uint64_t a, uint32_t* v) {
	if (a < 0x10000u || a >= (uint64_t {1} << 40u)) {
		*v = 0;
		return true;
	}
	return RenderNativo::Lee(a, v, 4);
}
inline bool SyncSrt(void*, uint64_t, uint64_t) { return true; }
inline bool SpanSrt(void*, uint64_t a, uint32_t* v, uint32_t n, bool clean) {
	return n >= 2 && n <= (clean ? 1024u : 16u) && a >= 0x10000u && a + uint64_t {n} * 4u <= (uint64_t {1} << 40u) &&
	       RenderNativo::Lee(a, v, uint64_t {n} * 4u);
}

// Repite la traza de la etapa con el user data `ud` (e.ud.size() palabras). `vals`: los valores nuevos de las
// estructurales. `flat` (opcional, e.flat_words): las palabras de datos (las demas no se tocan). false: una lectura no se
// pudo hacer o una fija cambio de valor (otra variante / otro objeto).
inline bool Retrazar(const EtapaE& e, const uint32_t* ud, uint32_t* vals, uint32_t* flat, uint64_t* dirs = nullptr) {
	const auto base_de = [&](const Trace::Base& b, uint64_t* vieja, uint64_t* nueva) {
		if (b.root != Trace::NoRoot) {
			const uint32_t k = b.root;
			if (k + 1u >= e.ud.size()) return false;
			*vieja = Par(e.ud[k], e.ud[k + 1u]);
			*nueva = Par(ud[k], ud[k + 1u]);
			return true;
		}
		if (b.low != Trace::NoBase && b.high != Trace::NoBase && b.low < e.lect.size() && b.high < e.lect.size()) {
			*vieja = Par(e.lect[b.low].value, e.lect[b.high].value);
			*nueva = Par(vals[b.low], vals[b.high]);
			return true;
		}
		*vieja = *nueva = 0; // (sin base: direccion fija; las lecturas que la deciden son fijas)
		return true;
	};
	for (size_t j = 0; j < e.lect.size(); ++j) {
		const auto& r = e.lect[j];
		uint64_t    vieja = 0, nueva = 0;
		if (!base_de(r.base, &vieja, &nueva)) return false;
		const uint64_t a = vieja == nueva ? r.address : Reubicar(r.address, vieja, nueva);
		if (!Lee4(a, &vals[j])) return false;
		if (e.fija[j] != 0 && vals[j] != r.value) return false;
	}
	if (flat != nullptr)
		for (size_t i = 0; i < e.datos.size(); ++i) {
			uint64_t vieja = 0, nueva = 0;
			if (!base_de(e.datos_base[i], &vieja, &nueva)) return false;
			const uint64_t a = vieja == nueva ? e.datos[i].second : Reubicar(e.datos[i].second, vieja, nueva);
			if (e.datos[i].first >= e.flat_words || !Lee4(a, &flat[e.datos[i].first])) return false;
			if (dirs != nullptr) dirs[i] = a;
		}
	return true;
}

// La clave completa (la misma en los dos hilos). `exento`: user data del VS que el CP escribe (START_INST_LOC).
[[nodiscard]] inline uint64_t Clave(uint64_t clave_estado, const Estructura& s, const uint32_t* const* vals,
                                    const uint32_t* const* ud, int32_t exento) {
	uint64_t k = Mezcla(clave_estado, s.forma);
	for (uint32_t st = 0; st < s.n; ++st) {
		const auto& e = s.e[st];
		for (size_t j = 0; j < e.lect.size(); ++j)
			if (e.mascara[j] != 0) k = Mezcla(k, (uint64_t {j} << 32u) | (vals[st][j] & e.mascara[j]));
		uint32_t bits = e.ud_clave;
		if (st == 0 && exento >= 0 && exento < 32) bits &= ~(1u << exento);
		while (bits != 0) {
			const uint32_t b = static_cast<uint32_t>(__builtin_ctz(bits));
			bits &= bits - 1u;
			if (b < e.ud.size()) k = Mezcla(k, (uint64_t {st} << 48u) | (uint64_t {b} << 40u) | ud[st][b]);
		}
	}
	return k | 1u;
}

// El SGPR del VS que el CP escribe en un draw indirecto (START_INST_LOC), o -1.
[[nodiscard]] inline int32_t Exento(const RnEscena::DrawJ& d) {
	namespace P = Libs::Graphics::Pm4;
	if (d.op != P::IT_DRAW_INDEX_INDIRECT || d.len < 4) return -1;
	const uint32_t loc = d.pk[3] & 0xffffu;
	const uint32_t id  = loc - P::SPI_SHADER_USER_DATA_GS_0;
	return id < 32u ? static_cast<int32_t>(id) : -1;
}

// ---- huellas (=3) ----
enum Grupo9 : uint32_t { GP, GV, GI, GA, GR, GT, GS, GB, GD, G9 };
[[nodiscard]] inline uint64_t H(uint64_t h, uint64_t v) { return Mezcla(h, v); }
template <typename T>
[[nodiscard]] inline uint64_t Hv(T v) {
	uint64_t r = 0;
	static_assert(sizeof(T) <= 8);
	std::memcpy(&r, &v, sizeof(T));
	return r;
}
[[nodiscard]] inline uint64_t HuellaRT(const RenderState& r) {
	uint64_t h = H(H(H(0x11, r.width), r.height), r.num_layers);
	h          = H(h, r.num_color_attachments);
	for (uint32_t i = 0; i < r.num_color_attachments; ++i)
		h = H(H(h, Hv(static_cast<VkImageView>(r.color_attachments[i].image_view))), static_cast<uint64_t>(r.color_attachments[i].image_layout));
	const auto& d = r.depth_stencil_attachment;
	return H(H(H(h, Hv(static_cast<VkImageView>(d.image_view))), static_cast<uint64_t>(d.image_layout)),
	         (d.has_depth ? 1u : 0u) | (d.has_stencil ? 2u : 0u));
}
// (12-08e6) `excl`: el user data (indice) del SGPR START_INST_LOC de un draw indirecto en el VS: Translate.cpp lo
// sobrescribe al entrar con la instancia base (SetScalarReg(start_instance_sgpr, BaseInstance / draw(2))): su palabra
// en el shader data no se lee. El emulador la deja con el registro heredado y el grabador con el aprendido: "datos"
// distintos sin efecto en la imagen; fuera de la huella.
[[nodiscard]] inline bool PalabraMuerta(const Program& program, uint32_t i, int32_t excl) {
	const auto& l = program.bindings;
	return excl >= 0 && i < l.user_data_registers.size() && l.user_data_registers[i] == program.user_data_base + static_cast<uint32_t>(excl);
}
inline void HuellaEtapa(uint64_t* g, const Program& program, std::span<const TextureBinding> imgs, std::span<const vk::Sampler> smps,
                        std::span<const PreparedBindings::BufferSource> src, std::span<const uint32_t> flat,
                        std::span<const uint32_t> sd, int32_t excl = -1) {
	for (const auto& t: imgs) {
		g[GT] = H(H(g[GT], Hv(static_cast<VkImageView>(t.image_view))), static_cast<uint64_t>(t.layout));
		for (const auto v: t.mip_views) g[GT] = H(g[GT], Hv(static_cast<VkImageView>(v)));
	}
	for (const auto s: smps) g[GS] = H(g[GS], Hv(static_cast<VkSampler>(s)));
	for (const auto& b: src) g[GB] = H(H(g[GB], b.address), b.size);
	for (const auto w: flat) g[GD] = H(g[GD], w);
	const auto&    l   = program.bindings;
	const uint32_t mo0 = l.memory_offset_dword, mo1 = l.BufferWordDword(); // (desplazamientos: dependen del bufer elegido)
	for (uint32_t i = 0; i < sd.size(); ++i)
		if ((i < mo0 || i >= mo1) && !PalabraMuerta(program, i, excl)) g[GD] = H(g[GD], (uint64_t {i} << 32u) | sd[i]);
}

// ---- memo de buferes de ANTES (hilo de render) ----
struct MemoBuf {
	vk::Buffer h;
	uint64_t   off = 0, epoca = ~0ull, fot = 0;
};
inline std::unordered_map<uint64_t, MemoBuf> g_memo;

inline uint64_t g_rep_fot = 0;

// ---- (12-08d) CLAVE INESTABLE (diagnostico, solo APRENDER en el hilo de render) ----
// Por POSICION del draw en el pase (clave de estado + indice): la estructura y los valores de su clave la ultima vez. Si
// la misma posicion vuelve con la misma estructura y otra clave, se cuenta que parte cambio (g_kdif): eso es lo que hace
// que la receta del fotograma anterior no sirva (log 20261208-110402: ~4800 recetas nuevas cada 5 s, tabla llena).
struct Ultima {
	const Estructura*     es = nullptr;
	std::vector<uint32_t> v[2], u[2];
};
inline std::unordered_map<uint64_t, Ultima> g_ultima;
inline void NotaClave(uint64_t pos, const Estructura& es, const uint32_t* const* vals, const uint32_t* const* ud, int32_t exento,
                      bool comparar) {
	if (g_ultima.size() > 32768) g_ultima.clear();
	auto& u = g_ultima[pos];
	if (comparar && u.es == &es) {
		uint32_t cats = 0;
		for (uint32_t st = 0; st < es.n; ++st) {
			const auto& e = es.e[st];
			if (u.v[st].size() != e.lect.size() || u.u[st].size() != e.ud.size()) continue;
			for (size_t j = 0; j < e.lect.size(); ++j) {
				if (e.mascara[j] == 0 || ((vals[st][j] ^ u.v[st][j]) & e.mascara[j]) == 0) continue;
				uint32_t cat = RnEscena::KdFija;
				for (const auto& f: e.feeds) {
					if (f.read != j) continue;
					cat = f.kind == Trace::Kind::Buffer  ? RnEscena::KdV0 + std::min<uint32_t>(f.dword, 3u)
					      : f.kind == Trace::Kind::Image ? RnEscena::KdT0 + std::min<uint32_t>(f.dword, 7u)
					                                     : RnEscena::KdS;
					break;
				}
				cats |= 1u << cat;
			}
			uint32_t bits = e.ud_clave;
			if (st == 0 && exento >= 0 && exento < 32) bits &= ~(1u << exento);
			for (uint32_t b = 0; b < e.ud.size() && b < 32; ++b)
				if ((bits >> b & 1u) != 0 && ud[st][b] != u.u[st][b]) cats |= 1u << RnEscena::KdUd;
		}
		if (cats != 0) {
			RnEscena::g_kdif_casos.fetch_add(1, std::memory_order_relaxed);
			for (uint32_t c = 0; c < RnEscena::KdN; ++c)
				if ((cats >> c & 1u) != 0) RnEscena::g_kdif[c].fetch_add(1, std::memory_order_relaxed);
		}
	}
	u.es = &es;
	for (uint32_t st = 0; st < es.n; ++st) {
		u.v[st].assign(vals[st], vals[st] + es.e[st].lect.size());
		u.u[st].assign(ud[st], ud[st] + es.e[st].ud.size());
	}
}
} // namespace RnEsc

struct RenderExecutor::RnEscenaDraw {
	const DrawCallInfo*           draw;
	const DrawRenderState*        state;
	const DrawEmitInfo*           emit;
	const DrawIndexBufferSource*  index_source;
	const PipelineCache::Pipeline* pipeline;
	vk::Pipeline                  vk_pipe;
	const RenderState*            rendering;
	const GraphicsBindings*       bindings;
	const PreparedVertexBuffers*  vertex;
	const PreparedIndexBuffer*    index;
	vk::Buffer                    args_buf;
	uint64_t                      args_off = 0;
	vk::ImageAspectFlags          feedback;
	bool                          mesh = false, flip = false;
};

namespace {
bool RnEscenaGrabarFn(void* ex, RnEscena::Pase& p) { return static_cast<RenderExecutor*>(ex)->RnEscenaGrabar(p); }
void RnEscenaFotogramaFn(void* ex) { static_cast<RenderExecutor*>(ex)->RnEscenaFotograma(); }
// Hash del estado heredado al llegar al tramo (lo que lo de delante dejo en los registros que el pase usa).
uint64_t RnEscenaPrehash(const CommandBuffer& buffer) {
	const auto& ctx = buffer.GetRegisters();
	uint64_t    h   = RnEscena::Mezcla(0x9e11, ctx.GetDepthRenderTarget().z_write_base_addr);
	h               = RnEscena::Mezcla(h, ctx.GetDepthRenderTarget().z_read_base_addr);
	for (uint32_t i = 0; i < 8; ++i) h = RnEscena::Mezcla(h, ctx.GetRenderTarget(i).base.addr);
	h = RnEscena::Mezcla(h, ctx.GetRenderTargetMask());
	return RnEscena::Mezcla(h, ctx.GetShaderRegisters().m_cbShaderMask) | 1u;
}
// (12-08d) El estado heredado UNA vez por ambito (al llegar al primer tramo o trozo suyo): con los huecos un ambito son
// muchos trozos y cada uno empezaba con lo que dejo el draw de delante (m_cbShaderMask del PS del hueco...): la misma
// receta veia un "estado previo" distinto en cada sitio (4 como mucho por receta) y ANTES fallaba. Lo que el ambito pone
// dentro ya va en la clave de estado (registros puestos en el ambito).
uint64_t RnEscenaPrehashAmbito(const CommandBuffer& buffer, const RnEscena::Pase& p) {
	static thread_local uint64_t amb = 0, val = 0;
	if (p.ambito == 0) return RnEscenaPrehash(buffer);
	if (p.ambito != amb) amb = p.ambito, val = RnEscenaPrehash(buffer);
	return val;
}
} // namespace

void RenderExecutor::RnEscenaIniciar() {
	if (RnEscena::g_ex.load(std::memory_order_acquire) != nullptr || RnEscena::Modo() < 2) return;
	if (CacheMt::Mode() == 0) {
		static bool dicho = false;
		if (!dicho) {
			dicho = true;
			std::printf("[escena-nativa] sin KYTY_CACHE_MT: no se graba nada (el hilo del juego necesita los aciertos *Mt)\n");
			std::fflush(stdout);
		}
		return;
	}
	RnEscena::g_liberar_datos = RnEsc::LiberarDatos;
	RnEscena::g_grabar        = RnEscenaGrabarFn;
	RnEscena::g_fotograma     = RnEscenaFotogramaFn;
	RnEscena::g_ex.store(this, std::memory_order_release);
	std::printf("[escena-nativa] grabador listo (recetas en el hilo de render, listas en el hilo del juego)\n");
	std::fflush(stdout);
}

void RenderExecutor::RnEscenaFotograma() {
	const uint64_t fot = RnEscena::g_fot.fetch_add(1, std::memory_order_relaxed) + 1;
	RnEscena::Suma(RnEscena::CFot);
	RnEsc::g_trozos_fot = 0;
	RnEsc::g_verif_fot  = 0;
	RnEscena::BarrerTramos(fot);
	if (RnEscena::t_fin != nullptr && RnEsc::g_rep_fot + 2 < fot) RnEscenaFin(); // (un tramo que nunca llego a su cierre)
	auto& r = RnEsc::g_retiro;
	size_t k = 0;
	for (; k < r.size() && r[k].fot + 8 <= fot; ++k) r[k].fn(r[k].p);
	if (k != 0) r.erase(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(k));
	if ((fot & 1023u) == 0) // (memo de buferes: fuera lo de hace mucho)
		for (auto it = RnEsc::g_memo.begin(); it != RnEsc::g_memo.end();)
			it = it->second.fot + 600 < fot ? RnEsc::g_memo.erase(it) : std::next(it);
	RnEscena::Informe(RnEsc::g_rec.Tamano(), RnEsc::g_estr.Tamano());
}

void RenderExecutor::RnEscenaFin() {
	if (RnEscena::t_saltar != nullptr) RnEscena::Liberar(RnEscena::t_saltar);
	if (RnEscena::t_pase != nullptr) RnEscena::Liberar(RnEscena::t_pase);
	RnEscena::t_saltar  = nullptr;
	RnEscena::t_pase    = nullptr;
	RnEscena::t_paquete = nullptr;
	RnEscena::t_fin     = nullptr;
}

// ======================================================================================================================
// (3) ANTES
// ======================================================================================================================
bool RenderExecutor::RnEscenaInicio(CommandBuffer& buffer, RnEscena::Pase* p, int32_t itype_cp) {
	using namespace RnEsc;
	RnEscenaFin();
	RnEsc::g_rep_fot = RnEscena::g_fot.load(std::memory_order_relaxed);
	auto*      d       = static_cast<Datos*>(p->datos);
	// Aprender traduce el tramo por el camino normal (sin los caminos de tabla / XPR nativo, que no publican recetas):
	// mas lento que hoy. Solo si sirve, y tras 16 fallos seguidos solo 1 de cada 16 pases.
	static uint32_t seguidos = 0;
	const auto      aprender = [&] {
		if (d != nullptr && d->lista != nullptr && !d->enviada) {
			RnEnvio::Descartar(d->lista);
			d->lista = nullptr;
		}
		// (12-08e3) Un trozo de aprender (1 draw sin lista): fuera del contador de fallos seguidos (antes, sin ningun tramo
		// sustituido, solo 1 de cada 16 aprendia: log 20261208-224034, 1570 aprendidos de 25112 trozos cada 5 s), con
		// un presupuesto de 256 draws por fotograma.
		const bool trozo = d == nullptr && p->draws.size() == 1;
		if (trozo && !p->verificar) {
			// (12-09b) 64 por fotograma (antes 256): log 20261209-042715, ~145 trozos/f por el camino lento (draw.pipeline
			// 10-17 ms en SLOW Frame) para 7 recetas nuevas en 5 s; los inutiles ya no vuelven (RnEscenaDrawHecho).
			if (RnEsc::g_trozos_fot >= 64) {
				RnEscena::g_et[RnEscena::EtTrozoSinPresupuesto].fetch_add(1, std::memory_order_relaxed);
				RnEscena::Liberar(p);
				return false;
			}
			++RnEsc::g_trozos_fot;
			RnEscena::g_et[RnEscena::EtTrozoHecho].fetch_add(1, std::memory_order_relaxed);
		} else {
			++seguidos;
			if (!p->verificar && (!p->aprender || (seguidos > 16 && seguidos % 16 != 0))) {
				RnEscena::Liberar(p); // (el tramo se traduce como siempre)
				return false;
			}
		}
		RnEscena::Suma(RnEscena::CAprender);
		RnEscena::t_pase    = p;
		RnEscena::t_fin     = p->fin;
		RnEscena::t_prehash = RnEscenaPrehashAmbito(buffer, *p);
		return false;
	};
	if (p->verificar) {
		// (12-09b) =3: cada tramo de VERIFICAR se traduce por el camino lento (sin tabla XPR); log 20261209-042715, ~10,5
		// por fotograma. Como mucho 4 por fotograma; el resto por el camino rapido, sin comparar (no se sustituye).
		if (RnEsc::g_verif_fot >= 4) {
			RnEscena::Suma(RnEscena::CVerifPresupuesto);
			if (d != nullptr && d->lista != nullptr && !d->enviada) {
				RnEnvio::Descartar(d->lista);
				d->lista = nullptr;
			}
			RnEscena::Liberar(p);
			return false;
		}
		++RnEsc::g_verif_fot;
		RnEscena::Suma(RnEscena::CVerificados);
		return aprender();
	}
	if (d == nullptr || d->lista == nullptr) return aprender();
	const uint64_t t0    = RnEnvio::AhoraNs();
	const auto     fallo = [&](RnEscena::Cuenta c) {
		RnEscena::Suma(c);
		RnEscena::Suma(RnEscena::CNsAntes, RnEnvio::AhoraNs() - t0);
		RnEscena::g_et[RnEscena::EtNsAntesFallo].fetch_add(RnEnvio::AhoraNs() - t0, std::memory_order_relaxed);
		return aprender();
	};
	if (buffer.IsInvalid() || Spec::Current() != nullptr || FrameCapture::Active() ||
	    SkipShader::g_any.load(std::memory_order_relaxed))
		return fallo(RnEscena::CAEnviar);
	// (12-08e2) el tipo de indice heredado que la lista dio por hecho (los draws sin INDEX_TYPE en el ambito)
	if (d->itype_her >= 0 && d->itype_her != itype_cp) return fallo(RnEscena::CAIndexTipo);
	// estado previo
	const uint64_t pre = RnEscenaPrehashAmbito(buffer, *p);
	for (const auto* r: d->recetas) {
		bool ok = false;
		for (uint32_t i = 0; i < r->pre_n; ++i) ok = ok || r->pre[i] == pre;
		if (!ok) return fallo(RnEscena::CAPrehash);
	}
	// pipelines vivos (los mismos que se grabaron)
	for (const auto& [pipe, vk_pipe]: d->pipes)
		if (BindPipelineHandle(*pipe) != vk_pipe) return fallo(RnEscena::CAPipeline);
	m_context.GetCommandScheduler().PopPendingOperations();
	Envio1::NoteDispatch();
	std::optional<Envio1::Scope> envio1_lock(std::in_place, Envio1::Lock);
	RenderLockGuard              lock(m_context.GetMutex());
	envio1_lock.reset();
	auto& cache   = m_context.GetTextureCache();
	auto& buffers = m_context.GetBufferCache();
	// buferes: el contenido de la CPU subido (ObtainBuffer) y el mismo VkBuffer que se grabo; memo entre fotogramas
	const uint64_t fot   = RnEscena::g_fot.load(std::memory_order_relaxed);
	const uint64_t epoca = buffers.UnregisterEpoch();
	for (const auto& b: d->bufs) {
		const uint64_t k  = Mezcla(b.addr, b.size);
		auto&          m  = g_memo[k];
		const bool     ok = m.h == b.h && m.off == b.off && m.epoca == epoca && !buffers.IsRegionCpuDirty(b.addr, b.size);
		if (!ok) {
			const auto got = buffers.ObtainBuffer(b.addr, b.size, false, b.texel);
			if (got.first == nullptr || got.first->Handle() != b.h || got.second != b.off) {
				// (12-09c) desglose: la malla (LeerListo en el grabador) y la cache (FindGpuReadBufferMt) dan otro VkBuffer
				uint64_t lo_m = 0;
				void*    gm   = (got.first != nullptr && got.first->Handle() != b.h) ? MallaNativa::LeerListo(b.addr, b.size, &lo_m) : nullptr;
				if (gm != nullptr) MallaNativa::Soltar(gm);
				RnEscena::g_et[got.first == nullptr                  ? RnEscena::EtBufNulo
				               : got.first->Handle() == b.h          ? RnEscena::EtBufOtroOff
				               : gm == static_cast<void*>(got.first) ? RnEscena::EtBufOtroVkMalla
				                                                     : RnEscena::EtBufOtroVkCache]
				    .fetch_add(1, std::memory_order_relaxed);
				m.epoca = ~0ull;
				return fallo(RnEscena::CABufer);
			}
			m.h = b.h, m.off = b.off, m.epoca = buffers.UnregisterEpoch();
		}
		m.fot = fot;
	}
	if (buffers.UnregisterEpoch() != epoca) {
		RnEscena::g_et[RnEscena::EtBufEpoca].fetch_add(1, std::memory_order_relaxed);
		return fallo(RnEscena::CABufer); // (ObtainBuffer junto buferes: otros VkBuffer)
	} // (ObtainBuffer junto buferes: otros VkBuffer)
	// (12-08d) argumentos indirectos que una imagen escribio en la GPU: el emulador los lee de la imagen (SyncGpuCleanBacking
	// en DrawIndirect; TryGpuIndirectDraw los rechaza por eso), el VkBuffer no los tiene: el tramo se traduce.
	for (const uint64_t a: d->args)
		if (cache.IsRegionGpuModified(a, 20)) {
			RnEscena::Suma(RnEscena::CAArgsImagen);
			return fallo(RnEscena::CAArgs);
		}
	// (sin DsNatLock: FindTexture / IsMetaCleared / MarkGpuWritten toman m_lock; el hilo de render con RenderLockGuard)
	// RT: vivos, con la vista grabada, sin clear de metadatos pendiente ni subida
	for (const auto* a: d->adj) {
		auto* im = cache.TryGetImage(a->id);
		if (im == nullptr || im->backing.image == nullptr || !im->registered || im->binding.needs_rebind ||
		    std::ranges::find(im->views, a->vista, &CachedImageView::view) == im->views.end() || TextureCache::RefreshPending(*im, a->desc))
			return fallo(RnEscena::CART);
		if (im->info.metadata.kind != ImageMetadataKind::None && cache.IsMetaCleared(im->info.metadata.range.address, a->capa))
			return fallo(RnEscena::CART);
	}
	// texturas: vivas, con su vista; con subida pendiente, FindTexture (la misma vista o fuera)
	for (const auto& t: d->imgs) {
		auto* im = cache.TryGetImage(t.id);
		if (im == nullptr || im->backing.image == nullptr || im->binding.needs_rebind) return fallo(RnEscena::CAImagen);
		if (TextureCache::RefreshPending(*im, t.tb->desc)) {
			if (cache.FindTexture(t.id, t.tb->desc) != t.tb->image_view) return fallo(RnEscena::CAImagen);
		} else if (std::ranges::find(im->views, t.tb->image_view, &CachedImageView::view) == im->views.end()) {
			return fallo(RnEscena::CAImagen);
		}
	}
	// todo vale: transiciones en el primario, barrera global y la lista en su sitio
	buffer.EndRendering();
	const vk::CommandBuffer cmd = buffer.Handle();
	for (const auto* a: d->adj) {
		auto& im = cache.GetImage(a->id);
		im.Transit(a->layout, a->acceso, a->rango, cmd);
		cache.MarkGpuWritten(a->id);
	}
	for (const auto& t: d->imgs) {
		auto&       im = cache.GetImage(t.id);
		const auto& v  = t.tb->desc.view_info;
		im.Transit(t.tb->layout, vk::AccessFlagBits2::eShaderRead,
		           ImageSubresourceRange {v.base_level, v.level_count, v.base_layer, v.layer_count}, cmd);
	}
	vk::MemoryBarrier2 mb {};
	mb.srcStageMask  = vk::PipelineStageFlagBits2::eAllCommands;
	mb.srcAccessMask = vk::AccessFlagBits2::eMemoryWrite;
	mb.dstStageMask  = vk::PipelineStageFlagBits2::eDrawIndirect | vk::PipelineStageFlagBits2::eIndexInput |
	                  vk::PipelineStageFlagBits2::eVertexShader | vk::PipelineStageFlagBits2::eFragmentShader;
	mb.dstAccessMask = vk::AccessFlagBits2::eIndirectCommandRead | vk::AccessFlagBits2::eIndexRead |
	                   vk::AccessFlagBits2::eShaderRead | vk::AccessFlagBits2::eUniformRead;
	vk::DependencyInfo dep {};
	dep.memoryBarrierCount = 1;
	dep.pMemoryBarriers    = &mb;
	cmd.pipelineBarrier2(dep);
	// (12-08e7) Los datos del SRT aplanado (constantes por objeto que la tabla R del draw apunta: 0xad92f0 -> 0x9819d0
	// pone el puntero (entrada & 0xffffff) << 2 + base del guion por draw; los valores detras los escribe la CPU) se
	// leyeron al cerrar el ambito; el emulador los lee al traducir el draw. Log 20261209-023615: =3 "datos" distintos =
	// "SRT aplanado" 30 de 30. Se releen aqui, en el hilo de render, justo antes de ejecutar la lista.
	uint64_t cambios = 0;
	for (const auto& rl: d->relee) {
		uint32_t v = 0;
		if (!RenderNativo::Lee(rl.addr, &v, 4)) {
			RnEscena::Suma(RnEscena::CAReleeFallo);
			return fallo(RnEscena::CAEnviar);
		}
		cambios += v != *rl.dst ? 1u : 0u;
		*rl.dst = v;
	}
	RnEscena::Suma(RnEscena::CAReleeCambio, cambios);
	RnEscena::Suma(RnEscena::CARelee, d->relee.size());
	const uint64_t t1 = RnEnvio::AhoraNs();
	RnEscena::Suma(RnEscena::CNsAntes, t1 - t0);
	if (!RnEnvio::Enviar(d->lista)) { // (la lista no lleva esperas: no pasa)
		RnEscena::Suma(RnEscena::CAEnviar);
	}
	d->enviada = true;
	d->lista   = nullptr;
	RnEscena::Suma(RnEscena::CNsEnviar, RnEnvio::AhoraNs() - t1);
	RnEscena::Suma(RnEscena::CSustituidos);
	RnEscena::Suma(RnEscena::CDNativos, d->draws);
	RnEscena::t_saltar = p;
	RnEscena::t_fin    = p->fin;
	seguidos           = 0;
	return true;
}

// ======================================================================================================================
// (2a) APRENDER (y VERIFICAR) desde ExecutePreparedDraw
// ======================================================================================================================
void RenderExecutor::RnEscenaDrawHecho(CommandBuffer& buffer, const RnEscenaDraw& x) {
	using namespace RnEsc;
	RnEscena::Pase* p      = RnEscena::t_pase;
	const uint32_t* paq    = RnEscena::t_paquete;
	RnEscena::t_paquete    = nullptr; // (una nota por paquete)
	uint64_t clave_estado  = 0;
	int32_t  idx           = -1;
	if (p == nullptr || paq == nullptr) return;
	if (RnEscena::LeerNota(paq, p->seq, &clave_estado, &idx)) idx -= p->idx_base; // (12-08c: un trozo de un tramo partido)
	else idx = -1;
	if (idx < 0 || static_cast<size_t>(idx) >= p->draws.size()) {
		RnEscena::Suma(RnEscena::CPSinNota);
		return;
	}
	const RnEscena::DrawJ& dj    = p->draws[static_cast<size_t>(idx)];
	const auto&            st    = *x.state;
	const auto&            bnd   = *x.bindings;
	const uint32_t         n     = bnd.pixel.has_value() ? 2u : 1u;
	const PreparedBindings* pb[2] {&bnd.vertex, bnd.pixel.has_value() ? &*bnd.pixel : nullptr};
	// ---- =3: lo que hizo el emulador contra lo que grabo el hilo del juego ----
	if (p->verificar && p->datos != nullptr) {
		auto* d = static_cast<Datos*>(p->datos);
		if (static_cast<size_t>(idx) < d->huellas.size() && d->huella_ok[static_cast<size_t>(idx)] != 0) {
			uint64_t g[G9] {};
			g[GP] = Hv(static_cast<VkPipeline>(x.vk_pipe));
			g[GV] = H(0x5, x.vertex->count);
			for (uint32_t i = 0; i < x.vertex->count; ++i)
				g[GV] = H(H(g[GV], Hv(static_cast<VkBuffer>(x.vertex->buffers[i]))), x.vertex->offsets[i]);
			// (12-08d) Un DRAW_INDEX_INDIRECT: la lista lee indices y argumentos en la GPU (drawIndexedIndirect sobre la base
			// de indices y la direccion de los argumentos del paquete); el emulador, segun el momento, igual
			// (TryGpuIndirectDraw) o con los argumentos leidos en la CPU (DrawIndirect: el bufer desde el primer indice y las
			// cuentas). Las dos formas dibujan lo mismo con las mismas direcciones del juego: se compara solo el tipo de indice.
			const bool ind_op = dj.op == Libs::Graphics::Pm4::IT_DRAW_INDEX_INDIRECT;
			if (ind_op) {
				g[GI] = H(0x7, static_cast<uint64_t>(x.index->type));
				g[GA] = 0x9;
			} else {
				g[GI] = H(H(H(0x7, Hv(static_cast<VkBuffer>(x.index->buffer))), x.index->offset), static_cast<uint64_t>(x.index->type));
				g[GI] = H(H(H(H(g[GI], x.draw->index_count), x.draw->instance_count), static_cast<uint32_t>(x.emit->vertex_offset)),
				          x.emit->first_instance);
				g[GA] = 0x9;
			}
			g[GR] = HuellaRT(*x.rendering);
			for (uint32_t s = 0; s < n; ++s) {
				const auto& prog = *pb[s]->runtime->program;
				HuellaEtapa(g, prog, pb[s]->images, pb[s]->samplers, pb[s]->buffer_sources, pb[s]->runtime->resources.flattened_srt,
				            pb[s]->shader_data, s == 0 ? Exento(dj) : -1);
			}
			auto& j = d->huellas[static_cast<size_t>(idx)];
			// (12-08e7) Lo grabado con los datos del SRT releidos AHORA (como ANTES antes de ejecutar): la huella de datos se
			// rehace con ellos.
			if (static_cast<size_t>(idx) < d->vdat.size() && static_cast<size_t>(idx) < d->relee_draw.size()) {
				auto&      vd = d->vdat[static_cast<size_t>(idx)];
				const auto [r0, r1] = d->relee_draw[static_cast<size_t>(idx)];
				// (la lista de un pase de VERIFICAR ya se descarto: su anillo no se toca; se relee en la copia vd.fl)
				for (uint32_t q = r0; q < r1 && q < d->relee.size(); ++q) {
					const auto& rl = d->relee[q];
					if (rl.st < 2 && rl.w < vd.fl[rl.st].size()) (void)RenderNativo::Lee(rl.addr, &vd.fl[rl.st][rl.w], 4);
				}
				if (vd.r != nullptr && r1 > r0) {
					uint64_t g2[G9] {};
					for (uint32_t s = 0; s < vd.r->n; ++s)
						HuellaEtapa(g2, *vd.r->e[s].program, {}, {}, {}, vd.fl[s], vd.sd[s], s == 0 ? Exento(dj) : -1);
					j[GD] = g2[GD];
				}
			}
			RnEscena::Suma(RnEscena::CVDraws);
			bool igual = true;
			for (uint32_t k = 0; k < G9; ++k)
				if (g[k] != j[k]) {
					igual = false;
					RnEscena::Suma(static_cast<RnEscena::Cuenta>(RnEscena::CVP + k));
				}
			if (igual) {
				RnEscena::Suma(RnEscena::CVIguales);
				if (static_cast<size_t>(idx) < d->vdat.size()) {
					const auto* vr = d->vdat[static_cast<size_t>(idx)].r;
					if (vr != nullptr && !vr->buena.exchange(true, std::memory_order_relaxed)) RnEscena::Suma(RnEscena::CVBuenas);
				}
			}
			// (12-08e6) Distinto: la receta se marca mala (sus draws ya no van en ninguna lista) y, si son "datos", que palabra.
			if (!igual && static_cast<size_t>(idx) < d->vdat.size()) {
				const auto& vd = d->vdat[static_cast<size_t>(idx)];
				if (vd.r != nullptr && !vd.r->mala.exchange(true, std::memory_order_relaxed)) RnEscena::Suma(RnEscena::CVMalas);
				if (g[GD] != j[GD]) {
					const int32_t excl = Exento(dj);
					for (uint32_t s = 0; s < n; ++s) {
						const auto& prog = *pb[s]->runtime->program;
						const auto& fe   = pb[s]->runtime->resources.flattened_srt;
						const auto& se   = pb[s]->shader_data;
						bool        f_dif = fe.size() != vd.fl[s].size();
						for (size_t w = 0; w < fe.size() && !f_dif; ++w) f_dif = fe[w] != vd.fl[s][w];
						if (f_dif) RnEscena::g_gd[RnEscena::GdFlat].fetch_add(1, std::memory_order_relaxed);
						const auto&    l   = prog.bindings;
						const uint32_t mo0 = l.memory_offset_dword, mo1 = l.BufferWordDword();
						for (uint32_t w = 0; w < se.size() && w < vd.sd[s].size(); ++w) {
							if ((w >= mo0 && w < mo1) || se[w] == vd.sd[s][w] || PalabraMuerta(prog, w, s == 0 ? excl : -1)) continue;
							RnEscena::GdWhy c = RnEscena::GdOtro;
							if (w < l.user_data_registers.size()) c = RnEscena::GdUd;
							else if (w >= l.LodStatsDword() && w < l.LodStatsDword() + l.lod_stats_count) c = RnEscena::GdLod;
							else if (w >= l.BufferWordDword() && w < l.BufferWordDword() + l.buffer_word_count) c = RnEscena::GdBufWord;
							RnEscena::g_gd[c].fetch_add(1, std::memory_order_relaxed);
						}
					}
				}
			}
			d->huella_ok[static_cast<size_t>(idx)] = 0;
		} else {
			RnEscena::Suma(RnEscena::CVPerdidos);
		}
	}
	// ---- lo que una receta no puede llevar ----
	// (12-08c) Por motivo, y la clave de estado a g_novalida: en adelante ese draw es un HUECO del tramo (lo traduce el
	// emulador entre dos listas) en vez de tumbar el tramo entero cada fotograma.
	const auto no_valida = [&](RnEscena::NoValida m) {
		RnEscena::Suma(RnEscena::CPNoValida);
		RnEscena::g_nv[m].fetch_add(1, std::memory_order_relaxed);
		bool lleno = false;
		// (permanente: lo decide el programa / la forma del draw, que van en la clave de estado; si no, por posicion)
		const bool permanente = m == RnEscena::NvMeshFlip || m == RnEscena::NvDirecto || m == RnEscena::NvIndicesCpu ||
		                        m == RnEscena::NvVertices || m == RnEscena::NvForma || m == RnEscena::NvGdsTablaUniforme ||
		                        m == RnEscena::NvBuferEscrito;
		if (permanente) {
			if (g_novalida.Buscar(clave_estado) == nullptr) (void)g_novalida.Poner(clave_estado, &g_novalida, &lleno);
		} else {
			const uintptr_t f = static_cast<uintptr_t>(RnEscena::g_fot.load(std::memory_order_relaxed)) + 1u;
			(void)g_novalida_pos.Poner(ClavePos(clave_estado, static_cast<int64_t>(idx) + p->idx_base), reinterpret_cast<const void*>(f), &lleno);
		}
	};
	namespace P4 = Libs::Graphics::Pm4;
	if (x.mesh || x.flip) return no_valida(RnEscena::NvMeshFlip);
	if (!x.emit->direct_run.empty()) return no_valida(RnEscena::NvDirecto);
	if (x.index_source->host_data != nullptr) return no_valida(RnEscena::NvIndicesCpu);
	if (x.vertex->count != 0 || st.vs_input_info.buffers_num != 0) return no_valida(RnEscena::NvVertices);
	// (12-08d) "forma": antes un DRAW_INDEX_INDIRECT valia solo si el emulador lo habia dibujado con los argumentos en la GPU
	// (TryGpuIndirectDraw, gpu_args != 0). Cuando los argumentos no estan sucios de la GPU (HasGpuDirtyBytes falso: los
	// escribio la CPU o ya se bajaron) DrawIndirect los lee en la CPU y llama a DrawIndex con las cuentas: gpu_args == 0 y
	// el draw caia en "forma" (log 20261208-110402: forma 66845 = TODOS los no validos, XPR indirectos 82 % del GBuffer).
	// La lista los lee en la GPU (drawIndexedIndirect sobre el VkBuffer de esa direccion, subido en ANTES por ObtainBuffer
	// si la CPU lo escribio): lo mismo que TryGpuIndirectDraw. Solo un run de varios argumentos (gpu_args_count != 1) o un
	// directo con argumentos no se pueden.
	{
		const bool ind_op = dj.op == P4::IT_DRAW_INDEX_INDIRECT;
		const auto forma  = [&](RnEscena::Forma f) {
			RnEscena::g_forma[f].fetch_add(1, std::memory_order_relaxed);
			no_valida(RnEscena::NvForma);
		};
		if (!x.emit->indexed) return forma(RnEscena::FNoIndexado);
		if (dj.op != P4::IT_DRAW_INDEX_OFFSET_2 && dj.op != P4::IT_DRAW_INDEX_2 && !ind_op) return forma(RnEscena::FOpcode);
		if (x.emit->gpu_args != 0 && (!ind_op || x.emit->gpu_args_count != 1)) return forma(RnEscena::FVarios);
		if (ind_op && x.emit->gpu_args == 0) {
			RnEscena::g_forma[RnEscena::FIndCpu].fetch_add(1, std::memory_order_relaxed);
			RnEscena::Suma(RnEscena::CPIndCpu);
		}
	}
	const auto& rs = *x.rendering;
	for (uint32_t i = 0; i < rs.num_color_attachments; ++i)
		if (rs.color_attachments[i].is_clear) return no_valida(RnEscena::NvClear);
	if (rs.depth_stencil_attachment.depth_clear || rs.depth_stencil_attachment.stencil_clear) return no_valida(RnEscena::NvClear);
	if (rs.depth_stencil_attachment.image_layout == vk::ImageLayout::eAttachmentFeedbackLoopOptimalEXT)
		return no_valida(RnEscena::NvFeedback);
	for (uint32_t s = 0; s < n; ++s) {
		const auto& b    = *pb[s];
		const auto& prog = *b.runtime->program;
		if (b.gds.buffer != nullptr || prog.bindings.table_block_dwords != 0 ||
		    b.runtime->resources.uniform_fill.kind != ShaderRecompiler::IR::UniformFillKind::None)
			return no_valida(RnEscena::NvGdsTablaUniforme);
		for (const auto& r: prog.info.buffers)
			if (r.written || r.atomic) return no_valida(RnEscena::NvBuferEscrito);
		for (const auto& t: b.images) {
			if (!t.image_id || t.layout == vk::ImageLayout::eUndefined || t.desc.type == TextureCache::BindingType::Storage)
				return no_valida(RnEscena::NvImagen);
			if (st.depth_info.image_id && t.image_id == st.depth_info.image_id) return no_valida(RnEscena::NvImagenRt);
			for (uint32_t i = 0; i < st.color_count; ++i)
				if (t.image_id == st.color_info[i].image_id) return no_valida(RnEscena::NvImagenRt);
		}
	}
	uint32_t publicado = 0; // (12-09b) T#/S# nuevos que este draw publico
	// (12-08e3) Publicar los T# y S# de este draw (lo que el camino normal acaba de resolver) en la tabla de la escena.
	{
		const uint64_t ep = m_context.GetTextureCache().ResolutionEpoch();
		for (uint32_t s = 0; s < n; ++s) {
			const auto& b    = *pb[s];
			const auto& prog = *b.runtime->program;
			const auto& res  = b.runtime->resources;
			for (uint32_t i = 0; i < b.images.size() && i < res.images.size() && i < prog.info.images.size(); ++i) {
				const auto& t = b.images[i];
				if (!t.image_id || t.desc.type != TextureCache::BindingType::Texture) continue;
				const uint64_t k   = ClaveTex(prog.info.images[i], res.images[i]);
				const auto*    old = static_cast<const TexE*>(g_tex_esc.Buscar(k));
				if (old != nullptr && TexImagen(old->value) == TexImagen(res.images[i]) && old->binding.image_id == t.image_id &&
				    old->binding.image_view == t.image_view && old->epoch == ep)
					continue;
				bool        lleno = false;
				const void* prev  = g_tex_esc.Poner(k, new TexE {res.images[i], t, ep}, &lleno);
				Retirar(prev, BorrarTexE);
				const TexE copia {res.images[i], t, ep};
				PonerCopia(g_tex_dir, Mezcla(reinterpret_cast<uint64_t>(&prog.info.images[i]), DirT(res.images[i])), copia);
				PonerCopia(g_tex_res, Mezcla(0x7e7u, reinterpret_cast<uint64_t>(&prog.info.images[i])), copia);
				RnEscena::g_et[RnEscena::EtTexPub].fetch_add(1, std::memory_order_relaxed);
				++publicado;
			}
			for (uint32_t i = 0; i < b.samplers.size() && i < res.samplers.size(); ++i) {
				if (!b.samplers[i]) continue;
				const uint64_t k = ClaveSmp(prog, i, res.samplers[i], b.images);
				if (g_smp_esc.Buscar(k) == static_cast<const void*>(static_cast<VkSampler>(b.samplers[i]))) continue;
				bool lleno = false;
				(void)g_smp_esc.Poner(k, static_cast<const void*>(static_cast<VkSampler>(b.samplers[i])), &lleno);
				RnEscena::g_et[RnEscena::EtSmpPub].fetch_add(1, std::memory_order_relaxed);
				++publicado;
			}
		}
	}
	// ---- user data de cada etapa como lo tiene el hilo del juego ----
	const int32_t   exento = Exento(dj);
	const uint32_t* ud[2] {pb[0]->runtime->resources.user_data.data(), n == 2 ? pb[1]->runtime->resources.user_data.data() : nullptr};
	thread_local std::vector<uint32_t> vals_t[2];
	// ---- una estructura ya conocida da la clave completa sin trazar ----
	const Estructura* es = nullptr;
	uint64_t          clave = 0;
	if (const auto* g = static_cast<const Grupo*>(g_estr.Buscar(clave_estado)); g != nullptr) {
		for (uint32_t i = 0; i < g->n && es == nullptr; ++i) {
			const Estructura* c = g->e[i];
			if (c->n != n) continue;
			bool ok = true;
			for (uint32_t s = 0; s < n && ok; ++s) {
				ok = c->e[s].program == pb[s]->runtime->program && c->e[s].ud.size() == pb[s]->runtime->resources.user_data.size();
				if (ok) {
					vals_t[s].resize(c->e[s].lect.size());
					ok = Retrazar(c->e[s], ud[s], vals_t[s].data(), nullptr);
				}
			}
			if (ok) es = c;
		}
	}
	const uint64_t pos_diag = Mezcla(clave_estado, static_cast<uint64_t>(idx + p->idx_base));
	if (es != nullptr) {
		const uint32_t* v[2] {vals_t[0].data(), vals_t[1].data()};
		clave = Clave(clave_estado, *es, v, ud, exento);
		if (auto* r = const_cast<Receta*>(static_cast<const Receta*>(g_rec.Buscar(clave)));
		    r != nullptr && r->clave == clave && r->forma == es->forma) {
			RnEscena::Suma(RnEscena::CPYaEstaba);
			r->NotaPre(RnEscena::t_prehash);
			NotaClave(pos_diag, *es, v, ud, exento, false);
			// (12-09b) Un trozo de aprender que no enseno nada (receta ya publicada, ningun T#/S# nuevo): el fotograma
			// siguiente el grabador fallaria igual y volveria a pedir el camino lento (log 20261209-042715: 138280 "ya
			// estaban" para 7 nuevas). Esa posicion pasa a HUECO sin aprender (g_novalida_pos, caduca a los 600
			// fotogramas): el emulador la traduce por su camino rapido.
			if (p->datos == nullptr && p->draws.size() == 1 && !p->verificar && publicado == 0) {
				bool            lleno = false;
				const uintptr_t f     = static_cast<uintptr_t>(RnEscena::g_fot.load(std::memory_order_relaxed)) + 1u;
				(void)g_novalida_pos.Poner(ClavePos(clave_estado, static_cast<int64_t>(idx) + p->idx_base), reinterpret_cast<const void*>(f), &lleno);
				RnEscena::Suma(RnEscena::CTrozoInutil);
			}
			return;
		}
		NotaClave(pos_diag, *es, v, ud, exento, true);
	}
	// ---- estructura nueva: la traza de verdad ----
	std::unique_ptr<Estructura> nueva;
	if (es == nullptr) {
		nueva    = std::make_unique<Estructura>();
		nueva->n = n;
		uint64_t forma = 0x3c5;
		auto&    pipes = m_context.GetPipelineCache();
		const auto& sh  = buffer.GetShaders();
		const auto& ctx = buffer.GetRegisters();
		uint64_t    base[2] {};
		{
			ShaderVertexInputInfo vi;
			ResetNativeVertexInput(vi);
			base[0] = PrepareProgram(sh.GetVs(), ctx, buffer.GetUserConfig(), vi).Base();
			if (n == 2) {
				std::array<Prospero::ColorComponentMapping, RENDER_COLOR_ATTACHMENTS_MAX> mapping {};
				for (uint32_t i = 0; i < st.color_count; i++) mapping[st.color_info[i].target_slot] = st.color_info[i].export_mapping;
				ShaderPixelInputInfo pi;
				ResetNativeStageInput(pi);
				base[1] = PrepareProgram(sh.GetPs(), ctx.GetShaderRegisters(), mapping, pi).Base();
			}
		}
		for (uint32_t s = 0; s < n; ++s) {
			auto&       e    = nueva->e[s];
			const auto& prog = *pb[s]->runtime->program;
			const auto& res  = pb[s]->runtime->resources;
			Trace       tr;
			if (!pipes.TraceStage(prog, res.user_data, base[s], tr) || tr.unrooted || tr.flat_words != res.flattened_srt.size() ||
			    tr.data_bases.size() != tr.data.size()) {
				RnEscena::Suma(RnEscena::CPTraza);
				return;
			}
			e.program    = &prog;
			e.lect       = tr.structural;
			e.datos      = tr.data;
			e.datos_base = tr.data_bases;
			e.feeds      = tr.feeds;
			e.flat_feeds = tr.flat_feeds;
			e.ud         = res.user_data;
			e.flat_words = static_cast<uint32_t>(tr.flat_words);
			e.base       = base[s];
			if (e.ud.size() > 32) {
				RnEscena::Suma(RnEscena::CPTraza);
				return;
			}
			// mascaras: lo que no es puntero cuenta; de un V#/T# sin los bits de direccion (se resuelven de nuevo)
			const size_t nl = e.lect.size();
			e.mascara.assign(nl, 0);
			e.fija.assign(nl, 0);
			std::vector<uint32_t> desc_keep(nl, 0);
			std::vector<uint8_t>  con_feed(nl, 0);
			for (const auto& f: e.feeds) {
				if (f.read >= nl) continue;
				// (12-08d) A la clave van solo los bits de un descriptor que deciden la receta: lo que especializa el programa
				// (ResourceSpecialization: V# paso, formato, seleccion de canales, base no alineada a 4; T# formato, tipo,
				// niveles base/ultimo, seleccion de canales, profundidad) y lo que el grabador no vuelve a resolver. Lo demas
				// el grabador lo resuelve otra vez por draw (V# direccion y NUM_RECORDS -> FindStorageBufferMt con el tamano
				// nuevo; T# direccion, MIN_LOD, ancho/alto, matriz, metadatos, estadisticas de mip -> ResolveTextureMt y las
				// palabras de LOD stats; antes MIN_LOD, ancho/alto, NUM_RECORDS y los metadatos iban a la clave: un valor
				// que cambia de un fotograma a otro hacia una receta nueva cada vez).
				uint32_t keep = ~0u;
				if (f.kind == Trace::Kind::Buffer) {
					keep = f.dword == 0 ? 0x3u : f.dword == 1 ? 0xffff0000u : f.dword == 2 ? 0u : ~0u;
				} else if (f.kind == Trace::Kind::Image) {
					// (12-08e8) T# palabra 3 sin BASE_LEVEL [15:12] ni LAST_LEVEL [19:16]: para una imagen MUESTREADA la
					// especializacion no los mira (ResourceMaterialization.cpp StorageMipCount: mip_count = 1 salvo
					// ImageMipMode::DynamicStorage); los cambia el streaming de mips (log: "CLAVE inestable T# 3") y cada
					// cambio era una receta nueva. La vista nueva la resuelve el grabador (tabla de la escena / aprender).
					keep = f.dword == 1 ? 0x1ff00000u : f.dword == 3 ? ~0x000ff000u : f.dword == 4 ? 0x1fffu : 0u;
				}
				desc_keep[f.read] |= keep;
				con_feed[f.read] = 1;
			}
			for (size_t j = 0; j < nl; ++j) {
				const uint8_t u = e.lect[j].use;
				if ((u & (Trace::Address | Trace::Computed | Trace::Predicate)) != 0 ||
				    ((u & Trace::Descriptor) != 0 && con_feed[j] == 0)) {
					e.fija[j]    = 1;
					e.mascara[j] = ~0u;
				} else if ((u & Trace::Descriptor) != 0) {
					e.mascara[j] = desc_keep[j];
				} else if ((u & Trace::Pointer) == 0) {
					e.fija[j]    = 1; // (solo al SRT: limpio o sin uso conocido)
					e.mascara[j] = ~0u;
				}
				// (lecturas en el SRT aplanado que no son datos: su valor va al SRT; si no son fijas, se copian de vals)
				forma = Mezcla(forma, (uint64_t {u} << 48u) ^ (uint64_t {e.lect[j].base.root} << 40u) ^ e.lect[j].base.low ^
				                          (uint64_t {e.lect[j].base.high} << 20u) ^ (e.lect[j].clean ? 1ull << 63u : 0u));
			}
			// user data: lo que la SRT lee sin ser puntero va a la clave; lo que hace falta del draw
			const auto     use  = pipes.UserDataUse(prog);
			const uint32_t len  = static_cast<uint32_t>(e.ud.size());
			const uint32_t todo = len >= 32 ? ~0u : (1u << len) - 1u;
			uint32_t       ptr  = use.pointers | (use.pointers << 1u);
			e.ud_clave          = use.read & ~ptr & todo;
			uint32_t sd         = 0;
			for (const auto reg: prog.bindings.user_data_registers)
				if (reg >= prog.user_data_base && reg - prog.user_data_base < 32) sd |= 1u << (reg - prog.user_data_base);
			for (const int32_t reg: {prog.info.vertex_offset_sgpr, prog.info.instance_offset_sgpr})
				if (reg >= static_cast<int32_t>(prog.user_data_base) && reg - static_cast<int32_t>(prog.user_data_base) < 32)
					sd |= 1u << (reg - static_cast<int32_t>(prog.user_data_base));
			e.ud_necesita = (use.read | ptr | sd) & todo;
			forma         = Mezcla(Mezcla(Mezcla(forma, reinterpret_cast<uint64_t>(&prog)), e.datos.size()), len);
			for (const auto& f: e.feeds) forma = Mezcla(forma, (uint64_t {f.read} << 32u) ^ (uint64_t(f.kind) << 24u) ^ (f.index << 8u) ^ f.dword);
			for (const auto& ff: e.flat_feeds) forma = Mezcla(forma, (uint64_t {ff.first} << 32u) | ff.second);
			vals_t[s].resize(nl);
			for (size_t j = 0; j < nl; ++j) vals_t[s][j] = e.lect[j].value;
		}
		nueva->forma = forma | 1u;
		es           = nueva.get();
		const uint32_t* v[2] {vals_t[0].data(), vals_t[1].data()};
		clave = Clave(clave_estado, *es, v, ud, exento);
	}
	// ---- la receta ----
	auto r       = std::make_unique<Receta>();
	r->clave     = clave;
	r->forma     = es->forma;
	r->pipe      = x.pipeline;
	r->vk_pipe   = x.vk_pipe;
	r->layout    = x.pipeline->pipeline_layout;
	r->dyn       = ResolveGraphicsDynamicParams(buffer, UsesIndexedViewports(st.vs_input_info), st.color_info, st.color_count, st.depth_info);
	r->feedback_on = m_context.GetGraphics().attachment_feedback_loop_enabled;
	r->feedback  = x.feedback;
	r->rendering = rs;
	r->n         = n;
	auto& cache  = m_context.GetTextureCache();
	for (uint32_t i = 0; i < st.color_count; ++i) {
		const auto& c  = st.color_info[i];
		auto*       im = cache.TryGetImage(c.image_id);
		if (im == nullptr) { RnEscena::Suma(RnEscena::CPNoValida); return; }
		const auto& v = c.desc.view_info;
		Adjunto     a;
		a.id     = c.image_id;
		a.desc   = c.desc;
		a.rango  = ImageSubresourceRange {v.base_level, v.level_count, v.base_layer, v.layer_count};
		a.layout = rs.color_attachments[i].image_layout;
		a.acceso = im->binding.attachment_access;
		a.vista  = rs.color_attachments[i].image_view;
		a.capa   = v.base_layer;
		r->adj.push_back(a);
	}
	if (st.depth_info.image_id) {
		auto* im = cache.TryGetImage(st.depth_info.image_id);
		if (im == nullptr) { RnEscena::Suma(RnEscena::CPNoValida); return; }
		const auto& v = st.depth_info.desc.view_info;
		Adjunto     a;
		a.id     = st.depth_info.image_id;
		a.desc   = st.depth_info.desc;
		a.rango  = ImageSubresourceRange {v.base_level, v.level_count, v.base_layer, v.layer_count};
		a.layout = rs.depth_stencil_attachment.image_layout;
		a.acceso = im->binding.attachment_access;
		a.vista  = rs.depth_stencil_attachment.image_view;
		a.capa   = v.base_layer;
		r->adj.push_back(a);
	}
	const auto& vs   = st.vs_input_info;
	r->fetch_embedded = vs.fetch_embedded;
	{
		const auto& prog = *vs.stage.program;
		const auto  ub   = static_cast<int32_t>(prog.user_data_base);
		if (prog.info.vertex_offset_sgpr >= ub) r->vofs = prog.info.vertex_offset_sgpr - ub;
		if (prog.info.instance_offset_sgpr >= ub) r->iofs = prog.info.instance_offset_sgpr - ub;
	}
	r->inst      = x.draw->instance_count;
	r->itype     = x.index->type == vk::IndexType::eUint32 ? 1 : 0; // (8 bits: NvIndicesCpu, no llega aqui)
	r->geoff     = buffer.GetUserConfig().GetIndexOffset();
	r->align     = m_context.GetGraphics().StorageMinAlignment();
	r->max_range = m_context.GetGraphics().GetPhysicalDeviceProperties().limits.maxStorageBufferRange;
	r->null_buf  = m_context.GetBufferCache().GetBuffer(NULL_BUFFER_ID).Handle();
	for (uint32_t s = 0; s < n; ++s) {
		auto&       e    = r->e[s];
		const auto& b    = *pb[s];
		const auto& res  = b.runtime->resources;
		const auto& prog = *b.runtime->program;
		e.program        = &prog;
		e.buf_v          = res.buffers;
		e.img_v          = res.images;
		e.smp_v          = res.samplers;
		e.buf_src        = b.buffer_sources;
		e.buf_view       = b.buffers;
		e.img            = b.images;
		e.smp            = b.samplers;
		e.shader_data    = b.shader_data;
		e.flat           = res.flattened_srt;
		e.flat_bind      = ShaderRecompiler::IR::FindBinding(prog.bindings, BKind::FlattenedSrt) != nullptr;
		e.sd_bind        = ShaderRecompiler::IR::FindBinding(prog.bindings, BKind::ShaderData) != nullptr;
		if (auto lp = m_context.GetPipelineCache().LinearPlan(prog);
		    lp != nullptr && lp->control_variants.empty() && lp->function != nullptr &&
		    lp->descriptor_sizes.size() == prog.info.buffers.size() + prog.info.images.size() + prog.info.samplers.size() &&
		    lp->flat_words.size() == e.flat.size())
			e.plan = std::move(lp);
		if (e.buf_src.size() != prog.info.buffers.size() || e.buf_view.size() != prog.info.buffers.size()) { RnEscena::Suma(RnEscena::CPNoValida); return; }
		e.buf_ajuste.resize(prog.info.buffers.size());
		for (uint32_t i = 0; i < prog.info.buffers.size(); ++i) {
			const uint32_t dw = prog.bindings.memory_offset_dword + i / 4u;
			e.buf_ajuste[i]   = dw < e.shader_data.size() ? (e.shader_data[dw] >> ((i % 4u) * 8u)) & 0xffu : 0u;
		}
	}
	r->NotaPre(RnEscena::t_prehash);
	// ---- publicar (estructura y receta) ----
	if (nueva != nullptr) {
		const auto* viejo = static_cast<const Grupo*>(g_estr.Buscar(clave_estado));
		auto        g     = std::make_unique<Grupo>();
		if (viejo != nullptr) *g = *viejo;
		const Estructura* fuera = nullptr;
		if (g->n == 4) {
			fuera = g->e[0];
			std::memmove(&g->e[0], &g->e[1], 3 * sizeof(g->e[0]));
			g->n = 3;
		}
		g->e[g->n++] = nueva.get();
		bool        lleno = false;
		const void* prev  = g_estr.Poner(clave_estado, g.get(), &lleno);
		if (lleno) {
			RnEscena::Suma(RnEscena::CPLlena);
			return;
		}
		(void)nueva.release();
		(void)g.release();
		Retirar(prev, BorrarGrupo);
		Retirar(fuera, BorrarEstructura);
		RnEscena::Suma(RnEscena::CPEstructuras);
	}
	bool        lleno = false;
	const void* prev  = g_rec.Poner(clave, r.get(), &lleno);
	if (lleno) {
		RnEscena::Suma(RnEscena::CPLlena);
		return;
	}
	(void)r.release();
	if (prev != nullptr) RnEscena::Suma(RnEscena::CPReemplazos);
	Retirar(prev, BorrarReceta);
	RnEscena::Suma(RnEscena::CPRecetas);
}

// ======================================================================================================================
// (2b) GRABAR en el hilo del juego
// ======================================================================================================================
namespace RnEsc {
// Los pools de descriptores del hilo: se reciclan cuando la GPU acabo las listas que los usaron (AlReciclar).
// (Uno por hilo, en el monton y sin liberar: los avisos de reciclado pueden llegar despues de que el hilo acabe, y sus
// pools no se destruyen mientras la GPU pueda usarlos.)
struct Hilo {
	std::unique_ptr<DescriptorSetBuilderMt> builder;
	std::atomic<uint64_t>                   hecha {0};
	uint64_t                                gen = 0;
};
inline thread_local Hilo* t_hilo = nullptr;
struct Aviso {
	Hilo*    h;
	uint64_t gen;
};
inline void Reciclada(void* p) {
	auto*    a    = static_cast<Aviso*>(p);
	uint64_t prev = a->h->hecha.load(std::memory_order_relaxed);
	while (a->gen > prev && !a->h->hecha.compare_exchange_weak(prev, a->gen, std::memory_order_relaxed)) {}
	delete a;
}
} // namespace RnEsc

bool RenderExecutor::RnEscenaGrabar(RnEscena::Pase& p) {
	using namespace RnEsc;
	namespace P4 = Libs::Graphics::Pm4;
	if (CacheMt::Mode() == 0) return false;
	auto& D  = RnEnvio::Vk();
	auto  dt = std::make_unique<Datos>();
	if (t_hilo == nullptr) t_hilo = new Hilo;
	auto& h = *t_hilo;
	if (h.builder == nullptr) h.builder = std::make_unique<DescriptorSetBuilderMt>(m_context);
	h.builder->Recycle(h.hecha.load(std::memory_order_relaxed));
	const uint64_t gen = ++h.gen;
	RnEnvio::Lista* l  = RnEnvio::Abrir("GBuffer (escena nativa)");
	if (l == nullptr) {
		RnEscena::Suma(RnEscena::CJSinLista);
		return false;
	}
	dt->lista = l;
	RnEnvio::AlReciclar(l, Reciclada, new Aviso {&h, gen});
	const VkCommandBuffer vcb = RnEnvio::Comandos(l);
	if (vcb == VK_NULL_HANDLE) {
		RnEscena::Suma(RnEscena::CJSinLista);
		RnEnvio::Descartar(l);
		return false;
	}
	const vk::CommandBuffer cb(vcb);
	bool                    verif = p.verificar;
	if (verif) {
		dt->huellas.assign(p.draws.size(), {});
		dt->huella_ok.assign(p.draws.size(), 0);
		dt->vdat.assign(p.draws.size(), {});
		dt->relee_draw.assign(p.draws.size(), {0u, 0u});
	}
	auto& buffers = m_context.GetBufferCache();
	// estado de la grabacion
	const RenderState*    rend_actual = nullptr;
	vk::Pipeline          pipe_actual;
	ResolvedDynamicState  held {};
	bool                  held_ok = false;
	bool                  fb_set  = false;
	vk::ImageAspectFlags  fb_actual;
	thread_local std::vector<uint32_t>        vals[2], flat[2], udv[2];
	thread_local std::vector<uint64_t>        dirs_t[2];
	thread_local ShaderStageRuntime           rt[2];
	thread_local PreparedBindings             prep[2];
	thread_local std::vector<DescValue>       bv, iv, sv;
	const auto fallo = [&](RnEscena::Cuenta c) {
		RnEscena::Suma(c);
		// (lo que la traduccion del tramo ensena: estructuras, recetas, buferes/texturas/samplers que el hilo de render
		// resuelve y publica; lo demas -forma del draw, user data heredado, indices- no cambia aprendiendo)
		p.aprender = c == RnEscena::CJSinEstructura || c == RnEscena::CJSinReceta || c == RnEscena::CJTraza ||
		             c == RnEscena::CJImagenes || c == RnEscena::CJDescriptores || c == RnEscena::CJBuferes;
		RnEnvio::Descartar(l);
		dt->lista = nullptr;
		return false;
	};
	const auto nota_buf = [&](uint64_t a, uint64_t s, vk::Buffer hb, uint64_t off, bool texel = false) {
		dt->bufs.push_back({a, s, hb, off, texel});
	};
	// (12-08e4) El VkBuffer que el emulador usaria para [a, a+s) leido por la GPU: ObtainBuffer devuelve, ANTES que la cache,
	// el VkBuffer propio del bloque de MALLA-NATIVA (bufferCache.cpp: `return {native, vaddr - page_lo}`) para lo que no
	// es escritura ni bufer de texel. El grabador usaba siempre el de la cache: otro VkBuffer -> =3 "indices" distintos
	// (1165 de 1395, log 20261208-232218) y ANTES "bufer" 1882 (ObtainBuffer da el de la malla). Ahora igual que el
	// emulador: MallaNativa::LeerListo (fijado hasta que el trozo de la lista se recicle) y si no, la cache.
	const auto buscar_gpu = [&](uint64_t a, uint64_t s, bool texel, vk::Buffer& hb, uint64_t& off, bool* pend) -> int {
		*pend = false;
		if (!texel && MallaNativa::On()) {
			uint64_t lo = 0;
			if (void* g = MallaNativa::LeerListo(a, s, &lo); g != nullptr) {
				RnEnvio::AlReciclar(l, &MallaNativa::SoltarCb, g);
				hb  = static_cast<Buffer*>(g)->Handle();
				off = a - lo;
				RnEscena::Suma(RnEscena::CJMalla);
				return hb ? 0 : 1;
			}
		}
		return buffers.FindGpuReadBufferMt(a, s, hb, off, pend);
	};
	for (size_t di = 0; di < p.draws.size(); ++di) {
		const auto& d = p.draws[di];
		// (lo que el emulador no dibuja: DrawIndex sale sin hacer nada con 0 indices o 0 instancias)
		if ((d.op == P4::IT_DRAW_INDEX_OFFSET_2 && d.len >= 4 && d.pk[3] == 0) || (d.op == P4::IT_DRAW_INDEX_2 && d.len >= 5 && d.pk[4] == 0) ||
		    (d.op != P4::IT_DRAW_INDEX_INDIRECT && d.ninst_set && d.ninst == 0)) {
			if (verif) dt->huella_ok[di] = 0;
			continue;
		}
		// (12-08c) HUECO: un draw que la lista no puede llevar (no valida al aprender, o indices / buferes / imagenes /
		// descriptores / forma que no se resuelven aqui) para la grabacion: lo grabado hasta aqui es un tramo, este draw lo
		// traduce el emulador en su sitio y lo de detras es otro tramo (rn-escena.cpp OnClose). Antes: el tramo ENTERO fuera.
		const size_t n_bufs = dt->bufs.size(), n_imgs = dt->imgs.size(), n_relee = dt->relee.size();
#define RN_ESC_HUECO(c)                                                                                                           \
	do {                                                                                                                          \
		RnEscena::Suma(c);                                                                                                        \
		p.hueco = static_cast<int32_t>(di);                                                                                       \
		dt->bufs.erase(dt->bufs.begin() + static_cast<std::ptrdiff_t>(n_bufs), dt->bufs.end());                                   \
		dt->imgs.erase(dt->imgs.begin() + static_cast<std::ptrdiff_t>(n_imgs), dt->imgs.end());                                   \
		dt->relee.resize(n_relee);                                                                                                \
		goto hueco_l;                                                                                                             \
	} while (false)
		// (12-08d) Lo que falta y la traduccion ensena (estructura, receta, traza): HUECO con trozo de aprender (OnClose
		// registra ese draw solo, sin lista, y el hilo de render lo traduce aprendiendo) en vez de tirar el tramo entero.
#define RN_ESC_FALTA(c)                                                                                                           \
	do {                                                                                                                          \
		RnEscena::Suma(RnEscena::CHuecosFalta);                                                                                   \
		p.hueco_aprender = true;                                                                                                  \
		RN_ESC_HUECO(c);                                                                                                          \
	} while (false)
		{
			bool por_pos = false;
			if (EsHueco(d.clave, static_cast<int64_t>(p.idx_base) + static_cast<int64_t>(di), &por_pos))
				RN_ESC_HUECO(RnEscena::CHuecosNoValida);
		}
		// ---- estructura + traza con el user data del draw ----
		const auto* g = static_cast<const Grupo*>(g_estr.Buscar(d.clave));
		if (g == nullptr) RN_ESC_FALTA(RnEscena::CJSinEstructura);
		const int32_t     exento = Exento(d);
		const Estructura* es     = nullptr;
		bool              falta_ud = false;
		for (uint32_t gi = 0; gi < g->n && es == nullptr; ++gi) {
			const Estructura* c  = g->e[gi];
			bool              ok = true;
			for (uint32_t s = 0; s < c->n && ok; ++s) {
				const auto&     e   = c->e[s];
				const uint32_t  set = s == 0 ? d.ud_gs_set : d.ud_ps_set;
				const uint32_t* src = s == 0 ? d.ud_gs : d.ud_ps;
				uint32_t        nec = e.ud_necesita;
				if (s == 0 && exento >= 0) nec &= ~(1u << exento);
				if ((nec & ~set) != 0) {
					ok       = false;
					falta_ud = true;
					break;
				}
				udv[s].resize(e.ud.size());
				for (uint32_t k = 0; k < e.ud.size(); ++k) udv[s][k] = (set >> k & 1u) != 0 ? src[k] : e.ud[k];
				vals[s].resize(e.lect.size());
				flat[s].resize(e.flat_words);
				dirs_t[s].resize(e.datos.size());
				ok = Retrazar(e, udv[s].data(), vals[s].data(), flat[s].data(), dirs_t[s].data());
			}
			if (ok) es = c;
		}
		if (es == nullptr) {
			if (falta_ud) { // (user data heredado de antes del ambito: la traduccion no lo ensena; el draw lo hace el emulador)
				RnEscena::Suma(RnEscena::CHuecosUd);
				RN_ESC_HUECO(RnEscena::CJUserData);
			}
			RN_ESC_FALTA(RnEscena::CJTraza);
		}
		const uint32_t* vp[2] {vals[0].data(), vals[1].data()};
		const uint32_t* up[2] {udv[0].data(), udv[1].data()};
		const uint64_t  clave = Clave(d.clave, *es, vp, up, exento);
		auto*           r     = const_cast<Receta*>(static_cast<const Receta*>(g_rec.Buscar(clave)));
		if (r == nullptr || r->clave != clave || r->forma != es->forma || r->n != es->n) {
			RnEscena::Suma(r == nullptr ? RnEscena::CSrNinguna : r->clave != clave ? RnEscena::CSrOtraClave : RnEscena::CSrForma);
			RN_ESC_FALTA(RnEscena::CJSinReceta);
		}
		if (r->mala.load(std::memory_order_relaxed) && !verif) RN_ESC_HUECO(RnEscena::CJMala); // (12-08e6: =3 la vio distinta)
		// (12-08e7) =3: una receta no va en una lista sustituida hasta que VERIFICAR haya visto un draw suyo IGUAL
		// (12-08e10) Antes era un hueco (log 20261209-031714: 50028 draws "sin verificar" al emulador, 3 recetas verificadas
		// por ventana: solo 1 de cada 16 ambitos verificaba). Ahora el TROZO pasa a VERIFICAR en el acto (huellas desde este
		// draw): no se sustituye, el emulador lo traduce y cada draw se compara; la receta queda verificada al primer IGUAL.
		if (!verif && RnEscena::Modo() == 3 && !r->buena.load(std::memory_order_relaxed)) {
			RnEscena::Suma(RnEscena::CJSinVerificar);
			verif       = true;
			p.verificar = true;
			dt->huellas.assign(p.draws.size(), {});
			dt->huella_ok.assign(p.draws.size(), 0);
			dt->vdat.assign(p.draws.size(), {});
			dt->relee_draw.assign(p.draws.size(), {0u, 0u});
		}
		// ---- indices / argumentos ----
		const auto idx_mal = [](RnEscena::IdxWhy w) { RnEscena::g_idx[w].fetch_add(1, std::memory_order_relaxed); };
		// (12-08e2) El tipo de indice (INDEX_TYPE) es estado del procesador que NO se pone en el ambito GBuffer: la sombra lo
		// pone a -1 al abrir la captura (render-nativo.h Shadow::Reset) y solo lo cambia un IT_INDEX_TYPE o VGT_INDEX_TYPE
		// dentro (log 20261208-215509: "tipo" 24840 de los descartes de indices; NvIndicesCpu 0 = ninguno era de 8 bits). El
		// emulador usa el que quedo de antes (m_index_type_and_size). Ahora: el de la receta (con el que el emulador lo
		// dibujo al aprender); ANTES comprueba que el del procesador al llegar al tramo sea ese (si no, el tramo se traduce).
		int32_t it = d.itype;
		if (it < 0) {
			it = r->itype;
			if (it != 0 && it != 1) {
				idx_mal(RnEscena::IwTipoOtro);
				RN_ESC_HUECO(RnEscena::CJIndices);
			}
			if (dt->itype_her >= 0 && dt->itype_her != it) {
				idx_mal(RnEscena::IwTipoMezcla);
				RN_ESC_HUECO(RnEscena::CJIndices);
			}
			dt->itype_her = it;
			idx_mal(RnEscena::IwTipoHeredado);
		} else if (it != 0 && it != 1) {
			idx_mal(it == 2 ? RnEscena::IwTipo8 : RnEscena::IwTipoOtro);
			RN_ESC_HUECO(RnEscena::CJIndices);
		}
		const uint32_t      isz   = it == 1 ? 4u : 2u;
		const vk::IndexType itype = it == 1 ? vk::IndexType::eUint32 : vk::IndexType::eUint16;
		uint64_t            iaddr = 0, ibytes = 0, aaddr = 0;
		uint32_t            icount = 0;
		if (d.op == P4::IT_DRAW_INDEX_OFFSET_2 && d.len >= 4 && d.idx_set) {
			iaddr  = d.idx + uint64_t {d.pk[2]} * isz;
			icount = d.pk[3];
			ibytes = uint64_t {icount} * isz;
		} else if (d.op == P4::IT_DRAW_INDEX_2 && d.len >= 5) {
			iaddr  = uint64_t {d.pk[2]} | uint64_t {d.pk[3]} << 32u;
			icount = d.pk[4];
			ibytes = uint64_t {icount} * isz;
		} else if (d.op == P4::IT_DRAW_INDEX_INDIRECT && d.len >= 5 && d.idx_set && d.isize_set && d.args_set) {
			iaddr  = d.idx;
			ibytes = uint64_t {d.isize} * isz;
			aaddr  = d.args + d.pk[1];
			if ((aaddr & 3u) != 0) RN_ESC_HUECO(RnEscena::CJDraw);
		} else {
			RN_ESC_HUECO(RnEscena::CJDraw);
		}
		if (iaddr == 0 || ibytes == 0) {
			idx_mal(RnEscena::IwSinDir);
			RN_ESC_HUECO(RnEscena::CJIndices);
		}
		// (12-08e) Indices y argumentos solo los lee la GPU: el VkBuffer registrado que cubre el rango (el mismo que
		// ObtainBuffer da al emulador: TryGpuIndirectDraw / la tabla XPR enlazan la base con INDEX_BUFFER_SIZE entero). Antes
		// FindStorageBufferMt los rechazaba tambien con una LECTURA DE VUELTA pendiente en el rango (memoria que escribio la
		// GPU -el cull del XPR escribe indices y argumentos- bajando a la memoria del juego): log 20261208-211203, "indices"
		// 35128 de 37500 huecos, ~94 por ambito = los XPR. Para la GPU eso no importa: el VkBuffer ya tiene los datos; ANTES
		// valida en el hilo de render con ObtainBuffer que sea el mismo VkBuffer y desplazamiento.
		vk::Buffer ib, ab;
		uint64_t   ioff = 0, aoff = 0;
		{
			bool      pend = false;
			const int why  = buscar_gpu(iaddr, ibytes, false, ib, ioff, &pend);
			if (why != 0) {
				idx_mal(why == 1 ? RnEscena::IwIdxSinBufer : RnEscena::IwIdxFuera);
				RN_ESC_HUECO(RnEscena::CJIndices);
			}
			if (ioff % isz != 0) {
				idx_mal(RnEscena::IwIdxAlin);
				RN_ESC_HUECO(RnEscena::CJIndices);
			}
			if (pend) idx_mal(RnEscena::IwPendIdx);
		}
		if (aaddr != 0) {
			bool      pend = false;
			const int why  = buscar_gpu(aaddr, 20, false, ab, aoff, &pend);
			if (why != 0) {
				idx_mal(why == 1 ? RnEscena::IwArgSinBufer : RnEscena::IwArgFuera);
				RN_ESC_HUECO(RnEscena::CJIndices);
			}
			if (pend) idx_mal(RnEscena::IwPendArg);
		}
		nota_buf(iaddr, ibytes, ib, ioff);
		if (aaddr != 0) nota_buf(aaddr, 20, ab, aoff);
		// ---- descriptores de cada etapa ----
		std::array<const PreparedBindings*, 2> pr {};
		for (uint32_t s = 0; s < r->n; ++s) {
			const auto& er   = r->e[s];
			const auto& ee   = es->e[s];
			const auto& prog = *er.program;
			if (ee.program != er.program) {
				RnEscena::Suma(RnEscena::CSrPrograma);
				RN_ESC_FALTA(RnEscena::CJSinReceta);
			}
			bv = er.buf_v, iv = er.img_v, sv = er.smp_v;
			for (const auto& f: ee.feeds) {
				auto* tgt = f.kind == Trace::Kind::Buffer ? &bv : f.kind == Trace::Kind::Image ? &iv : &sv;
				if (f.index >= tgt->size() || f.dword >= 8 || f.read >= vals[s].size()) RN_ESC_FALTA(RnEscena::CJTraza);
				(*tgt)[f.index].dwords[f.dword] = vals[s][f.read];
			}
			// (12-08e11) El plan del emulador evaluado aqui: cada palabra de descriptor que el plan calcula (no solo las
			// copiadas de una lectura: las de user data, constantes, calculadas) sale como en MaterializeResources. Antes
			// esas palabras se quedaban con el valor APRENDIDO: un T# de otro objeto con esas palabras distintas no estaba en
			// la tabla de la escena (publicada con el valor del emulador) -> "sin entrada" 13255 en 031714 para siempre.
			bool plan_ok = false;
			if (er.plan != nullptr) {
				using LP = ShaderRecompiler::IR::LinearSrtPlan;
				const LP& lp = *er.plan;
				const ShaderRecompiler::IR::SrtRuntime srt {
				    .user_data                  = std::span<const uint32_t>(udv[s].data(), udv[s].size()),
				    .shader_base                = ee.base,
				    .read_memory                = LeeSrt,
				    .read_specialization_memory = LeeSrt,
				    .sync_memory                = SyncSrt,
				    .try_read_memory_span       = SpanSrt,
				};
				thread_local std::vector<uint64_t> pv;
				pv.assign(lp.nodes.size(), 0);
				if (!lp.function(&srt, pv.data())) {
					RnEscena::Suma(RnEscena::CPlanFallo);
					RN_ESC_FALTA(RnEscena::CJTraza);
				}
				const size_t nb = bv.size(), ni = iv.size();
				size_t       word = 0;
				uint64_t     corr = 0;
				for (size_t src = 0; src < lp.descriptor_sizes.size(); ++src)
					for (uint32_t dw = 0; dw < lp.descriptor_sizes[src]; ++dw, ++word) {
						if (word >= lp.descriptor_words.size()) break;
						const uint32_t node = lp.descriptor_words[word];
						if (node == UINT32_MAX || node >= pv.size() || dw >= 8) continue;
						DescValue* t = src < nb ? &bv[src] : src < nb + ni ? &iv[src - nb] : (src - nb - ni < sv.size() ? &sv[src - nb - ni] : nullptr);
						if (t == nullptr) continue;
						const auto v = static_cast<uint32_t>(pv[node]);
						corr += t->dwords[dw] != v ? 1u : 0u;
						t->dwords[dw] = v;
					}
				auto& flp = flat[s];
				for (size_t w = 0; w < lp.flat_words.size() && w < flp.size(); ++w)
					if (lp.flat_words[w] != UINT32_MAX && lp.flat_words[w] < pv.size()) flp[w] = static_cast<uint32_t>(pv[lp.flat_words[w]]);
				RnEscena::Suma(RnEscena::CPlanEval);
				RnEscena::Suma(RnEscena::CPlanCorrige, corr);
				plan_ok = true;
			}
			auto& pb = prep[s];
			rt[s].program = &prog;
			pb.runtime    = &rt[s];
			pb.buffer_sources.clear();
			pb.buffers.clear();
			pb.images.clear();
			pb.samplers.clear();
			pb.gds           = vk::DescriptorBufferInfo {nullptr, 0, VK_WHOLE_SIZE};
			pb.flattened_srt = vk::DescriptorBufferInfo {};
			pb.shader_data_buffer = vk::DescriptorBufferInfo {};
			pb.shader_data   = er.shader_data;
			const auto& lay  = prog.bindings;
			// user data al shader data
			for (size_t k = 0; k < lay.user_data_registers.size() && k < pb.shader_data.size(); ++k) {
				const uint32_t reg = lay.user_data_registers[k];
				if (reg >= prog.user_data_base && reg - prog.user_data_base < udv[s].size()) pb.shader_data[k] = udv[s][reg - prog.user_data_base];
			}
			if (lay.memory_offset_dword > pb.shader_data.size()) {
				RnEscena::g_dw[RnEscena::DwMemOff].fetch_add(1, std::memory_order_relaxed); RN_ESC_HUECO(RnEscena::CJDescriptores);
			}
			std::fill(pb.shader_data.begin() + lay.memory_offset_dword, pb.shader_data.end(), 0u);
			// imagenes (antes: la LOD stats las lee de los T# nuevos)
			for (uint32_t i = 0; i < iv.size(); ++i) {
				if (iv[i] == er.img_v[i]) {
					pb.images.push_back(er.img[i]);
					dt->imgs.push_back({er.img[i].image_id, &er.img[i]});
					continue;
				}
				TextureBinding tb;
				// (12-08e2) ResolveTextureMt solo encuentra lo que el CAMINO NORMAL del hilo de render publico (ResolveTexture ->
				// DescMtPublishTexture, descriptors.cpp); el GBuffer fuera de APRENDER va por la tabla XPR (TryNativeXprDraws,
				// table-xpr.inc no llama a ResolveTexture): sus T# nunca se publicaban -> "T# sin resolver" 10697 y el draw era
				// un hueco que la tabla traducia sin publicar nada, para siempre. Ahora: (1) una entrada de otra epoca vale si
				// nada se registro sobre sus paginas (anillo, como TryReuseSampledImage en modo paginas); (2) si no hay
				// entrada, el hueco APRENDE (trozo de 1 draw por el camino normal: publica el T#) y el fotograma siguiente vale.
				int why = 0;
				bool de_escena = false;
				int  pk_diag   = -1; // (-1 sin entrada en la tabla de la escena, -2 otro T# en su hueco, si no lo que dio Peek)
				const auto* te_diag = static_cast<const TexE*>(g_tex_esc.Buscar(ClaveTex(prog.info.images[i], iv[i])));
				if (te_diag != nullptr && !(TexImagen(te_diag->value) == TexImagen(iv[i]))) pk_diag = -2;
				if (const auto* te = te_diag; te != nullptr && TexImagen(te->value) == TexImagen(iv[i])) {
					vk::ImageLayout lay = vk::ImageLayout::eUndefined;
					// (12-08e5) antes solo con la prueba de paginas: con el streaming el anillo de registros (8192) no llegaba a
					// la epoca de la entrada o tocaba sus paginas y la entrada "ya no valia" (log 20261209-015105: 20515 de
					// 91639) aunque la imagen fuera la misma; ahora tambien por identidad (registrada, mismo respaldo y
					// recursos, sin re-enlazar ni ser destino), como las cachés de la tabla XPR (IsSampledImageCurrent).
					const int pk = m_context.GetTextureCache().PeekSampledImageMt(te->binding.image_id, te->binding.desc, te->epoch,
					                                                              lay, true, true);
					pk_diag = pk;
					if (pk == 3) RnEscena::g_et[RnEscena::EtTexIdentidad].fetch_add(1, std::memory_order_relaxed);
					// (12-08e9) destino de render / general: aprender no lo cambia (antes ~20000 "imagen ya no vale" por
					// ventana volvian a aprender cada fotograma); el draw lo hace el emulador
					if (pk == 4) RN_ESC_HUECO(RnEscena::CJTexDestino);
					if (pk == 1 || pk == 3) {
						tb         = te->binding;
						tb.layout  = lay;
						de_escena  = true;
						RnEscena::g_et[RnEscena::EtTexHit].fetch_add(1, std::memory_order_relaxed);
					} else {
						RnEscena::g_et[RnEscena::EtTexMal].fetch_add(1, std::memory_order_relaxed);
					}
				}
				if (!de_escena && !ResolveTextureMt(prog.info.images[i], iv[i], tb, true, &why)) {
					static constexpr RnEscena::ImgWhy m[6] {RnEscena::ImImagenMal, RnEscena::ImNoMuestreada, RnEscena::ImSinEstado,
					                                        RnEscena::ImSinEntrada, RnEscena::ImEpoca, RnEscena::ImImagenMal};
					RnEscena::g_img[m[why >= 0 && why < 6 ? why : 0]].fetch_add(1, std::memory_order_relaxed);
					if (why == 3) VolcarSinEntrada(prog, i, iv[i], pk_diag);
					if (why == 1) RN_ESC_HUECO(RnEscena::CJImagenes);
					RN_ESC_FALTA(RnEscena::CJImagenes);
				}
				if (!tb.image_id || tb.layout == vk::ImageLayout::eUndefined || tb.desc.type == TextureCache::BindingType::Storage) {
					RnEscena::g_img[RnEscena::ImNoUsable].fetch_add(1, std::memory_order_relaxed);
					RN_ESC_HUECO(RnEscena::CJImagenes);
				}
				dt->tb_propias.push_back(tb);
				dt->imgs.push_back({tb.image_id, &dt->tb_propias.back()});
				pb.images.push_back(std::move(tb));
			}
			for (uint32_t i = 0; i < lay.lod_stats_count && i < iv.size(); ++i) {
				const auto t = DecodeNativeDescriptor<ShaderTextureResource>(iv[i]);
				pb.shader_data[lay.LodStatsDword() + i] =
				    t.MipStatsCntEn() ? (0x80000000u | t.MipStatsCntId() | (uint32_t(t.BaseLevel()) << 8u) | (uint32_t(t.MinLodWarn5()) << 12u)) : 0u;
			}
			for (uint32_t i = 0; i < sv.size(); ++i) {
				if (sv[i] == er.smp_v[i] && iv == er.img_v) {
					pb.samplers.push_back(er.smp[i]);
					continue;
				}
				vk::Sampler sm;
				if (const void* e = g_smp_esc.Buscar(ClaveSmp(prog, i, sv[i], pb.images)); e != nullptr) {
					sm = vk::Sampler(static_cast<VkSampler>(const_cast<void*>(e)));
					RnEscena::g_et[RnEscena::EtSmpHit].fetch_add(1, std::memory_order_relaxed);
				} else if (!ResolveSamplerMt(prog, i, sv[i], pb.images, sm) || !sm) {
					RnEscena::g_dw[RnEscena::DwSampler].fetch_add(1, std::memory_order_relaxed);
					RN_ESC_FALTA(RnEscena::CJDescriptores); // (el trozo de aprender publica el S#)
				}
				pb.samplers.push_back(sm);
			}
			// buferes
			for (uint32_t i = 0; i < bv.size(); ++i) {
				const auto     vd   = DecodeNativeDescriptor<ShaderBufferResource>(bv[i]);
				const uint64_t addr = vd.Base48();
				const uint64_t req  = vd.Stride() != 0 ? uint64_t {vd.Stride()} * vd.NumRecords() : vd.NumRecords();
				const uint64_t size = (addr == 0 || req == 0) ? 0 : Libs::LibKernel::Memory::ClampRangeSize(addr, req);
				uint32_t       ajuste = 0;
				vk::DescriptorBufferInfo view;
				if (size == 0) {
					view = {r->null_buf, 0, 16};
					pb.buffer_sources.push_back({});
				} else {
					// (12-08e10) sin atajo por el VkBuffer aprendido (er.buf_view): podia ser de antes de una fusion o de la
					// otra via (malla / cache) que la de hoy; ANTES lo rechazaba ("bufer" 2702 en 031714). Siempre la busqueda
					// de ahora, como ObtainBuffer.
					vk::Buffer hb;
					uint64_t   off = 0;
					// (12-08e3) como los indices: una lectura de vuelta pendiente no impide usar el VkBuffer (lo lee la GPU;
					// lo que la CPU escribio lo sube ANTES con ObtainBuffer)
					bool pend_b = false;
					const bool texel_b = i < prog.info.buffers.size() && prog.info.buffers[i].formatted;
					const int  bw      = size <= r->max_range ? buscar_gpu(addr, size, texel_b, hb, off, &pend_b) : 1;
					if (bw == 0) {
						const uint64_t al = off - off % r->align;
						if (off - al >= 256) {
							RnEscena::g_dw[RnEscena::DwBufAlin].fetch_add(1, std::memory_order_relaxed); RN_ESC_HUECO(RnEscena::CJBuferes);
						}
						ajuste = static_cast<uint32_t>(off - al);
						view   = {hb, al, size + ajuste};
						nota_buf(addr, size, hb, off, texel_b);
					} else if (size <= 4096) { // (memoria de la CPU sin bufer registrado: copia al anillo)
						const auto up = RnEnvio::Subir(l, size, r->align);
						if (up.cpu == nullptr) return fallo(RnEscena::CJAnillo);
						if (!RenderNativo::Lee(addr, up.cpu, size)) {
							RnEscena::g_dw[RnEscena::DwBufLee].fetch_add(1, std::memory_order_relaxed); RN_ESC_HUECO(RnEscena::CJBuferes);
						}
						view = {vk::Buffer(up.bufer), up.offset, size};
					} else {
						if (size > r->max_range) RnEscena::g_dw[RnEscena::DwBufGrande].fetch_add(1, std::memory_order_relaxed);
						else RnEscena::g_dw[bw == 2 ? RnEscena::DwBufNoCubre : RnEscena::DwBufSinReg].fetch_add(1, std::memory_order_relaxed);
						RN_ESC_HUECO(RnEscena::CJBuferes);
					}
					pb.buffer_sources.push_back({addr, size, {}});
				}
				pb.buffers.push_back(view);
				const uint32_t dw = lay.memory_offset_dword + i / 4u;
				if (dw < pb.shader_data.size()) pb.shader_data[dw] |= ajuste << ((i % 4u) * 8u);
			}
			for (uint32_t i = 0; i < lay.buffer_word_count && i < bv.size(); ++i)
				pb.shader_data[lay.BufferWordDword() + i] = ShaderRecompiler::IR::BufferDescriptorWord(bv[i]);
			// SRT aplanado: lo aprendido + datos + palabras estructurales que van a el
			auto& fl = flat[s];
			if (fl.size() != er.flat.size()) RN_ESC_FALTA(RnEscena::CJTraza);
			{
				thread_local std::vector<uint8_t> es_dato;
				es_dato.assign(fl.size(), 0);
				for (const auto& [fi, a]: ee.datos)
					if (fi < es_dato.size()) es_dato[fi] = 1;
				for (const auto& [ri, fi]: ee.flat_feeds)
					if (fi < fl.size() && ri < vals[s].size()) fl[fi] = vals[s][ri], es_dato[fi] = 1;
				if (!plan_ok) // (con el plan, cada palabra ya es la del emulador; los datos los relee ANTES)
					for (size_t w = 0; w < fl.size(); ++w)
						if (es_dato[w] == 0) fl[w] = er.flat[w];
			}
			if (er.flat_bind) {
				if (fl.empty()) {
					RnEscena::g_dw[RnEscena::DwFlat].fetch_add(1, std::memory_order_relaxed);
					RN_ESC_HUECO(RnEscena::CJDescriptores);
				}
				const auto up = RnEnvio::Subir(l, fl.size() * 4u, 256);
				if (up.cpu == nullptr) return fallo(RnEscena::CJAnillo);
				std::memcpy(up.cpu, fl.data(), fl.size() * 4u);
				pb.flattened_srt = {vk::Buffer(up.bufer), up.offset, fl.size() * 4u};
				for (size_t q = 0; q < ee.datos.size() && q < dirs_t[s].size(); ++q)
					if (ee.datos[q].first < fl.size())
						dt->relee.push_back({static_cast<uint32_t*>(up.cpu) + ee.datos[q].first, dirs_t[s][q], s, ee.datos[q].first});
			}
			if (er.sd_bind) {
				if (pb.shader_data.empty()) {
					RnEscena::g_dw[RnEscena::DwSd].fetch_add(1, std::memory_order_relaxed);
					RN_ESC_HUECO(RnEscena::CJDescriptores);
				}
				const auto up = RnEnvio::Subir(l, pb.shader_data.size() * 4u, 256);
				if (up.cpu == nullptr) return fallo(RnEscena::CJAnillo);
				std::memcpy(up.cpu, pb.shader_data.data(), pb.shader_data.size() * 4u);
				pb.shader_data_buffer = {vk::Buffer(up.bufer), up.offset, pb.shader_data.size() * 4u};
			}
			pr[s] = &pb;
		}
		DescriptorSetBuilderMt::Output out;
		if (!h.builder->Build(vk::PipelineBindPoint::eGraphics, *r->pipe, std::span<const PreparedBindings* const>(pr.data(), r->n), gen,
		                      out)) {
			RnEscena::g_dw[RnEscena::DwBuild].fetch_add(1, std::memory_order_relaxed);
			RN_ESC_HUECO(RnEscena::CJDescriptores);
		}
		// ---- huella (=3) ----
		if (verif) {
			auto& hj = dt->huellas[di];
			hj       = {};
			hj[GP]   = Hv(static_cast<VkPipeline>(r->vk_pipe));
			hj[GV]   = H(0x5, 0);
			hj[GI]   = aaddr != 0 ? H(0x7, static_cast<uint64_t>(itype)) // (12-08d: como en APRENDER, ver alli)
			                      : H(H(H(0x7, Hv(static_cast<VkBuffer>(ib))), ioff), static_cast<uint64_t>(itype));
			if (aaddr == 0) {
				const uint32_t inst = d.ninst_set ? d.ninst : r->inst;
				const uint32_t ge   = d.geoff_set ? d.geoff : r->geoff;
				const int32_t  vo   = ge != 0 || !r->fetch_embedded ? static_cast<int32_t>(ge)
				                      : (r->vofs >= 0 && static_cast<size_t>(r->vofs) < udv[0].size() ? static_cast<int32_t>(udv[0][r->vofs]) : 0);
				const uint32_t fi   = r->fetch_embedded && r->iofs >= 0 && static_cast<size_t>(r->iofs) < udv[0].size() ? udv[0][r->iofs] : 0u;
				hj[GI]              = H(H(H(H(hj[GI], icount), inst), static_cast<uint32_t>(vo)), fi);
			}
			hj[GA] = 0x9;
			hj[GR] = HuellaRT(r->rendering);
			for (uint32_t s = 0; s < r->n; ++s)
				HuellaEtapa(hj.data(), *r->e[s].program, pr[s]->images, pr[s]->samplers, pr[s]->buffer_sources, flat[s], pr[s]->shader_data,
				            s == 0 ? exento : -1);
			dt->huella_ok[di] = 1;
			auto& vd = dt->vdat[di];
			vd.r     = r;
			for (uint32_t s = 0; s < r->n; ++s) vd.sd[s] = pr[s]->shader_data, vd.fl[s] = flat[s];
			dt->relee_draw[di] = {static_cast<uint32_t>(n_relee), static_cast<uint32_t>(dt->relee.size())};
		}
		// (12-08e) Lo que antes tiraba el trozo ENTERO al final (fallo CJImagenes: log 20261208-211203, 2 por ambito): una
		// textura de este draw que es RT de la lista (o un RT suyo que ya se leyo como textura) o una imagen en dos
		// disposiciones. Ahora es un HUECO en este draw, antes de grabar nada suyo: lo de delante sigue en la lista.
		{
			bool choca = false, dos = false;
			for (size_t k = n_imgs; k < dt->imgs.size() && !choca && !dos; ++k) {
				const auto& t = dt->imgs[k];
				for (const auto* a: dt->adj) choca = choca || t.id == a->id;
				for (const auto& a: r->adj) choca = choca || t.id == a.id;
				for (size_t m = 0; m < k && !dos; ++m)
					dos = dt->imgs[m].id == t.id && dt->imgs[m].tb->layout != t.tb->layout;
			}
			for (const auto& a: r->adj) {
				for (size_t k = 0; k < n_imgs && !choca; ++k) choca = dt->imgs[k].id == a.id;
				for (const auto* o: dt->adj) dos = dos || (o->id == a.id && o->layout != a.layout);
			}
			if (choca || dos) {
				RnEscena::g_img[choca ? RnEscena::ImRtLista : RnEscena::ImDosDisp].fetch_add(1, std::memory_order_relaxed);
				RN_ESC_HUECO(RnEscena::CJImagenes);
			}
		}
		// ---- grabar ----
		if (rend_actual == nullptr || !(*rend_actual == r->rendering)) {
			if (rend_actual != nullptr) cb.endRendering(D);
			const auto& rs = r->rendering;
			std::array<vk::RenderingAttachmentInfo, RENDER_COLOR_ATTACHMENTS_MAX> col {};
			for (uint32_t i = 0; i < rs.num_color_attachments; ++i) {
				col[i].imageView   = rs.color_attachments[i].image_view;
				col[i].imageLayout = rs.color_attachments[i].image_layout;
				col[i].loadOp      = vk::AttachmentLoadOp::eLoad;
				col[i].storeOp     = vk::AttachmentStoreOp::eStore;
			}
			const auto& ds = rs.depth_stencil_attachment;
			const auto  store = [](vk::ImageLayout lay, bool depth) {
				switch (lay) {
					case vk::ImageLayout::eDepthStencilReadOnlyOptimal: return vk::AttachmentStoreOp::eNone;
					case vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal:
					case vk::ImageLayout::eDepthReadOnlyOptimal: return depth ? vk::AttachmentStoreOp::eNone : vk::AttachmentStoreOp::eStore;
					case vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal:
					case vk::ImageLayout::eStencilReadOnlyOptimal: return depth ? vk::AttachmentStoreOp::eStore : vk::AttachmentStoreOp::eNone;
					default: return vk::AttachmentStoreOp::eStore;
				}
			};
			vk::RenderingAttachmentInfo dep {}, sten {};
			dep.imageView    = ds.image_view;
			dep.imageLayout  = ds.image_layout;
			dep.loadOp       = vk::AttachmentLoadOp::eLoad;
			dep.storeOp      = store(ds.image_layout, true);
			sten.imageView   = ds.image_view;
			sten.imageLayout = ds.image_layout;
			sten.loadOp      = vk::AttachmentLoadOp::eLoad;
			sten.storeOp     = store(ds.image_layout, false);
			vk::RenderingInfo info {};
			info.renderArea.extent    = vk::Extent2D {rs.width, rs.height};
			info.layerCount           = rs.num_layers;
			info.colorAttachmentCount = rs.num_color_attachments;
			info.pColorAttachments    = col.data();
			info.pDepthAttachment     = ds.has_depth ? &dep : nullptr;
			info.pStencilAttachment   = ds.has_stencil ? &sten : nullptr;
			cb.beginRendering(info, D);
			rend_actual = &r->rendering;
			for (const auto& a: r->adj) {
				bool ya = false;
				for (const auto* o: dt->adj) ya = ya || (o->id == a.id && o->rango == a.rango);
				if (!ya) {
					for (const auto* o: dt->adj)
						if (o->id == a.id && o->layout != a.layout) return fallo(RnEscena::CJImagenes); // (dos disposiciones)
					dt->adj.push_back(&a);
				}
			}
		}
		if (pipe_actual != r->vk_pipe) held_ok = false;
		EmitGraphicsDynamicParams(cb, r->dyn, held_ok ? &held : nullptr, D);
		if (!held_ok) held = r->dyn, held_ok = true;
		if (r->feedback_on && (!fb_set || fb_actual != r->feedback)) {
			cb.setAttachmentFeedbackLoopEnableEXT(r->feedback, D);
			fb_set = true, fb_actual = r->feedback;
		}
		if (pipe_actual != r->vk_pipe) {
			cb.bindPipeline(vk::PipelineBindPoint::eGraphics, r->vk_pipe, D);
			pipe_actual = r->vk_pipe;
			dt->pipes.emplace_back(r->pipe, r->vk_pipe);
		}
		if (out.has_push_data)
			cb.pushConstants(r->layout, out.push_stages, 0, sizeof(out.push_data), out.push_data.dwords.data(), D);
		if (out.push) {
			cb.pushDescriptorSetKHR(vk::PipelineBindPoint::eGraphics, r->layout, 0, static_cast<uint32_t>(out.writes.size()),
			                        out.writes.data(), D);
		} else if (out.set) {
			cb.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, r->layout, 0, 1, &out.set, 0, nullptr, D);
		}
		cb.bindIndexBuffer(ib, ioff, itype, D);
		if (aaddr != 0) {
			cb.drawIndexedIndirect(ab, aoff, 1, 20, D);
		} else {
			const uint32_t inst = d.ninst_set ? d.ninst : r->inst;
			const uint32_t ge   = d.geoff_set ? d.geoff : r->geoff;
			const int32_t  vo   = ge != 0 || !r->fetch_embedded ? static_cast<int32_t>(ge)
			                      : (r->vofs >= 0 && static_cast<size_t>(r->vofs) < udv[0].size() ? static_cast<int32_t>(udv[0][r->vofs]) : 0);
			const uint32_t fi   = r->fetch_embedded && r->iofs >= 0 && static_cast<size_t>(r->iofs) < udv[0].size() ? udv[0][r->iofs] : 0u;
			if (icount != 0 && inst != 0) cb.drawIndexed(icount, inst, 0, vo, fi, D);
		}
		if (dt->recetas.empty() || dt->recetas.back() != r) dt->recetas.push_back(r);
		if (aaddr != 0) dt->args.push_back(aaddr);
		++dt->draws;
	}
#undef RN_ESC_FALTA
#undef RN_ESC_HUECO
hueco_l:
	if (p.hueco >= 0 && dt->draws == 0) { // (el hueco es el primero que se graba: nada delante; OnClose sigue detras)
		if (rend_actual != nullptr) cb.endRendering(D);
		RnEnvio::Descartar(l);
		dt->lista = nullptr;
		return false;
	}
	if (rend_actual != nullptr) cb.endRendering(D);
	// sin repetir (ANTES valida cada cosa una vez): ordenar y quitar duplicados
	std::sort(dt->recetas.begin(), dt->recetas.end());
	dt->recetas.erase(std::unique(dt->recetas.begin(), dt->recetas.end()), dt->recetas.end());
	std::sort(dt->pipes.begin(), dt->pipes.end());
	dt->pipes.erase(std::unique(dt->pipes.begin(), dt->pipes.end()), dt->pipes.end());
	for (size_t i = 1; i < dt->pipes.size(); ++i)
		if (dt->pipes[i].first == dt->pipes[i - 1].first) return fallo(RnEscena::CJDraw); // (un pipeline con dos VkPipeline)
	std::sort(dt->bufs.begin(), dt->bufs.end());
	for (size_t i = 1; i < dt->bufs.size(); ++i)
		if (dt->bufs[i] == dt->bufs[i - 1] && (dt->bufs[i].h != dt->bufs[i - 1].h || dt->bufs[i].off != dt->bufs[i - 1].off)) {
			RnEscena::g_dw[RnEscena::DwBufDup].fetch_add(1, std::memory_order_relaxed);
			return fallo(RnEscena::CJBuferes);
		}
	dt->bufs.erase(std::unique(dt->bufs.begin(), dt->bufs.end()), dt->bufs.end());
	{
		const auto clave_img = [](const Datos::Img& t) {
			return std::tuple {t.id.index, t.id.generation, static_cast<uint32_t>(t.tb->layout),
			                   reinterpret_cast<uint64_t>(static_cast<VkImageView>(t.tb->image_view))};
		};
		std::sort(dt->imgs.begin(), dt->imgs.end(), [&](const Datos::Img& a, const Datos::Img& b) { return clave_img(a) < clave_img(b); });
		dt->imgs.erase(std::unique(dt->imgs.begin(), dt->imgs.end(),
		                           [&](const Datos::Img& a, const Datos::Img& b) { return clave_img(a) == clave_img(b); }),
		               dt->imgs.end());
		for (size_t i = 1; i < dt->imgs.size(); ++i) // (una imagen en dos disposiciones: transiciones a mitad de la lista)
			if (dt->imgs[i].id == dt->imgs[i - 1].id && dt->imgs[i].tb->layout != dt->imgs[i - 1].tb->layout)
				return fallo(RnEscena::CJImagenes);
		// una textura que es RT de la lista: fuera (lectura y escritura en la misma instancia de render)
		for (const auto& t: dt->imgs)
			for (const auto* a: dt->adj)
				if (t.id == a->id) return fallo(RnEscena::CJImagenes);
	}
	RnEnvio::Cerrar(l);
	p.datos = dt.release();
	return true;
}
