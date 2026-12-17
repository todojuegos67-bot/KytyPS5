// (fork-weave-rt, fase 1) Ray tracing por hardware: extensiones del dispositivo y deteccion real del soporte.
// Solo con KYTY_HWRT=1 (apagado por defecto): sin ella no se anade ninguna extension ni estructura y el dispositivo
// se crea exactamente igual que antes.
#pragma once
#include <vector>
#include "graphics/host_gpu/vulkanCommon.h" // (17/12) despachador dinamico (VULKAN_HPP_DISPATCH_LOADER_DYNAMIC) antes de vulkan.hpp

namespace RtDispositivo {
// KYTY_HWRT=1 (leido una vez).
[[nodiscard]] bool Pedido();
// Al crear el dispositivo (solo si Pedido): las extensiones si la grafica las tiene todas.
void  AnadirExtensiones(const std::vector<vk::ExtensionProperties>& disponibles, std::vector<const char*>& extensiones);
// Encadena las features (accelerationStructure + rayQuery) delante de `next` si la grafica las tiene.
void* EncadenarFeatures(vk::PhysicalDevice fisico, const std::vector<const char*>& extensiones, void* next);
// Tras crear el dispositivo: linea [rt] con soporte y que se enciende. `creado` = vkCreateDevice fue bien.
void  Informar(bool creado);
// Pedido, la grafica lo soporta y el dispositivo se creo con ello.
[[nodiscard]] bool Activo();
} // namespace RtDispositivo
