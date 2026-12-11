// (sin-perfil-gpu) KYTY_SIN_PERFIL_GPU (APAGADO por defecto, =1 encendido) / KYTY_SIN_PERFIL_GPU_AB (ventanas de
// KYTY_CONVAR_AB, en vivo): las marcas de reloj del perfilador de GPU del juego (ScopeBegin 0x999220 -> 0x99a080,
// ScopeEnd 0x999420 -> 0x99a0d0; Ghidra y razon en local/sin-perfil-gpu.h) dejan de emitirse.
// Sitios por FIRMA ENMASCARADA (no por direccion): el cuerpo entero de las dos funciones de reloj
//   mov rax,[rsi]; mov r8,rdi; test rax,rax; je +5; mov rdi,[rax]; jmp +9; mov rdi,[rsi+8]; test rdi,rdi; je ??;
//   push rbp; mov rbp,rsp; [add r8,0x20]; sub rsp,8; mov esi,0x28; xor edx,edx; xor ecx,ecx; mov r9d,3;
//   push 0; push 0; push 0; call rel32(??)
// debe aparecer exactamente 2 veces (una sin y otra con `add r8,0x20`) y las dos llamar a la misma funcion. Solo se
// cambia el desplazamiento de esos dos call, hacia una cueva (base + 0x80c0000, pagina 48: libres tras particulas +44).
// Apagado (sin KYTY_SIN_PERFIL_GPU ni ventanas A/B) no se parchea nada. Con KYTY_NATIVE_RENDER o KYTY_RENDER_NATIVO no se
// pone (siguen los ambitos por estos RELEASE_MEM).
constexpr uint64_t SinPerfilCave = 0x8000000 + 48 * 0x4000, SinPerfilCaveSize = 0x4000;

