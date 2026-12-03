// (nca-espera) KYTY_NCA_ESPERA=1 (apagado por defecto): la llamada de ProcessJobArray (0x8ce740) a la espera de su ayudante,
// eboot+0x8ced3f `call 0x834ce0`, pasa por NcaEspera::Esperar (local/nca-espera.h: Ghidra, dato y razon alli). Sin la variable
// no se parchea nada.
// Sitio: los bytes desde el `lea rax,[rip+..]` (q[0x2ee6550]) hasta el `call 0x834ce0` incluido, comprobados enteros
// (01.007.000); solo cambia el desplazamiento del call, hacia una cueva (base + 0x80b0000, junto a las otras: espera-lote
// +0x80a0000) con `mov rax, Esperar; jmp rax` (rax: libre en una llamada; el sitio vuelve a `jmp 0x8ce820` sin leerlo).
constexpr uint64_t NcaEsperaCave = 0x8000000 + 44 * 0x4000, NcaEsperaCaveSize = 0x4000, NcaEsperaFuncion = 0x834ce0;
constexpr uint64_t NcaEsperaSitio = 0x8ced24;
// lea rax,[rip+0x2617825]; lea rsi,[rbp-0x160]; mov r8d,1; xor edx,edx; xor ecx,ecx; mov rdi,[rax]; call 0x834ce0
constexpr std::array<uint8_t, 32> NcaEsperaBytes {0x48, 0x8d, 0x05, 0x25, 0x78, 0x61, 0x02, 0x48, 0x8d, 0xb5, 0xa0, 0xfe, 0xff, 0xff, 0x41, 0xb8,
                                                  0x01, 0x00, 0x00, 0x00, 0x31, 0xd2, 0x31, 0xc9, 0x48, 0x8b, 0x38, 0xe8, 0x9c, 0x5f, 0xf6, 0xff};

void InstallNcaEspera(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || program->file_name.filename() != "eboot.bin" || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    !::NcaEspera::On())
		return;
	const auto refuse = [](const char* why) {
		std::printf("[nca-espera] NO puesto: %s (la mezcla espera como siempre)\n", why);
		std::fflush(stdout);
	};
	const uint64_t base = program->base_vaddr;
	if (program->mapped_size < 0x8cf000 || base > UINT64_MAX - NcaEsperaCave - NcaEsperaCaveSize) return refuse("eboot demasiado corto");
	const uint64_t a = base + NcaEsperaSitio;
	if (!Libs::Graphics::HostMemoryRangeIsReadable(a, NcaEsperaBytes.size()) ||
	    std::memcmp(reinterpret_cast<const void*>(a), NcaEsperaBytes.data(), NcaEsperaBytes.size()) != 0)
		return refuse("los bytes de 0x8ced24 no son los de 01.007.000 (u otro gancho ya lo parcheo)");
	const uint64_t call = a + NcaEsperaBytes.size() - 5;
	int32_t        d    = 0;
	std::memcpy(&d, reinterpret_cast<const void*>(call + 1), sizeof(d));
	if (call + 5 + static_cast<int64_t>(d) != base + NcaEsperaFuncion) return refuse("el call no va a 0x834ce0");
	const uint64_t requested = base + NcaEsperaCave;
	const uint64_t cave = Libs::LibKernel::Memory::AllocateRuntimeMemory(requested, NcaEsperaCaveSize, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                     "demons_souls_nca_espera", true);
	if (cave != requested) {
		if (cave != 0) Libs::LibKernel::Memory::FreeGuestMemory(cave, NcaEsperaCaveSize);
		return refuse("sin memoria ejecutable junto al eboot");
	}
	::NcaEspera::Preparar(reinterpret_cast<::NcaEspera::Original>(base + NcaEsperaFuncion));
	// mov rax, imm64; jmp rax
	std::array<uint8_t, 12> stub {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0};
	const uint64_t          destino = reinterpret_cast<uint64_t>(&::NcaEspera::Esperar);
	std::memcpy(stub.data() + 2, &destino, sizeof(destino));
	std::memcpy(reinterpret_cast<void*>(cave), stub.data(), stub.size());
	if (!Common::VirtualMemory::FlushInstructionCache(cave, stub.size()) ||
	    !Libs::LibKernel::Memory::ProtectGuestMemory(cave, NcaEsperaCaveSize, Common::VirtualMemory::Mode::ExecuteRead, nullptr)) {
		Libs::LibKernel::Memory::FreeGuestMemory(cave, NcaEsperaCaveSize);
		return refuse("no se pudo preparar la cueva");
	}
	// Antes de que corran los hilos del juego (como los demas ganchos de Install): el codigo del eboot sigue escribible.
	const auto nd = static_cast<int32_t>(static_cast<int64_t>(cave) - static_cast<int64_t>(call + 5));
	std::memcpy(reinterpret_cast<void*>(call + 1), &nd, sizeof(nd));
	Common::VirtualMemory::FlushInstructionCache(call, 5);
	std::printf("[nca-espera] puesto (KYTY_NCA_ESPERA=1): la espera de la mezcla a su ayudante (eboot+0x8ced3f -> 0x834ce0) la "
	            "hace el emulador sin cambiar de fibra: gira %u us, duerme a trozos de %u us, tope %u us (luego la del juego)\n",
	            ::NcaEspera::g_cfg.giro_us, ::NcaEspera::g_cfg.dormir_us, ::NcaEspera::g_cfg.max_us);
	std::fflush(stdout);
#else
	(void)program;
#endif
}
