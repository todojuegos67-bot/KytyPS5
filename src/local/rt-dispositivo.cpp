// (fork-weave-rt, fase 1) Ver rt-dispositivo.h.
#include "rt-dispositivo.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace RtDispositivo {
namespace {
bool        g_soportado = false; // extensiones + features presentes y encadenadas
bool        g_activo    = false;
const char* g_motivo    = "KYTY_HWRT no pedido";

bool Tiene(const std::vector<vk::ExtensionProperties>& v, const char* n) {
	for (const auto& e: v)
		if (std::strcmp(e.extensionName, n) == 0) return true;
	return false;
}
bool Tiene(const std::vector<const char*>& v, const char* n) {
	for (const char* e: v)
		if (std::strcmp(e, n) == 0) return true;
	return false;
}
} // namespace

bool Pedido() {
	static const bool pedido = [] {
		const char* v = std::getenv("KYTY_HWRT");
		return v != nullptr && std::strcmp(v, "1") == 0;
	}();
	return pedido;
}

void AnadirExtensiones(const std::vector<vk::ExtensionProperties>& disponibles, std::vector<const char*>& extensiones) {
	if (!Pedido()) return;
	const char* necesarias[] {VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
	                          VK_KHR_RAY_QUERY_EXTENSION_NAME};
	for (const char* n: necesarias) {
		if (!Tiene(disponibles, n)) {
			g_motivo = "la grafica no tiene las extensiones de RT";
			std::printf("[rt] la grafica no tiene %s: ray tracing por hardware apagado\n", n);
			std::fflush(stdout);
			return;
		}
	}
	for (const char* n: necesarias)
		if (!Tiene(extensiones, n)) extensiones.push_back(n);
}

void* EncadenarFeatures(vk::PhysicalDevice fisico, const std::vector<const char*>& extensiones, void* next) {
	if (!Pedido()) return next;
	if (!Tiene(extensiones, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) || !Tiene(extensiones, VK_KHR_RAY_QUERY_EXTENSION_NAME))
		return next;
	vk::PhysicalDeviceAccelerationStructureFeaturesKHR as {};
	vk::PhysicalDeviceRayQueryFeaturesKHR              rq {};
	as.pNext = &rq;
	vk::PhysicalDeviceFeatures2 f {};
	f.pNext = &as;
	// (17/12) Por el despachador dinamico, como anti-lag.cpp: el simbolo estatico no existe al enlazar (lld-link).
	VULKAN_HPP_DEFAULT_DISPATCHER.vkGetPhysicalDeviceFeatures2(static_cast<VkPhysicalDevice>(fisico), reinterpret_cast<VkPhysicalDeviceFeatures2*>(&f));
	if (!as.accelerationStructure || !rq.rayQuery) {
		g_motivo = !as.accelerationStructure ? "sin feature accelerationStructure" : "sin feature rayQuery";
		return next;
	}
	// (Estaticas: tienen que vivir hasta vkCreateDevice.)
	static vk::PhysicalDeviceAccelerationStructureFeaturesKHR s_as {};
	static vk::PhysicalDeviceRayQueryFeaturesKHR              s_rq {};
	s_as                       = vk::PhysicalDeviceAccelerationStructureFeaturesKHR {};
	s_rq                       = vk::PhysicalDeviceRayQueryFeaturesKHR {};
	s_as.accelerationStructure = VK_TRUE;
	s_rq.rayQuery              = VK_TRUE;
	s_rq.pNext                 = next;
	s_as.pNext                 = &s_rq;
	g_soportado                = true;
	return &s_as;
}

void Informar(bool creado) {
	if (!Pedido()) return; // apagado: ni una linea, todo como antes
	g_activo = g_soportado && creado;
	if (g_activo) g_motivo = "VK_KHR_acceleration_structure + VK_KHR_ray_query encendidas";
	std::printf("[rt] soporte=%s (%s); efectos encendidos: ninguno (fase 1); VRAM BVH=0 MiB\n", g_activo ? "si" : "no", g_motivo);
	std::fflush(stdout);
}

bool Activo() { return g_activo; }
} // namespace RtDispositivo