void InstallSinPerfilGpu(Program* program) {
#if defined(__x86_64__) || defined(_M_X64)
	if (program == nullptr || program->file_name.filename() != "eboot.bin" || !Libs::Graphics::DemonsSouls::IsSupportedGame() ||
	    ::SinPerfilGpu::Modo() == 0)
		return;
	const auto refuse = [](const char* why) {
		std::printf("[sin-perfil-gpu] NO puesto: %s (el juego manda sus marcas de perfilador como siempre)\n", why);
		std::fflush(stdout);
	};
	if (NativeRender::On()) return refuse("KYTY_NATIVE_RENDER sigue los ambitos por estas marcas");
	if (RenderNativo::Mode() != 0) return refuse("KYTY_RENDER_NATIVO captura los pases por estas marcas");
	const uint64_t base = program->base_vaddr;
	// Solo el codigo: hasta 0x2400000 (las cadenas empiezan antes de 0x23f0000 en 01.007.000; sobra margen).
	const uint64_t size = program->mapped_size < 0x2400000 ? program->mapped_size : 0x2400000;
	if (size < 0x100000 || base > UINT64_MAX - SinPerfilCave - SinPerfilCaveSize) return refuse("eboot demasiado corto");
	if (!Libs::Graphics::HostMemoryRangeIsReadable(base, size)) return refuse("el codigo del eboot no se puede leer entero");

	// -1 = comodin.
	static constexpr int16_t Cabeza[] = {0x48, 0x8b, 0x06, 0x49, 0x89, 0xf8, 0x48, 0x85, 0xc0, 0x74, 0x05, 0x48, 0x8b,
	                                     0x38, 0xeb, 0x09, 0x48, 0x8b, 0x7e, 0x08, 0x48, 0x85, 0xff, 0x74, -1,   0x55,
	                                     0x48, 0x89, 0xe5};
	static constexpr uint8_t Suma[] = {0x49, 0x83, 0xc0, 0x20};
	static constexpr uint8_t Cola[] = {0x48, 0x83, 0xec, 0x08, 0xbe, 0x28, 0x00, 0x00, 0x00, 0x31, 0xd2, 0x31, 0xc9,
	                                   0x41, 0xb9, 0x03, 0x00, 0x00, 0x00, 0x6a, 0x00, 0x6a, 0x00, 0x6a, 0x00, 0xe8};
	const auto* p = reinterpret_cast<const uint8_t*>(base);
	uint64_t    calls[2] {};  // direccion del e8 de cada sitio ([0] sin suma = begin, [1] con suma = end)
	int         halladas[2] {};
	const uint64_t lim = size - (sizeof(Cabeza) / sizeof(Cabeza[0]) + sizeof(Suma) + sizeof(Cola) + 4);
	for (uint64_t i = 0; i < lim; ++i) {
		if (p[i] != 0x48 || p[i + 1] != 0x8b || p[i + 2] != 0x06) continue;
		bool ok = true;
		for (size_t k = 0; k < sizeof(Cabeza) / sizeof(Cabeza[0]) && ok; ++k)
			ok = Cabeza[k] < 0 || p[i + k] == static_cast<uint8_t>(Cabeza[k]);
		if (!ok) continue;
		uint64_t j    = i + sizeof(Cabeza) / sizeof(Cabeza[0]);
		const int con = std::memcmp(p + j, Suma, sizeof(Suma)) == 0 ? 1 : 0;
		if (con != 0) j += sizeof(Suma);
		if (std::memcmp(p + j, Cola, sizeof(Cola)) != 0) continue;
		calls[con] = base + j + sizeof(Cola) - 1;
		++halladas[con];
	}
	if (halladas[0] != 1 || halladas[1] != 1) {
		std::printf("[sin-perfil-gpu] firma: %d sitios begin, %d sitios end (hacen falta 1 y 1)\n", halladas[0], halladas[1]);
		return refuse("la firma no da exactamente los dos sitios (otra version u otro gancho)");
	}
	uint64_t destino[2] {};
	for (int s = 0; s < 2; ++s) {
		int32_t d = 0;
		std::memcpy(&d, reinterpret_cast<const void*>(calls[s] + 1), sizeof(d));
		destino[s] = calls[s] + 5 + static_cast<int64_t>(d);
	}
	if (destino[0] != destino[1] || destino[0] < base || destino[0] >= base + size ||
	    std::memcmp(reinterpret_cast<const void*>(destino[0]), "\x55\x48\x89\xe5", 4) != 0)
		return refuse("los dos call no van a la misma funcion de RELEASE_MEM");

	const uint64_t requested = base + SinPerfilCave;
	const uint64_t cave = Libs::LibKernel::Memory::AllocateRuntimeMemory(requested, SinPerfilCaveSize, Common::VirtualMemory::Mode::ExecuteReadWrite,
	                                                                     "demons_souls_sin_perfil_gpu", true);
	if (cave != requested) {
		if (cave != 0) Libs::LibKernel::Memory::FreeGuestMemory(cave, SinPerfilCaveSize);
		return refuse("sin memoria ejecutable junto al eboot");
	}
	// Cueva (entrada con rsp = 8 mod 16, los 3 argumentos de pila del juego encima de la vuelta):
	//   push rdi,rsi,rdx,rcx,r8,r9; sub rsp,8; mov rax,Decidir; call rax; add rsp,8; pop r9..rdi;
	//   test eax,eax; jnz +12; mov rax,original; jmp rax; xor eax,eax; ret
	const uint64_t decidir = reinterpret_cast<uint64_t>(&::SinPerfilGpu::Decidir);
	std::array<uint8_t, 56> stub {0x57, 0x56, 0x52, 0x51, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xec, 0x08, 0x48, 0xb8, 0, 0, 0, 0, 0,
	                              0, 0, 0, 0xff, 0xd0, 0x48, 0x83, 0xc4, 0x08, 0x41, 0x59, 0x41, 0x58, 0x59, 0x5a, 0x5e, 0x5f, 0x85,
	                              0xc0, 0x75, 0x0c, 0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0, 0x31, 0xc0, 0xc3, 0xcc};
	std::memcpy(stub.data() + 14, &decidir, sizeof(uint64_t));
	std::memcpy(stub.data() + 42, &destino[0], sizeof(uint64_t));
	std::memcpy(reinterpret_cast<void*>(cave), stub.data(), stub.size());
	if (!Common::VirtualMemory::FlushInstructionCache(cave, stub.size()) ||
	    !Libs::LibKernel::Memory::ProtectGuestMemory(cave, SinPerfilCaveSize, Common::VirtualMemory::Mode::ExecuteRead, nullptr)) {
		Libs::LibKernel::Memory::FreeGuestMemory(cave, SinPerfilCaveSize);
		return refuse("no se pudo preparar la cueva");
	}
	// Antes de que corran los hilos del juego (como los demas ganchos de Install): el codigo del eboot sigue escribible.
	for (const uint64_t call: calls) {
		const auto d = static_cast<int32_t>(static_cast<int64_t>(cave) - static_cast<int64_t>(call + 5));
		std::memcpy(reinterpret_cast<void*>(call + 1), &d, sizeof(d));
		Common::VirtualMemory::FlushInstructionCache(call, 5);
	}
	std::printf("[sin-perfil-gpu] puesto: eboot+0x%llx (ScopeBegin) y eboot+0x%llx (ScopeEnd) -> cueva; RELEASE_MEM de reloj "
	            "eboot+0x%llx solo si no toca saltar (%s)\n",
	            static_cast<unsigned long long>(calls[0] - base), static_cast<unsigned long long>(calls[1] - base),
	            static_cast<unsigned long long>(destino[0] - base),
	            ::SinPerfilGpu::Modo() == 2 ? "solo en las ventanas KYTY_SIN_PERFIL_GPU_AB=1; las demas como siempre"
	                                        : "KYTY_SIN_PERFIL_GPU=1");
	std::fflush(stdout);
#else
	(void)program;
#endif
}
