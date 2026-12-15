#!/usr/bin/env python3
# (mt materializa, docs §23) Prueba mecanica: ExecutePreparedDraw de antes == cuerpo de MaterializaDraw + GrabaDraw de
# ahora con solo las sustituciones de almacenamiento listadas abajo deshechas. Si sale False, el corte cambio logica.
# uso: python3 -I tests/MaterializaSplitCheck.py <renderDraw.cpp original (6c9c7d69f)> <renderDraw.cpp actual>
import sys
o = open(sys.argv[1]).read(); n = open(sys.argv[2]).read()
def body(t, sig):
    i = t.index(sig); j = t.index("{\n", i) + 2; k = t.index("\n}\n", j); return t[j:k + 1]
ob = body(o, "bool RenderExecutor::ExecutePreparedDraw(")
mb = body(n, "void RenderExecutor::MaterializaDraw(")
gb = body(n, "void RenderExecutor::GrabaDraw(")
gb = gb[gb.index("	// Upscaling"):]
mb = mb.replace("	(void)submit_id;\n	(void)set_bind_debug;\n	(void)set_auto_debug;\n", "")
inv = [
 ("			m.Termina(true);\n			return;\n", "			return true;\n"),
 ("		m.Termina(false);\n		return;\n", "		return false;\n"),
 ("			m.Termina(false);\n			return;\n", "			return false;\n"),
 ("	m.mesh_active          = state.vs_input_info.stage.program->stage == ShaderType::Mesh;\n	const bool mesh_active = m.mesh_active;\n	uint32_t&  mesh_groups = m.mesh_groups;\n",
  "	const bool mesh_active = state.vs_input_info.stage.program->stage == ShaderType::Mesh;\n	uint32_t   mesh_groups = 0;\n"),
 ("	m.binding_storage.emplace(kyty_local_binding_scratch_mode.load(std::memory_order_relaxed) != 0);\n	auto& bindings = m.binding_storage->Get();\n",
  "	NativePreparationScratch<GraphicsBindings> binding_storage(\n	    kyty_local_binding_scratch_mode.load(std::memory_order_relaxed) != 0);\n	auto& bindings = binding_storage.Get();\n"),
 ("	auto& vertex_bindings = m.vertex_bindings;\n	auto& index_binding   = m.index_binding;\n	auto& gpu_args        = m.gpu_args;\n",
  "	PreparedVertexBuffers vertex_bindings;\n	PreparedIndexBuffer   index_binding;\n	std::pair<Buffer*, uint64_t> gpu_args {};\n"),
 ("	m.rendering = AcquireRenderTargets(buffer, state.color_info, state.color_count, state.depth_info,\n	                                   bindings.pixel, usos);",
  "	const auto rendering =\n	    AcquireRenderTargets(buffer, state.color_info, state.color_count, state.depth_info,\n	                         bindings.pixel);"),
 ("	m.pipeline = &pipeline;\n", ""),
 ("	int& flip_slot = m.flip_slot;\n", "	int flip_slot = -1;\n"),
 ("	bool& record_draw = m.record_draw;\n", "	bool record_draw = false;\n"),
 # (pg5, I1) el EXIT_IF de los argumentos indirectos no salta con el modo activo (ObtainBuffer da nulo si pide grabar)
 ("			EXIT_IF(!::Libs::Graphics::Mt::Prohibido::Activo() && gpu_args.first == nullptr); // (mt §24, pg5: nulo si pidio grabar)\n",
  "			EXIT_IF(gpu_args.first == nullptr);\n")]
for a, b in inv:
    assert mb.count(a) >= 1, a[:50]; mb = mb.replace(a, b)
rec = "	LiveCounters::ScopedUs timed(LiveCounters::DrawUs);\n" + mb + gb + "	return true;\n"
ok = rec == ob
print("ExecutePreparedDraw reconstruido == original:", ok)
sys.exit(0 if ok else 1)
