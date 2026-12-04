// (espera-lote) KYTY_ESPERA_LOTE=1 / KYTY_ESPERA_LOTE_AB (apagado por defecto): las tres llamadas de 0xb0d2e0 a la espera
// 0x8351b0 (comparacion 0, r8b 0: giro sin pause 0x835230-0x835246) pasan por EsperaLote::Esperar (local/espera-lote.h,
// desensamblado y razon alli). Sin KYTY_ESPERA_LOTE=1 ni KYTY_ESPERA_LOTE_AB en KYTY_CONVAR_AB no se parchea nada.
// Cada sitio: los bytes desde el `lea rax,[rip+..]` (q[0x2ee6550]) hasta el `call 0x8351b0` incluido, comprobados
// enteros (01.007.000); solo se cambia el desplazamiento del call, hacia una cueva (base + 0x80a0000, junto a las otras:
// idle +0, scene guard +0x8000, camera +0x20000, write audit +0x40000, inventory +0x60000, inmortal +0x70000, GPU
// buffer pages +0x80000) con `mov rax, Esperar; jmp rax` (rax: registro de vuelta, libre en una llamada).
constexpr uint64_t EsperaLoteCave = 0x8000000 + 40 * 0x4000, EsperaLoteCaveSize = 0x4000, EsperaLoteFuncion = 0x8351b0;
struct EsperaLoteSitio {
	uint64_t             inicio; // el lea
	std::array<uint8_t, 29> bytes;
	size_t               n; // bytes que cuentan; el call son los 5 ultimos
};
constexpr std::array<EsperaLoteSitio, 3> EsperaLoteSitios {{
    // 0xb0d42d: lea rax,[rip+0x23d911c]; add r13,0x40; xor edx,edx; xor ecx,ecx; xor r8d,r8d; mov rsi,r13; mov rdi,[rax]; call
    {0xb0d42d, {0x48, 0x8d, 0x05, 0x1c, 0x91, 0x3d, 0x02, 0x49, 0x83, 0xc5, 0x40, 0x31, 0xd2, 0x31, 0xc9, 0x45, 0x31, 0xc0, 0x4c,
                0x89, 0xee, 0x48, 0x8b, 0x38, 0xe8, 0x66, 0x7d, 0xd2, 0xff},
     29},
    // 0xb0d65c: lea rax,[rip+0x23d8eed]; add r12,0x40; xor edx,edx; xor ecx,ecx; xor r8d,r8d; mov rsi,r12; mov rdi,[rax]; call
    {0xb0d65c, {0x48, 0x8d, 0x05, 0xed, 0x8e, 0x3d, 0x02, 0x49, 0x83, 0xc4, 0x40, 0x31, 0xd2, 0x31, 0xc9, 0x45, 0x31, 0xc0, 0x4c,
                0x89, 0xe6, 0x48, 0x8b, 0x38, 0xe8, 0x37, 0x7b, 0xd2, 0xff},
     29},
    // 0xb0dad4: lea rax,[rip+0x23d8a75]; mov rsi,[rbp-0x40]; xor edx,edx; xor ecx,ecx; xor r8d,r8d; mov rdi,[rax]; call
    {0xb0dad4, {0x48, 0x8d, 0x05, 0x75, 0x8a, 0x3d, 0x02, 0x48, 0x8b, 0x75, 0xc0, 0x31, 0xd2, 0x31, 0xc9, 0x45, 0x31, 0xc0, 0x48,
                0x8b, 0x38, 0xe8, 0xc2, 0x76, 0xd2, 0xff, 0, 0, 0},
     26},
}};

void InstallEsperaLote(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || program->file_name.filename() != "eboot.bin" || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    ::EsperaLote::Modo() == 0)
		return;
	const auto refuse = [](const char* why) {
		std::printf("[espera-lote] NO puesto: %s (el juego espera como siempre)\n", why);
		std::fflush(stdout);
	};
	const uint64_t base = program->base_vaddr;
	if (program->mapped_size < 0xb0e000 || base > UINT64_MAX - EsperaLoteCave - EsperaLoteCaveSize) return refuse("eboot demasiado corto");
	for (const auto& s: EsperaLoteSitios) {
		const uint64_t a = base + s.inicio;
		if (!Libs::Graphics::HostMemoryRangeIsReadable(a, s.n) || std::memcmp(reinterpret_cast<const void*>(a), s.bytes.data(), s.n) != 0)
			return refuse("los bytes de un sitio no son los de 01.007.000 (u otro gancho ya lo parcheo)");
		int32_t d = 0;
		std::memcpy(&d, reinterpret_cast<const void*>(a + s.n - 4), sizeof(d));
		if (a + s.n + static_cast<int64_t>(d) != base + EsperaLoteFuncion) return refuse("un call no va a 0x8351b0");
	}
	const uint64_t requested = base + EsperaLoteCave;
	const uint64_t cave = Libs::LibKernel::Memory::AllocateRuntimeMemory(requested, EsperaLoteCaveSize, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                     "demons_souls_espera_lote", true);
	if (cave != requested) {
		if (cave != 0) Libs::LibKernel::Memory::FreeGuestMemory(cave, EsperaLoteCaveSize);
		return refuse("sin memoria ejecutable junto al eboot");
	}
	::EsperaLote::Preparar(reinterpret_cast<::EsperaLote::Original>(base + EsperaLoteFuncion));
	// mov rax, imm64; jmp rax
	std::array<uint8_t, 12> stub {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
	const uint64_t          destino = reinterpret_cast<uint64_t>(&::EsperaLote::Esperar);
	std::memcpy(stub.data() + 2, &destino, sizeof(destino));
	std::memcpy(reinterpret_cast<void*>(cave), stub.data(), stub.size());
	if (!Common::VirtualMemory::FlushInstructionCache(cave, stub.size()) ||
	    !Libs::LibKernel::Memory::ProtectGuestMemory(cave, EsperaLoteCaveSize, Common::VirtualMemory::Mode::ExecuteRead, nullptr)) {
		Libs::LibKernel::Memory::FreeGuestMemory(cave, EsperaLoteCaveSize);
		return refuse("no se pudo preparar la cueva");
	}
	// Antes de que corran los hilos del juego (como los demas ganchos de Install): el codigo del eboot sigue escribible.
	for (const auto& s: EsperaLoteSitios) {
		const uint64_t call = base + s.inicio + s.n - 5;
		const auto     d    = static_cast<int32_t>(static_cast<int64_t>(cave) - static_cast<int64_t>(call + 5));
		std::memcpy(reinterpret_cast<void*>(call + 1), &d, sizeof(d));
		Common::VirtualMemory::FlushInstructionCache(call, 5);
	}
	std::printf("[espera-lote] puesto: las esperas de lote de eboot+0xb0d445, 0xb0d674 y 0xb0dae9 (0x8351b0 con r8b=0, giro sin "
	            "pause) pasan por el emulador (%s)\n",
	            ::EsperaLote::Modo() == 2 ? "solo en las ventanas KYTY_ESPERA_LOTE_AB=1; las demas llaman a 0x8351b0 tal cual"
	                                      : "KYTY_ESPERA_LOTE=1");
	std::fflush(stdout);
#else
	(void)program;
#endif
}
