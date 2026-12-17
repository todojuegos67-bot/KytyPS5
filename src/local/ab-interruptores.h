// Traído de todojuegos67-bot/kytyps5 (GPL-2)
#pragma once
// (render-ab) Interruptores del emulador que una ventana de KYTY_CONVAR_AB puede encender: "KYTY_NOMBRE=valor" dentro de
// la ventana (junto a los convars "nombre:valor"). Cada interruptor nombrado en alguna ventana vale 0 en las ventanas que
// no lo ponen. El codigo que se mide lee su valor con Valor("KYTY_NOMBRE") una vez (puntero estable) y luego una carga
// relajada por uso: AbInterruptores::Slot("KYTY_X")->load(std::memory_order_relaxed).
// Sin KYTY_CONVAR_AB la tabla esta vacia y Slot devuelve un interruptor que siempre vale 0.
#include <atomic>
#include <cstring>

namespace AbInterruptores {

constexpr int Max = 32;
struct Entry {
	char             name[48] {};
	std::atomic<int> value {0};
};
inline Entry            g_table[Max];
inline std::atomic<int> g_count {0};
inline std::atomic<int> g_zero {0};
inline std::atomic<bool> g_ready {false}; // KYTY_CONVAR_AB ya leido (antes, Slot aun no sabe los nombres)

// Al leer KYTY_CONVAR_AB (antes del primer flip, un solo hilo).
inline std::atomic<int>* Register(const char* name, size_t len) {
	const int n = g_count.load(std::memory_order_relaxed);
	for (int i = 0; i < n; ++i)
		if (std::strlen(g_table[i].name) == len && std::strncmp(g_table[i].name, name, len) == 0) return &g_table[i].value;
	if (n >= Max || len == 0 || len >= sizeof(g_table[0].name)) return nullptr;
	std::memcpy(g_table[n].name, name, len);
	g_table[n].name[len] = '\0';
	g_count.store(n + 1, std::memory_order_release);
	return &g_table[n].value;
}

// Para el codigo que se mide: el interruptor con ese nombre (siempre 0 si ninguna ventana lo nombra).
[[nodiscard]] inline std::atomic<int>* Slot(const char* name) {
	const int n = g_count.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i)
		if (std::strcmp(g_table[i].name, name) == 0) return &g_table[i].value;
	return &g_zero;
}

// Como Slot, guardado en `cache` (un static del sitio que lo usa) una vez leido KYTY_CONVAR_AB: una carga por uso.
[[nodiscard]] inline int Cached(std::atomic<int>*& cache, const char* name) {
	if (cache == nullptr) {
		if (!g_ready.load(std::memory_order_acquire)) return 0;
		cache = Slot(name);
	}
	return cache->load(std::memory_order_relaxed);
}

} // namespace AbInterruptores
