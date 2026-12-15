#!/usr/bin/env python3
# (mt PROHIBIDO GRABAR, docs §24) Prueba mecanica de que el corte de la decision de barrera no cambio nada con KYTY_MT=0:
#  1) image.cpp y commandScheduler.cpp de ahora, con SOLO las sustituciones listadas deshechas, == los de 81b9911b3 (todo
#     el archivo). Lo unico que cambia de logica son dos bloques de GetBarriers (in_place y la via rapida parcial), que se
#     comparan por ejecucion: (2) los escribe tal cual, el de antes y el de ahora, en <dir>/BarreraGen.inc para
#     tests/BarreraPuraSim.cpp (millones de estados: misma respuesta, mismos contadores P7).
#  3) Las expresiones que ConsultaBarrera repite son las mismas lineas que las de GetBarriers.
# uso: python3 -I tests/BarreraPuraCheck.py <image.cpp orig> <image.cpp nuevo> <commandScheduler.cpp orig> <nuevo> <dir>
import re
import sys

io, inew, co, cnew, outdir = [open(a).read() if i < 4 else a for i, a in enumerate(sys.argv[1:6])]
ok = True


def fail(msg):
    global ok
    ok = False
    print("FALLO:", msg)


def cut(t, a, b, incl_b=True):
    i = t.index(a)
    j = t.index(b, i) + (len(b) if incl_b else 0)
    return t[i:j]


# --- bloques cambiados de GetBarriers -----------------------------------------------------------------------------
LAM_A = "	const auto     in_place     = [&]"
LAM_A_NEW = "	// (mt PROHIBIDO GRABAR) La decision, pura (barrierDecision.h)"
LAM_B = "		return in;\n	};\n"
LAM_B_NEW = "		return r.in;\n	};\n"
FP2_A = "	if (entry == nullptr && partial && !static_cast<bool>(destination_access & write_access) &&\n"
FP2_B = "		if (all) return barriers;\n	}\n"
FP2_B_NEW = "StagesCover))\n		return barriers;\n"
FP1 = "	if (entry == nullptr && !partial && backing.subresource_states.empty() && in_place(backing.state, transit_group, false))\n		return barriers;\n"

old_lam, new_lam = cut(io, LAM_A, LAM_B), cut(inew, LAM_A_NEW, LAM_B_NEW)
old_fp2, new_fp2 = cut(io, FP2_A, FP2_B), cut(inew, FP2_A, FP2_B_NEW)

# --- 1) archivo entero de image.cpp ----------------------------------------------------------------------------------
n = inew.replace(new_lam, old_lam, 1).replace(new_fp2, old_fp2, 1)
n = n.replace('#include "graphics/host_gpu/renderer/image/barrierDecision.h" // (mt PROHIBIDO GRABAR)\n'
              '#include "graphics/guest_gpu/mt/prohibidoGrabar.h"         // (mt PROHIBIDO GRABAR)\n', "", 1)
# El bloque nuevo (TransitStage, kTransitReads, ConsultaBarrera, ConsultaLimpieza, TransitProhibida) fuera, sacando de el
# los textos originales que Transit tenia en linea.
blk = cut(n, "namespace {\n// (mt PROHIBIDO GRABAR) Las etapas destino", "\n}\n\nvoid Image::Transit(", False) + "\n}\n\n"
stage_body = cut(blk, "	const auto transfer_access =", "	return destination_stage;\n", False)
reads_new = cut(blk, "constexpr vk::AccessFlags2 kTransitReads =", ";\n")
n = n.replace(blk, "", 1)
# (pg4, integracion) Con el modo activo Transit solo pregunta y sale sin efectos aunque no haga falta barrera.
guard_transit = ("	// (mt §24) Con el modo activo (prevalidacion) Transit solo PREGUNTA y sale sin efectos, haga falta barrera o no: los\n"
                 "	// efectos sin comando (P7, LaneSync::Note, LiveTrace, Envio1, PushSharedState/M7 de GetBarriers) los hace la\n"
                 "	// materializacion real, con el modo apagado.\n"
                 "	if (Mt::Prohibido::Activo()) {\n"
                 "		(void)TransitProhibida(destination_layout, destination_access, range);\n"
                 "		return;\n"
                 "	}\n")
