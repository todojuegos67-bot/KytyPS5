#pragma once
// (kyty-base-multihilo, paso 5-1b) Espejo sin cerrojo de un mapa clave -> valor que un solo escritor actualiza bajo su
// cerrojo (p. ej. g_shader_map): direccionamiento abierto de capacidad fija, cada valor un objeto inmutable (uno nuevo si
// la clave se escribe otra vez; los viejos viven hasta el destructor: para mapas que cambian poco). Lectores en cualquier
// hilo, solo cargas atomicas. Lleno: no se publica (el lector no lo encuentra y corta). Clave 0 reservada.
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace EspejoMt {

template <class V, uint32_t Bits = 15>
class Espejo {
public:
	static constexpr uint32_t kCap = 1u << Bits, kSondeo = 64;
	Espejo(): m_keys(std::make_unique<std::atomic<uint64_t>[]>(kCap)), m_vals(std::make_unique<std::atomic<const V*>[]>(kCap)) {}
	Espejo(const Espejo&)            = delete;
	Espejo& operator=(const Espejo&) = delete;

	// Escritor (bajo el cerrojo del mapa). False: lleno.
	bool Publica(uint64_t key, const V& value) {
		if (key == 0) return false;
		for (uint32_t k = 0; k < kSondeo; ++k) {
			const uint32_t i   = Slot(key, k);
			const uint64_t cur = m_keys[i].load(std::memory_order_relaxed);
			if (cur != 0 && cur != key) continue;
			auto copy = std::make_unique<const V>(value);
			m_vals[i].store(copy.get(), std::memory_order_release); // (el valor antes que la clave)
			if (cur == 0) m_keys[i].store(key, std::memory_order_release);
			m_owned.push_back(std::move(copy));
			return true;
		}
		return false;
	}
	// Cualquier hilo, sin cerrojo. El puntero vive hasta el destructor.
	[[nodiscard]] const V* Busca(uint64_t key) const {
		if (key == 0) return nullptr;
		for (uint32_t k = 0; k < kSondeo; ++k) {
			const uint32_t i   = Slot(key, k);
			const uint64_t cur = m_keys[i].load(std::memory_order_acquire);
			if (cur == key) return m_vals[i].load(std::memory_order_acquire);
			if (cur == 0) return nullptr;
		}
		return nullptr;
	}

private:
	[[nodiscard]] static uint32_t Slot(uint64_t key, uint32_t k) noexcept {
		return static_cast<uint32_t>((((key >> 4u) * 0x9e3779b97f4a7c15ull) >> 40u) + k) & (kCap - 1u);
	}
	std::unique_ptr<std::atomic<uint64_t>[]> m_keys;
	std::unique_ptr<std::atomic<const V*>[]> m_vals;
	std::vector<std::unique_ptr<const V>>    m_owned; // (escritor)
};

} // namespace EspejoMt
