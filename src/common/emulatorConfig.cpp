#include "common/emulatorConfig.h"

#include "common/assert.h"
#include "local/ajuste-vivo.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace Config {

static std::unique_ptr<ConfigOptions> g_config;

void Initialize() {
	EXIT_IF(g_config != nullptr);

	g_config = std::make_unique<ConfigOptions>();
}

void Shutdown() {
	g_config.reset();
}

void Load(const ConfigOptions& cfg) {
	EXIT_IF(g_config == nullptr);
	EXIT_IF(cfg.user_name.empty() || cfg.user_name.size() > MAX_USER_NAME_LENGTH);
	EXIT_IF(!IsConfiguredUserIdValid(cfg.user_id));

	*g_config = cfg;
}

uint32_t GetScreenWidth() {
	return g_config->screen_width;
}

uint32_t GetScreenHeight() {
	return g_config->screen_height;
}

const std::string& GetUserName() {
	return g_config->user_name;
}

int32_t GetUserId() {
	return g_config->user_id;
}

// (menu-22) El menu cambia el modo de presentacion y los vblanks con el juego en marcha (KYTY_VIVO_PRESENTAR,
// KYTY_VIVO_VBLANK: solo los pone el, AjusteVivo::Publicar; sin ellos, los de la linea de ordenes).
PresentMode GetPresentMode() {
	static AjusteVivo::Cache<int> modo;
	const int vivo = AjusteVivo::Leer(modo, [] {
		const char* v = AjusteVivo::Generacion() == 1 ? nullptr : AjusteVivo::Env("KYTY_VIVO_PRESENTAR");
		if (v == nullptr) return -1;
		return static_cast<int>(std::strcmp(v, "Immediate") == 0 ? PresentMode::Immediate
		                        : std::strcmp(v, "Mailbox") == 0 ? PresentMode::Mailbox
		                                                         : PresentMode::Fifo);
	});
	if (vivo >= 0) return static_cast<PresentMode>(vivo);
	return g_config->present_mode;
}

int32_t GetGpuIndex() {
	return g_config->gpu_index;
}

bool FullscreenEnabled() {
	return g_config->fullscreen_enabled;
}

bool HdrEnabled() {
	return g_config->hdr_enabled;
}

float GetHdrMaxNits() {
	return g_config->hdr_max_nits;
}

float GetHdrMaxFullFrameNits() {
	return g_config->hdr_max_full_frame_nits;
}

float GetHdrMinNits() {
	return g_config->hdr_min_nits;
}

float GetHdrSourceNits() {
	return g_config->hdr_source_nits;
}

uint32_t GetVblankFrequency() {
	static AjusteVivo::Cache<uint32_t> hz;
	const uint32_t vivo = AjusteVivo::Leer(hz, []() -> uint32_t {
		const char* v = AjusteVivo::Generacion() == 1 ? nullptr : AjusteVivo::Env("KYTY_VIVO_VBLANK");
		return v != nullptr ? static_cast<uint32_t>(std::max(std::atoi(v), 0)) : 0u;
	});
	return std::clamp(vivo != 0 ? vivo : g_config->vblank_frequency, 30u, 360u);
}

uint32_t GetConsoleLanguage() {
	return g_config->console_language;
}

bool VulkanValidationEnabled() {
	return g_config->vulkan_validation_enabled;
}

bool ShaderValidationEnabled() {
	return g_config->shader_validation_enabled;
}

ShaderOptimizationType GetShaderOptimizationType() {
	return g_config->shader_optimization_type;
}

ShaderLogDirection GetShaderLogDirection() {
	return g_config->shader_log_direction;
}

std::filesystem::path GetShaderLogFolder() {
	return g_config->shader_log_folder;
}

bool CommandBufferDumpEnabled() {
	return g_config->command_buffer_dump_enabled;
}

std::filesystem::path GetCommandBufferDumpFolder() {
	return g_config->command_buffer_dump_folder;
}

bool GraphicsDebugDumpEnabled() {
	return g_config->graphics_debug_dump_enabled;
}

// KYTY_VULKAN_SYNCVAL=1 (diagnostic): the validation layer with only its synchronization checks, errors logged, not
// fatal (a missing barrier between commands of one queue: hazards on the buffers and images the layer sees, not on
// device-address accesses).
bool SyncValidationEnabled() {
	static const bool enabled = [] {
		const char* value = std::getenv("KYTY_VULKAN_SYNCVAL");
		return value != nullptr && value[0] == '1';
	}();
	return enabled;
}

// Vulkan object names (guest ranges of buffers, shader hashes): for a graphics dump and for synchronization validation.
bool VulkanObjectNamesEnabled() {
	return g_config->graphics_debug_dump_enabled || SyncValidationEnabled();
}

OutputDirection GetPrintfDirection() {
	return g_config->printf_direction;
}

std::filesystem::path GetPrintfOutputFile() {
	return g_config->printf_output_file;
}

ProfilerDirection GetProfilerDirection() {
	return g_config->profiler_direction;
}

bool SpirvDebugPrintfEnabled() {
	return g_config->spirv_debug_printf_enabled;
}

bool GpuAssistedValidationEnabled() {
	return g_config->gpu_assisted_validation_enabled && g_config->vulkan_validation_enabled;
}

bool RenderDocEnabled() {
	return g_config->renderdoc_enabled;
}

bool ReadbackLinearImagesEnabled() {
	return g_config->readback_linear_images;
}

bool PlayGoHackEnabled() {
	return g_config->playgo_hack_enabled;
}

#if KYTY_PLATFORM == KYTY_PLATFORM_WINDOWS
bool RedZoneProtectionEnabled() {
	return g_config->red_zone_protection_enabled;
}
#endif

const Keymap& GetKeymap() {
	return g_config->keymap;
}

} // namespace Config
