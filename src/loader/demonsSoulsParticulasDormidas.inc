// (particulas-dormidas) KYTY_PARTICULAS_DORMIDAS (APAGADO por defecto, =1 encendido) / KYTY_PARTICULAS_DORMIDAS_AB: las dos
// llamadas al borrado de contadores por pool de ParticleUpdate (0xa92b01 -> 0xa9dee0, variante ACB 0xa92710; 0xa95906 ->
// 0xa9aa30, variante DCB 0xa954d0) pasan por ParticulasDormidas::Borrar (local/particulas-dormidas.h, Ghidra y razon alli).
// Apagado (sin KYTY_PARTICULAS_DORMIDAS ni ventanas A/B) no se parchea nada.
// Cada sitio: `push rax; push 0; call rel32; add rsp,0x10; cmp dword [r14|r13 + 0x1cc],0` comprobado entero (01.007.000);
// solo cambia el desplazamiento del call, hacia una cueva (base + 0x80b0000, libre: las otras van hasta +0x80a0000) con
// `mov rax, Borrar<n>; jmp rax` por sitio (rax: volatil en una llamada; el juego no lo lee tras el call).
constexpr uint64_t ParticulasCave = 0x8000000 + 44 * 0x4000, ParticulasCaveSize = 0x4000;
struct ParticulasSitio {
	uint64_t                inicio; // el `push rax`
	uint64_t                destino; // la funcion de borrado original
	std::array<uint8_t, 22> bytes;
};
constexpr std::array<ParticulasSitio, 2> ParticulasSitios {{
    // 0xa92afe: push rax; push 0; call 0xa9dee0; add rsp,0x10; cmp dword [r14+0x1cc],0
    {0xa92afe, 0xa9dee0, {0x50, 0x6a, 0x00, 0xe8, 0xda, 0xb3, 0x00, 0x00, 0x48, 0x83, 0xc4, 0x10, 0x41, 0x83, 0xbe, 0xcc, 0x01, 0x00, 0x00, 0x00,
                          0x0f, 0x84}},
    // 0xa95903: push rax; push 0; call 0xa9aa30; add rsp,0x10; cmp dword [r13+0x1cc],0
    {0xa95903, 0xa9aa30, {0x50, 0x6a, 0x00, 0xe8, 0x25, 0x51, 0x00, 0x00, 0x48, 0x83, 0xc4, 0x10, 0x41, 0x83, 0xbd, 0xcc, 0x01, 0x00, 0x00, 0x00,
                          0x0f, 0x84}},
}};

void InstallParticulasDormidas(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || program->file_name.filename() != "eboot.bin" || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    ::ParticulasDormidas::Modo() == 0)
		return;
	const auto refuse = [](const char* why) {
		std::printf("[particulas-dormidas] NO puesto: %s (el juego borra como siempre)\n", why);
		std::fflush(stdout);
	};
	const uint64_t base = program->base_vaddr;
	if (program->mapped_size < 0xaa0000 || base > UINT64_MAX - ParticulasCave - ParticulasCaveSize) return refuse("eboot demasiado corto");
	for (const auto& s: ParticulasSitios) {
		const uint64_t a = base + s.inicio;
		if (!Libs::Graphics::HostMemoryRangeIsReadable(a, s.bytes.size()) ||
		    std::memcmp(reinterpret_cast<const void*>(a), s.bytes.data(), s.bytes.size()) != 0)
			return refuse("los bytes de un sitio no son los de 01.007.000 (u otro gancho ya lo parcheo)");
		int32_t d = 0;
		std::memcpy(&d, reinterpret_cast<const void*>(a + 4), sizeof(d));
		if (a + 8 + static_cast<int64_t>(d) != base + s.destino) return refuse("un call no va a la funcion de borrado");
	}
	const uint64_t requested = base + ParticulasCave;
	const uint64_t cave = Libs::LibKernel::Memory::AllocateRuntimeMemory(requested, ParticulasCaveSize, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                     "demons_souls_particulas_dormidas", true);
	if (cave != requested) {
		if (cave != 0) Libs::LibKernel::Memory::FreeGuestMemory(cave, ParticulasCaveSize);
		return refuse("sin memoria ejecutable junto al eboot");
	}
	const uint64_t destinos[2] = {reinterpret_cast<uint64_t>(&::ParticulasDormidas::Borrar<0>),
	                              reinterpret_cast<uint64_t>(&::ParticulasDormidas::Borrar<1>)};
	for (size_t i = 0; i < ParticulasSitios.size(); ++i) {
		::ParticulasDormidas::g_original[i] = reinterpret_cast<::ParticulasDormidas::Original>(base + ParticulasSitios[i].destino);
		// mov rax, imm64; jmp rax (12 bytes por sitio, cada uno a 16 B)
		std::array<uint8_t, 12> stub {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
		std::memcpy(stub.data() + 2, &destinos[i], sizeof(uint64_t));
		std::memcpy(reinterpret_cast<void*>(cave + 16 * i), stub.data(), stub.size());
	}
	if (!Common::VirtualMemory::FlushInstructionCache(cave, 32) ||
	    !Libs::LibKernel::Memory::ProtectGuestMemory(cave, ParticulasCaveSize, Common::VirtualMemory::Mode::ExecuteRead, nullptr)) {
		Libs::LibKernel::Memory::FreeGuestMemory(cave, ParticulasCaveSize);
		return refuse("no se pudo preparar la cueva");
	}
	// Antes de que corran los hilos del juego (como los demas ganchos de Install): el codigo del eboot sigue escribible.
	for (size_t i = 0; i < ParticulasSitios.size(); ++i) {
		const uint64_t call = base + ParticulasSitios[i].inicio + 3;
		const auto     d    = static_cast<int32_t>(static_cast<int64_t>(cave + 16 * i) - static_cast<int64_t>(call + 5));
		std::memcpy(reinterpret_cast<void*>(call + 1), &d, sizeof(d));
		Common::VirtualMemory::FlushInstructionCache(call, 5);
	}
	std::printf("[particulas-dormidas] puesto: el borrado de contadores de ParticleUpdate (eboot+0xa92b01 -> 0xa9dee0, "
	            "0xa95906 -> 0xa9aa30) pasa por el emulador y se salta en los pools dormidos (+0x1cc == 0) (%s)\n",
	            ::ParticulasDormidas::Modo() == 2 ? "solo en las ventanas KYTY_PARTICULAS_DORMIDAS_AB=1; las demas borran como siempre"
	                                              : "KYTY_PARTICULAS_DORMIDAS=1");
	std::fflush(stdout);
#else
	(void)program;
#endif
}
