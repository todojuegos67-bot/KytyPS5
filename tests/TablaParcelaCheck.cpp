// (int-weave2-b) Puente B->C: draw de tabla y gancho de copia lineal 0x141 como Accion (no hueco). rc 0 = OK.
#include "graphics/guest_gpu/mt/tablaParcela.h"
using namespace Libs::Graphics::Mt;
int main() {
	static Weave::Resultado<64> r; Weave::Constructor<64> c(r); Weave::Resultado<64>::Imagen img{};
	if (!c.Abre(img)) return 2;
	TablaPol::Slot s{}; s.tipo = TablaPol::Tipo::Bufer; s.dir = 0x10000; s.tam = 8192; s.marca = true;
	static_assert(TablaPol::ClaseGancho(0x141) == Weave::Clase::Accion);
	bool ok = TablaPol::PublicaDraw(c, &s, 1, 0, 5, 1) && TablaPol::PublicaCopiaLineal(c, 0x20000, 0x30000, 100, 5, 6, 2) &&
	          c.CierraTramo(Weave::Motivo::Fin);
	return ok && r.tramos.Tam() == 1 && r.hechos.Tam() == 2 && r.escrituras.Tam() == 3 ? 0 : 1;
}
