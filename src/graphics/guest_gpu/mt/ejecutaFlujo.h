#ifndef EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTAFLUJO_H_
#define EMULATOR_SRC_GRAPHICS_GUEST_GPU_MT_EJECUTAFLUJO_H_
// (kyty-base-multihilo, paso 3c-a, docs/DISENO-MULTIHILO.md §31) La union de una LISTA de segmentos ya grabados por T
// dentro del flujo del grabador Kyty.Record: el primario no se graba en el hilo de render, sino como paquetes en orden
// (record_draw manda cada draw como paquete; aqui un paquete "ExecuteCommands" con los secundarios). Generico (el emulador:
// GrabacionKyty::EjecutaEnFlujo; la prueba: tests/EjecutaFlujoSim.cpp con un modelo de Kyty.Record).
//
// Por segmento, en orden, EXACTAMENTE lo de GrabacionKyty::Ejecuta (un segmento):
//   vacio -> valla Libre;  descarte (SeDescartaria) -> Suelta y PARA (las draws de ese segmento y las siguientes van en
//   serie: quien llama las graba antes de seguir);  si no: barreras previas del segmento (las de quien llama) ->
//   EndRendering del primario (el pase abierto se cierra: el secundario abre y cierra los suyos, §20) -> efectos en orden
//   (BindPipelineHandle, FrameGen::OnBeginRendering: no graban) -> su secundario al paquete -> InvalidateGraphicsState ->
//   si su ultimo pase limpia: ResumeRendering(ultimo).
// Coalescido: los secundarios seguidos van en UN paquete mientras nada se grabe en el primario entre ellos; antes de
// grabar algo en el primario (barrera, EndRendering con pase abierto, ResumeRendering) el paquete pendiente se emite, asi
// el orden en el flujo es el de la serie. Las vallas y los Slots se marcan con el tick de la entrega DESPUES de emitir su
// paquete (como Pools::Execute): el Lane solo recicla cuando la GPU completa ese tick, y la entrega va detras en el flujo.
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace Libs::Graphics::Mt::EjecutaFlujo {

// P (por segmento i de la lista):
//   bool Vacio(i); bool Descarta(i) [sin efectos]; void Suelta(i); void LibreVacio(i);
//   void Previas(i)        [barreras previas del segmento en el primario: graba];
//   bool Abierto();  void Cierra()  [EndRendering: graba si Abierto()];
//   void Efectos(i)        [no graban];
//   H    Handle(i);  void Emite(std::span<const H>)  [el paquete ExecuteCommands];
//   void Marca(i, tick)    [valla + Slot];
//   void Invalida();
//   bool Reanuda(i)        [si DejaPaseConLimpieza];  void Resume(i) [graba];
//   bool HayPrevias(i).
// Devuelve cuantos segmentos se consumieron (ejecutados o vacios); el siguiente (si lo hay) se descarto (ya Suelta) y
// los de despues no se tocaron.
template <class P, class H>
size_t Ejecuta(P& p, size_t n, uint64_t tick, std::vector<H>& pendientes, std::vector<size_t>& indices) {
	pendientes.clear();
	indices.clear();
	const auto emite = [&] {
		if (pendientes.empty()) return;
		p.Emite(std::span<const H>(pendientes.data(), pendientes.size()));
		for (const size_t j: indices) p.Marca(j, tick);
		pendientes.clear();
		indices.clear();
	};
	size_t i = 0;
	for (; i < n; ++i) {
		if (p.Vacio(i)) {
			p.LibreVacio(i);
			continue;
		}
		if (p.Descarta(i)) {
			emite();
			p.Suelta(i);
			return i;
		}
		if (p.HayPrevias(i)) {
			emite();
			p.Previas(i);
		}
		if (p.Abierto()) {
			emite();
			p.Cierra();
		}
		p.Efectos(i);
		pendientes.push_back(p.Handle(i));
		indices.push_back(i);
		p.Invalida();
		if (p.Reanuda(i)) {
			emite();
			p.Resume(i);
		}
	}
	emite();
	return i;
}

} // namespace Libs::Graphics::Mt::EjecutaFlujo

#endif