if n.count(guard_transit) != 1: fail("guardia de Transit")
n = n.replace(guard_transit, "", 1)
n = n.replace("	const vk::PipelineStageFlags2 destination_stage = TransitStage(destination_access);\n", stage_body, 1)
reads_old = cut(io, "	constexpr auto reads = vk::AccessFlagBits2::eShaderRead", ";\n")
n = n.replace("	constexpr auto reads = kTransitReads;\n", reads_old, 1)
norm = lambda s: re.sub(r"\s+", " ", s.split("=", 1)[1])
if norm(reads_old) != norm(reads_new): fail("kTransitReads != reads de Transit")
guards = re.findall(r"\tif \(Mt::Prohibido::Necesita\(Mt::Prohibido::Punto::\w+\)\) return[ a-z]*; // \(mt PROHIBIDO GRABAR, §24\)\n", n)
for g in guards: n = n.replace(g, "", 1)
# (pg4) guardias de SparseRellenar / SparseUpdate (ligados de memoria y cola)
for g in re.findall(r"\tif \(Mt::Prohibido::Necesita\(Mt::Prohibido::Punto::Otro\)\) return[ 0]*; // \(mt §24, pg4: ligados de memoria / cola\)\n", n):
    n = n.replace(g, "", 1)
print("image.cpp: guardias de punto quitadas:", len(guards))
# Declaraciones nuevas de image.h no estan en image.cpp. Comparacion del archivo entero:
r1 = n == io
print("image.cpp reconstruido == 81b9911b3:", r1)
if not r1: fail("image.cpp")

# --- 1b) commandScheduler.cpp ----------------------------------------------------------------------------------------
c = cnew.replace('#include "graphics/guest_gpu/mt/prohibidoGrabar.h" // (mt PROHIBIDO GRABAR, docs §24)\n', "", 1)
cg = re.findall(r"\t+if \((?:command\.IsRendering\(\) && )?Mt::Prohibido::Necesita\(Mt::Prohibido::Punto::\w+\)\) return[ a-z]*; // \(mt §24\)\n", c)
for g in cg: c = c.replace(g, "", 1)
c = c.replace("	if (m_flush_deferred) Flush(); // (mt §24: Flush() lo comprueba)", "	if (m_flush_deferred) Flush();", 1)
print("commandScheduler.cpp: guardias quitadas:", len(cg))
r2 = c == co
print("commandScheduler.cpp reconstruido == 81b9911b3:", r2)
if not r2: fail("commandScheduler.cpp")

# --- 3) ConsultaBarrera repite las lineas de GetBarriers --------------------------------------------------------------
gb = cut(inew, "const Image::Barriers& Image::GetBarriers(", "\n}\n")
cb = cut(inew, "bool Image::ConsultaBarrera(", "\n}\n")
rep = [cut(gb, "	if (range && info.IsVolume()) {", "	}\n"), cut(gb, "	const bool partial =", ";\n"),
       cut(gb, "	const bool     guest        =", ";\n"), cut(gb, "	constexpr auto write_access =", ";\n"),
       cut(gb, "	const bool     raw          =", ";\n"), cut(gb, "	const bool     precise      =", ";\n")]
for s in rep:
    if s not in cb: fail("ConsultaBarrera no repite: " + s[:40])
print("ConsultaBarrera repite las", len(rep), "expresiones de GetBarriers:", all(s in cb for s in rep))

# --- 2) bloques para la simulacion -----------------------------------------------------------------------------------
def fn(name, lam, fp2):
    body = lam + FP1.replace("return barriers;", "return 1;") + fp2.replace("return barriers;", "return 2;")
    return ("template <class R>\nint " + name + "(R& self, DL destination_layout, DA destination_access, DS destination_stage, "
            "DA write_access, bool guest, bool raw, bool precise, bool partial, const void* entry, "
            "const std::optional<Rng>& range, int& fin, const VulkanImageState& final_state, uint64_t final_group) {\n"
            "	auto& backing = self.backing; auto& info = self.info; auto& transit_group = self.transit_group;\n"
            "	auto& transit_writes = self.transit_writes; (void)transit_writes; (void)transit_group;\n"
            + body +
            "	if (!(partial || !backing.subresource_states.empty())) fin = in_place(final_state, final_group, true) ? 1 : 0;\n"
            "	return 0;\n}\n")
open(outdir + "/BarreraGen.inc", "w").write("// generado por tests/BarreraPuraCheck.py: texto literal de GetBarriers\n" +
                                            fn("OrigFast", old_lam, old_fp2) + fn("NewFast", new_lam, new_fp2))
print("BarreraGen.inc escrito (bloques literales antes/ahora)")
print("RESULTADO:", "OK" if ok else "FALLO")
sys.exit(0 if ok else 1)
