#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLALIMPIO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLALIMPIO_H_
// (int-weave-fix2, docs §48) Un V# de solo lectura LIMPIO en el worker del weave (TableBlocksT<Worker>, local/table-xpr.inc)
// y su prueba en orden en la serie (WeaveAplica, Accion::Rango). El mismo codigo lo usan el emulador y
// tests/TablaLimpioSim.cpp (con una cache modelo sobre el indice MH y los sellos reales de local/buffercache-mh.h).
//
// Por que hacia falta (log 20261216-103716-510: "obtener (estructural)" 194 265, RESUELTAS 0): la tabla del worker es SUYA
// (OwnTable) y empieza vacia; su `held` por V# solo se llenaba con ObtainBuffer, que el worker no puede llamar (registra,
// sube, marca). Asi que TODO V# de solo lectura no sucio era hueco en el worker, aunque la serie, con el mismo estado, lo
// resolvia sin crear nada (su `held` ya estaba hecho, o ObtainBuffer solo devolvia el bufer que ya cubria el rango).
// Aqui: el mismo bufer que FindBuffer daria, por el indice MH sin cerrojo (LookupBufferMh: id publicado, vida por EBR, y
// sellos §13: ninguna pagina con escrituras de la CPU sin subir), con las epocas leidas ANTES.
// La serie lo acepta en orden solo si: registro de buferes igual al del principio de la llamada (Accion::Prueba: ningun
// bufer nuevo ni quitado -> FindBuffer daria el mismo) y, por rango, epoca de CPU igual y sin escritura de la GPU
// (ValidaRango: ni la CPU lo ensucio ni la GPU lo escribio desde la prueba del worker) y el bufer de ahora da la misma
// direccion (ValidaBufer).
#include <cstdint>

namespace Libs::Graphics::Mt::TablaLimpio {

struct Limpio {
	uint64_t device = 0; // direccion de dispositivo del rango (bufer + desplazamiento)
	uint64_t reg    = 0; // epoca de registro leida ANTES de buscar
	uint64_t cpu    = 0; // epoca de CPU del rango leida ANTES de buscar
};

// Controles (solo la simulacion): errores metidos a proposito que la prueba debe cazar.
struct Controles {
	bool sin_sellos     = false; // (el modelo) busca sin mirar los sellos §13 (paginas sucias de la CPU)
	bool sin_pendientes = false; // no mira las protecciones en cola (pagina limpia aun escribible sin falta)
	bool epoca_despues  = false; // lee la epoca de CPU DESPUES de buscar (una escritura entre medias no se ve)
};

// Worker. `Bc`: BufferCache (o el modelo); `Hit`: BufferCache::MhHit. `cpu_written`: lo que dijo BloquesChk::CpuWritten
// (sucio de la CPU: no es limpio). false = hueco (la draw la hace la serie).
template <class Hit, class Bc>
[[nodiscard]] bool Resuelve(Bc& bc, uint64_t address, uint64_t size, bool cpu_written, uint64_t region_size, Limpio& out,
                            const Controles& c = {}) {
	if (cpu_written || size == 0) return false;
	const uint64_t reg = bc.RegistrationEpoch();
	uint64_t       cpu = c.epoca_despues ? 0 : bc.CpuModificationEpoch(address, size);
	if (!c.epoca_despues && cpu == 0) return false;
	if (!c.sin_pendientes)
		for (uint64_t region = address / region_size; region <= (address + size - 1) / region_size; ++region)
			if (bc.DeferredProtectionPending(region * region_size)) return false;
	Hit hit;
	if (!bc.LookupBufferMh(address, size, hit) || hit.buffer == nullptr) return false;
	if (bc.IsRegionCpuModified(address, size) || bc.IsRegionGpuModified(address, size)) return false;
	if (c.epoca_despues) cpu = bc.CpuModificationEpoch(address, size);
	else if (bc.CpuModificationEpoch(address, size) != cpu) return false;
	if (cpu == 0) return false;
	out = {hit.buffer->BufferDeviceAddress() + hit.offset, reg, cpu};
	return true;
}

// Serie, en orden (WeaveAplica, Accion::Rango): lo que el worker leyo con epoca de CPU `cpu` sigue igual (misma epoca: la
// CPU no ensucio ninguna pagina; la epoca sube ANTES de dejar escribir) y la GPU no lo escribio.
template <class Bc>
[[nodiscard]] bool ValidaRango(Bc& bc, uint64_t address, uint64_t size, uint64_t cpu) {
	return bc.CpuModificationEpoch(address, size) == cpu && !bc.IsRegionGpuModified(address, size);
}

// Serie, en orden (WeaveAplica, Accion::Bufer): el bufer que la serie encontraria AHORA para el rango (FindBuffer +
// GetBufferIfLive, lo primero que hace ObtainBuffer) da la misma direccion de dispositivo que uso el worker. Hace falta
// ademas de Accion::Prueba (registro igual): ChangeRegister sube la epoca de registro ANTES de escribir el indice, asi que
// un worker que lee la epoca nueva puede encontrar aun el bufer de antes en el indice (la simulacion lo encontro:
// tests/TablaLimpioSim.cpp, control sin-bufer). `Bc::DeviceDeBufer(dir, tam)`: 0 si ningun bufer vivo lo cubre.
template <class Bc>
[[nodiscard]] bool ValidaBufer(const Bc& bc, uint64_t address, uint64_t size, uint64_t device) {
	return device != 0 && bc.DeviceDeBufer(address, size) == device;
}

} // namespace Libs::Graphics::Mt::TablaLimpio

#endif // EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_TABLALIMPIO_H_
