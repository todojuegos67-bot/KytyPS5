#pragma once
// (fmt-amd, 30/11) Diagnostico de la cabeza negra en AMD. Todo apagado por defecto; con las variables apagadas solo
// cuesta leer un bool estatico.
//
// KYTY_FMT_AMD=1: una linea "[fmt-amd]" por formato y uso, para cada imagen creada como render target, depth o storage
// (formato vk, usos pedidos, caracteristicas reales de la GPU con tiling optimo, tamano, direccion guest), y una por
// cada vista cuyo uso no tiene la imagen o cuyo formato no admite ese uso en esta GPU (en Vulkan eso es comportamiento
// indefinido: NVIDIA suele escribir igual, AMD puede descartar la escritura). Marca "rdna?" en los formatos que, segun
// las tablas de gpuinfo.org de RADV / AMDVLK (RDNA2/3), AMD no admite como color attachment o storage, y que puede que
// NVIDIA si. Tabla orientativa: lo que vale es la columna de caracteristicas reales, en el log de una GPU AMD.
//
// KYTY_FMT_AMD_SIM=1: en cualquier GPU, la traduccion de shaders que solo usan las AMD (vulkanWindow.cpp): slots de
// tabla cargados en el uso, min/max float nativos (NMin/NMax), saturate NaN->0, sin mitades cooperativas. La cabeza se
// compone y se comprime a BC3/BC7 con los CS de modo tabla 55d35da67c9a387a / b59223a986bb112e (textureCache.cpp,
// BlockTexelRefusal): si con esto la cabeza sale negra en NVIDIA, la causa es una de esas traducciones. Cambia el
// SPIR-V de esas pipelines: se compilan al primer uso (solo diagnostico, puede dar tirones).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <tuple>

#include <vulkan/vulkan.hpp>

namespace FmtAmd {

inline bool EnvOn(const char* name) {
	const char* value = std::getenv(name);
	return value != nullptr && value[0] == '1';
}

inline bool On() {
	static const bool on = EnvOn("KYTY_FMT_AMD");
	return on;
}

// Usos que RDNA2/3 (RADV / AMDVLK, gpuinfo.org) no da con tiling optimo: 1 color attachment, 2 blend, 4 storage.
inline uint32_t RdnaMissing(vk::Format format) {
	switch (format) {
		case vk::Format::eE5B9G9R9UfloatPack32: return 1u | 2u | 4u;
		case vk::Format::eA2B10G10R10SnormPack32:
		case vk::Format::eA2R10G10B10SnormPack32: return 1u | 2u | 4u;
		case vk::Format::eR8G8B8A8Srgb:
		case vk::Format::eB8G8R8A8Srgb:
		case vk::Format::eR5G6B5UnormPack16:
		case vk::Format::eB5G6R5UnormPack16:
		case vk::Format::eA1R5G5B5UnormPack16:
		case vk::Format::eR4G4B4A4UnormPack16:
		case vk::Format::eB4G4R4A4UnormPack16: return 4u;
		case vk::Format::eR32G32B32Sfloat:
		case vk::Format::eR32G32B32Uint:
		case vk::Format::eR32G32B32Sint: return 1u | 2u | 4u;
		default: return 0u;
	}
}

inline const char* MissingText(uint32_t mask) {
	switch (mask & 7u) {
		case 0: return "";
		case 4: return " rdna?=sin-storage";
		case 7: return " rdna?=sin-color/blend/storage";
		default: return " rdna?=parcial";
	}
}

inline bool FirstTime(uint32_t kind, uint32_t a, uint32_t b, uint32_t c) {
	static std::mutex                                             lock;
	static std::set<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>> seen;
	std::lock_guard guard(lock);
	return seen.emplace(kind, a, b, c).second;
}

inline void NoteImage(const vk::FormatProperties& properties, vk::Format format, vk::ImageUsageFlags usage,
                      vk::Extent3D extent, uint32_t levels, uint64_t guest_address, uint32_t guest_format) {
	using U = vk::ImageUsageFlagBits;
	const auto interesting = U::eColorAttachment | U::eDepthStencilAttachment | U::eStorage;
	if (!(usage & interesting)) return;
	const auto usage_bits = static_cast<uint32_t>(static_cast<vk::ImageUsageFlags::MaskType>(usage));
	if (!FirstTime(0, static_cast<uint32_t>(format), usage_bits, 0)) return;
	using F            = vk::FormatFeatureFlagBits;
	const auto feat    = properties.optimalTilingFeatures;
	const bool color   = static_cast<bool>(feat & F::eColorAttachment);
	const bool blend   = static_cast<bool>(feat & F::eColorAttachmentBlend);
	const bool storage = static_cast<bool>(feat & F::eStorageImage);
	std::printf("[fmt-amd] imagen vk=%d (%s) guest=%u uso=0x%x caract=0x%x color=%d blend=%d storage=%d %ux%ux%u mips=%u "
	            "addr=0x%llx%s\n",
	            static_cast<int>(format), vk::to_string(format).c_str(), guest_format, usage_bits,
	            static_cast<uint32_t>(static_cast<vk::FormatFeatureFlags::MaskType>(feat)), color ? 1 : 0, blend ? 1 : 0,
	            storage ? 1 : 0, extent.width, extent.height, extent.depth, levels,
	            static_cast<unsigned long long>(guest_address), MissingText(RdnaMissing(format)));
	std::fflush(stdout);
}

// Una vista pedida con un uso (color attachment / storage) que la imagen no tiene, o cuyo formato no lo admite aqui.
inline void NoteView(const vk::FormatProperties& view_properties, vk::Format image_format, vk::Format view_format,
                     vk::ImageUsageFlags requested, vk::ImageUsageFlags image_usage) {
	using U = vk::ImageUsageFlagBits;
	using F = vk::FormatFeatureFlagBits;
	const auto want      = requested & (U::eColorAttachment | U::eStorage);
	const auto lacking   = want & ~image_usage;
	const auto feat      = view_properties.optimalTilingFeatures;
	const bool no_store  = static_cast<bool>(want & U::eStorage) && !(feat & F::eStorageImage);
	const bool no_color  = static_cast<bool>(want & U::eColorAttachment) && !(feat & F::eColorAttachment);
	const uint32_t missing = RdnaMissing(view_format);
	const bool rdna = (static_cast<bool>(want & U::eStorage) && (missing & 4u)) ||
	                  (static_cast<bool>(want & U::eColorAttachment) && (missing & 1u));
	if (!lacking && !no_store && !no_color && !rdna) return;
	const auto want_bits = static_cast<uint32_t>(static_cast<vk::ImageUsageFlags::MaskType>(want));
	if (!FirstTime(1, static_cast<uint32_t>(image_format), static_cast<uint32_t>(view_format), want_bits)) return;
	std::printf("[fmt-amd] VISTA imagen vk=%d (%s) vista vk=%d (%s) uso pedido=0x%x falta en la imagen=0x%x "
	            "formato sin storage=%d sin color=%d%s (uso no valido en Vulkan: AMD puede descartar la escritura)\n",
	            static_cast<int>(image_format), vk::to_string(image_format).c_str(), static_cast<int>(view_format),
	            vk::to_string(view_format).c_str(), want_bits,
	            static_cast<uint32_t>(static_cast<vk::ImageUsageFlags::MaskType>(lacking)), no_store ? 1 : 0,
	            no_color ? 1 : 0, MissingText(missing));
	std::fflush(stdout);
}

} // namespace FmtAmd
