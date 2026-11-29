#pragma once
// (tej-barrera2, KYTY_TEJ=4) Barreras de imagen que el hilo de render graba por la TRADUCCION NORMAL (no gancho) mientras
// la sonda mide (vkCmdPipelineBarrier/2, generate-vulkan-recording.py): log 20261129-193355-498, VERIFICA apagaba por
// End+PipelineBarrier+Begin del mismo rendering tras 8 de 28 draws, que el trabajador no hizo. Cada VkImage con transicion
// (layout, acceso o etapas) queda apuntada; TejCose::Try no cose un paquete cuya lista de imagenes (p.ist) lleve una de
// ellas (es una imagen que el render transiciona dentro de paquetes: el estado del trabajador no basta). Seguro: solo
// deja paquetes sin coser. KYTY_TECHO=1: detalle de las primeras (imagen, layouts, acceso/etapas, si estaba en p.ist).
#include <vulkan/vulkan.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "local/tej-coser-sonda.h"

namespace TejBarrera {

inline constexpr uint32_t kN = 1024;
inline std::atomic<uint64_t> g_set[kN] {}; // VkImage (direccion abierta; escribe solo el render)
inline std::atomic<uint32_t> g_n {0};
inline std::atomic<uint64_t> g_seen {0}, g_full {0}, g_in_ist {0}, g_not_ist {0}, g_refused {0};
inline thread_local std::vector<uint64_t> t_ver_imgs; // VkImage de p.ist del paquete que el render verifica ahora

[[nodiscard]] inline uint32_t Slot(uint64_t v) noexcept { return static_cast<uint32_t>((v * 0x9e3779b97f4a7c15ull) >> 54); }
[[nodiscard]] inline bool Has(uint64_t v) noexcept {
	if (v == 0 || g_n.load(std::memory_order_relaxed) == 0) return false;
	for (uint32_t i = Slot(v), k = 0; k < kN; ++k, i = (i + 1) & (kN - 1)) {
		const uint64_t x = g_set[i].load(std::memory_order_relaxed);
		if (x == v) return true;
		if (x == 0) return false;
	}
	return false;
}
// Lleno: Try lo trata como 'todas' (no cose nada).
[[nodiscard]] inline bool Full() noexcept { return g_full.load(std::memory_order_relaxed) != 0; }
inline void Learn(uint64_t v) noexcept {
	if (v == 0 || Has(v)) return;
	if (g_n.load(std::memory_order_relaxed) >= kN / 2) {
		g_full.store(1, std::memory_order_relaxed);
		return;
	}
	for (uint32_t i = Slot(v), k = 0; k < kN; ++k, i = (i + 1) & (kN - 1))
		if (g_set[i].load(std::memory_order_relaxed) == 0) {
			g_set[i].store(v, std::memory_order_relaxed), g_n.fetch_add(1, std::memory_order_relaxed);
			return;
		}
}
[[nodiscard]] inline bool TechoOn() noexcept {
	static const bool on = [] {
		const char* v = std::getenv("KYTY_TECHO");
		return v != nullptr && std::atoi(v) != 0;
	}();
	return on;
}
inline void One(uint64_t image, uint32_t old_l, uint32_t new_l, uint64_t src_a, uint64_t dst_a, uint64_t src_s, uint64_t dst_s) noexcept {
	if (!TejCoser::t_stack || TejCoser::t_who_port || image == 0) return; // (solo el render, traduccion normal)
	if (old_l == new_l && src_a == dst_a && src_s == dst_s) return;
	g_seen.fetch_add(1, std::memory_order_relaxed);
	bool in_ist = false;
	for (const auto x: t_ver_imgs) in_ist |= x == image;
	if (!t_ver_imgs.empty()) (in_ist ? g_in_ist : g_not_ist).fetch_add(1, std::memory_order_relaxed);
	Learn(image);
	static std::atomic<uint32_t> shown {0};
	if (TechoOn() && shown.fetch_add(1, std::memory_order_relaxed) < 12)
		std::printf("[tej-barrera] render (traduccion normal) imagen 0x%llx layout %u -> %u, acceso 0x%llx -> 0x%llx, etapas 0x%llx -> 0x%llx,"
		            " gancho %s, en p.ist del paquete verificado: %s\n",
		            static_cast<unsigned long long>(image), old_l, new_l, static_cast<unsigned long long>(src_a),
		            static_cast<unsigned long long>(dst_a), static_cast<unsigned long long>(src_s), static_cast<unsigned long long>(dst_s),
		            TejCoser::t_who != nullptr ? TejCoser::t_who : "-", t_ver_imgs.empty() ? "sin verificar" : in_ist ? "SI" : "no");
}
inline void Note1(VkPipelineStageFlags src_s, VkPipelineStageFlags dst_s, uint32_t n, const VkImageMemoryBarrier* b) noexcept {
	for (uint32_t i = 0; b != nullptr && i < n; ++i)
		One(reinterpret_cast<uint64_t>(b[i].image), b[i].oldLayout, b[i].newLayout, b[i].srcAccessMask, b[i].dstAccessMask, src_s, dst_s);
}
inline void Note2(const VkDependencyInfo* d) noexcept {
	if (d == nullptr) return;
	for (uint32_t i = 0; d->pImageMemoryBarriers != nullptr && i < d->imageMemoryBarrierCount; ++i) {
		const auto& b = d->pImageMemoryBarriers[i];
		One(reinterpret_cast<uint64_t>(b.image), b.oldLayout, b.newLayout, b.srcAccessMask, b.dstAccessMask, b.srcStageMask, b.dstStageMask);
	}
}
inline void Print() {
	if (!TechoOn()) return;
	std::printf("[tej-barrera] transiciones de imagen del render en paquetes medidos %llu (en p.ist del verificado %llu, fuera %llu),"
	            " imagenes apuntadas %u%s, paquetes no cosidos por ellas %llu\n",
	            static_cast<unsigned long long>(g_seen.load()), static_cast<unsigned long long>(g_in_ist.load()),
	            static_cast<unsigned long long>(g_not_ist.load()), g_n.load(), Full() ? " (LLENO: no se cose)" : "",
	            static_cast<unsigned long long>(g_refused.load()));
}

} // namespace TejBarrera
