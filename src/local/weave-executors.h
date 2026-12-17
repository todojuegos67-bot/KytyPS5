#pragma once
// wolv-weave-b pieza (e): los executors por hilo de los workers del weave sobre el RenderExecutor de Wolverine.
// Copiado/adaptado de DevList1454/KytyPS5 (weave-base 7bc1a47b2, GPL-2): Spec translator.executors y
// RenderContext::SetThreadExecutors (speculation.cpp), aqui en una pieza propia.
//
// Cada worker tiene sus propios RenderExecutor (draw y compute: Wolverine usa uno para ambos en el hilo GPU; el worker
// tiene los dos porque nunca ejecuta un dispatch, son puntos de corte del hilo GPU, y su compute es solo su borrador).
// Bind los pone para el hilo que llama mientras dura (RenderContext::GetRenderExecutor/GetComputeRenderExecutor
// devuelven los suyos solo con Weave::Enabled()); al salir deja los que habia. El hilo GPU nunca los pone: lo que el
// hilo GPU traduce sigue en los executors del renderizador.
//
// Al empezar cada parcela (Bind con fresh = true) el executor olvida lo que llevaba de un draw al siguiente
// (WeaveForgetCarried): la grabacion de la parcela empieza sin nada ligado. Si hay duda, se desconfia de la parcela.
//
// Solo lo usa el weave (apagado-identico.sh lo comprueba): con KYTY_WEAVE apagado no se crea ninguno.

#include "common/assert.h"
#include "graphics/host_gpu/renderer/render.h"
#include "graphics/host_gpu/renderer/renderContext.h"
#include "weave.h"

#include <memory>

namespace Weave {

class WorkerExecutors {
public:
	explicit WorkerExecutors(Libs::Graphics::RenderContext& context)
	    : m_draw(std::make_unique<Libs::Graphics::RenderExecutor>(context)),
	      m_compute(std::make_unique<Libs::Graphics::RenderExecutor>(context)) {
		m_table.draw    = m_draw.get();
		m_table.compute = m_compute.get();
	}
	WorkerExecutors(const WorkerExecutors&)            = delete;
	WorkerExecutors& operator=(const WorkerExecutors&) = delete;

	[[nodiscard]] Libs::Graphics::RenderExecutor&                   Draw() noexcept { return *m_draw; }
	[[nodiscard]] Libs::Graphics::RenderExecutor&                   Compute() noexcept { return *m_compute; }
	[[nodiscard]] const Libs::Graphics::RenderContext::Executors* Table() const noexcept { return &m_table; }

	// A parcel's start: what the executors carried from the last parcel is dropped.
	void ForgetCarried() noexcept {
		m_draw->WeaveForgetCarried();
		m_compute->WeaveForgetCarried();
	}

	// The calling thread translates with these executors while the scope lasts; the previous ones come back after.
	class Bind {
	public:
		Bind(WorkerExecutors& executors, bool fresh, bool on_gpu_thread) noexcept
		    : m_previous(Libs::Graphics::RenderContext::ThreadExecutors()) {
			// The GPU thread's draws stay on the renderer's executors (and a bind there would be a worker's state seen
			// by the in-order path).
			EXIT_IF(on_gpu_thread);
			if (fresh) executors.ForgetCarried();
			Libs::Graphics::RenderContext::SetThreadExecutors(executors.Table());
		}
		~Bind() { Libs::Graphics::RenderContext::SetThreadExecutors(m_previous); }
		Bind(const Bind&)            = delete;
		Bind& operator=(const Bind&) = delete;

	private:
		const Libs::Graphics::RenderContext::Executors* m_previous;
	};

private:
	std::unique_ptr<Libs::Graphics::RenderExecutor> m_draw;
	std::unique_ptr<Libs::Graphics::RenderExecutor> m_compute;
	Libs::Graphics::RenderContext::Executors         m_table;
};

} // namespace Weave
