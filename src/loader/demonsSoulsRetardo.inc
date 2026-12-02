// (causa-juego) KYTY_RETARDO_AB=1 (apagado por defecto; solo diagnostico): ganchos del eboot 01.007.000 para la prueba de
// causalidad del lado del juego (local/retardo-ab.h, codigos 61..63). Sin KYTY_RETARDO_AB=1 no se parchea nada.
// Desensamblado (eboot.raw, archivo = VA + 0xbdb0):
//   0xb27c30  bucle principal: call [vtable+0x88] del objeto del juego, en bucle mientras la marca [q[0x2f0a810]+8] != 1
//   0xb27ec0  ese metodo = el tick del fotograma: indice de fotograma (anillo de 8, q[0x2f662a8]+8), 0xa4ee20, cronometro
//             0x831a50, 0xb280e0, 0xb0cf70 (actualizacion), y 0xb0e390 en 0xb27ffa (o 0xb28023)
//   0xb0e390  cronometra (0x831a50 / 0x831b70, suma en el double 0x2f6e878) la llamada 0xb0d2e0(mundo, 0x18)
//   0xb0d2e0  3 etapas; en la 2, por lote: 0x8351b0(q[0x2ee6550], lote+0x40, 0, 0, 0) en 0xb0d674 = espera a que el
//             contador de trabajos pendientes del lote llegue a 0 (r8b=0: bucle 0x835230-0x835246 sin pause)
// Entradas: 0xb27ec0 = push rbp; mov rbp,rsp; push r15; push r14; push r13; push r12; push rbx (13 bytes, MeshBuildCode);
// 0xb0e390 = push rbp; mov rbp,rsp; push r15; push r14; push r12; push rbx; sub rsp,0x10 (15 bytes). Sin RIP-relativos.
// El valor devuelto de 0xb0e390 no se usa (0xb27fff: lock dec; 0xb28028: lea rdi; xmm0 lo pisa 0x831b70).
constexpr uint64_t                 RetardoTickOffset = 0xb27ec0, RetardoFaseOffset = 0xb0e390;
constexpr std::array<uint8_t, 15> RetardoFaseCode {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec, 0x10};
using RetardoFunction = KYTY_SYSV_ABI uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
RetardoFunction g_retardo_tick_original = nullptr;
RetardoFunction g_retardo_fase_original = nullptr;

uint64_t KYTY_SYSV_ABI RetardoTickHook(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f) {
	::RetardoAb::OnceSite(61); // (juego-tick)
	return g_retardo_tick_original(a, b, c, d, e, f);
}

uint64_t KYTY_SYSV_ABI RetardoFaseHook(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f) {
	::RetardoAb::OnceSite(62); // (juego-fase18: antes de repartir y esperar)
	const uint64_t r = g_retardo_fase_original(a, b, c, d, e, f);
	::RetardoAb::OnceSite(63); // (juego-tras-espera)
	return r;
}

void InstallRetardoJuego(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || program->file_name.filename() != "eboot.bin" || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    !::RetardoAb::On())
		return;
	const auto refuse = [](const char* why) {
		std::printf("[causa-juego] ganchos NO puestos: %s; los codigos 61-63 de KYTY_RETARDO no meten nada (64 y 65 si)\n", why);
		std::fflush(stdout);
	};
	const uint64_t base = program->base_vaddr;
	if (program->mapped_size < RetardoTickOffset + 64) return refuse("eboot demasiado corto");
	if (!Libs::Graphics::HostMemoryRangeIsReadable(base + RetardoTickOffset, MeshMoved) ||
	    std::memcmp(reinterpret_cast<const void*>(base + RetardoTickOffset), MeshBuildCode.data(), MeshMoved) != 0)
		return refuse("eboot+0xb27ec0 no es el de 01.007.000 (u otro gancho ya lo parcheo)");
	if (!Libs::Graphics::HostMemoryRangeIsReadable(base + RetardoFaseOffset, RetardoFaseCode.size()) ||
	    std::memcmp(reinterpret_cast<const void*>(base + RetardoFaseOffset), RetardoFaseCode.data(), RetardoFaseCode.size()) != 0)
		return refuse("eboot+0xb0e390 no es el de 01.007.000 (u otro gancho ya lo parcheo)");
	const uint64_t mem = Libs::LibKernel::Memory::AllocateRuntimeMemory(0, 0x1000, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                    "demons_souls_causa_juego");
	if (mem == 0) return refuse("sin memoria para los trampolines");
	g_retardo_tick_original = reinterpret_cast<RetardoFunction>(mem);
	g_retardo_fase_original = reinterpret_cast<RetardoFunction>(mem + 0x80);
	if (!PatchEntryN(base + RetardoFaseOffset, RetardoFaseCode, reinterpret_cast<uint64_t>(&RetardoFaseHook), mem + 0x80))
		return refuse("no se pudo parchear eboot+0xb0e390");
	if (!PatchEntry(base + RetardoTickOffset, MeshBuildCode, reinterpret_cast<uint64_t>(&RetardoTickHook), mem))
		return refuse("no se pudo parchear eboot+0xb27ec0 (0xb0e390 si: 62 y 63 valen)");
	std::printf("[causa-juego] ganchos puestos (KYTY_RETARDO_AB=1): 61 tick del juego eboot+0xb27ec0, 62/63 antes/despues de "
	            "eboot+0xb0e390 (0xb0d2e0 fase 0x18 con la espera de 0xb0d674); 64 primer envio grafico, 65 AgcSuspendPoint; "
	            "%lld us una vez por fotograma en las ventanas KYTY_RETARDO=<codigo>\n",
	            static_cast<long long>(::RetardoAb::BudgetNs() / 1000));
	std::fflush(stdout);
#else
	(void)program;
#endif
}
