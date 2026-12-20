#pragma once

#include <SDL3/SDL_gpu.h>
#include <imgui.h>

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace Fx {

// GPU path for the launcher background. A color image is composited with a hand-fit matte; the fragment shader
// integrates animated 3D noise along a camera ray and stops at the synthetic foreground/background depth planes.
// This is screen-space volumetric rendering over a 2.5D portrait, not depth captured from a 3D game model.
class GpuScene {
public:
	bool Init(SDL_GPUDevice* device, SDL_Window* window, const uint8_t* rgba, int image_w, int image_h);
	bool Resize(int width, int height);
	void Render(SDL_GPUCommandBuffer* command, float time, int quality);
	SDL_GPUTexture* Texture() const { return m_color; }
	void SetImageRect(ImVec2 p0, ImVec2 p1, ImVec2 screen) { const float sw = screen.x > 0.0f ? screen.x : 1.0f, sh = screen.y > 0.0f ? screen.y : 1.0f; m_image_rect = {p0.x / sw, p0.y / sh, (p1.x - p0.x) / sw, (p1.y - p0.y) / sh}; }
	void DrawSurfaceDrops(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float time, int quality);
	void Destroy();

private:
	SDL_GPUDevice* m_device = nullptr;
	SDL_Window* m_window = nullptr;
	SDL_GPUTexture *m_scene = nullptr, *m_matte = nullptr, *m_noise = nullptr, *m_color = nullptr, *m_depth = nullptr, *m_drop = nullptr;
	SDL_GPUSampler* m_sampler = nullptr;
	SDL_GPUGraphicsPipeline* m_pipeline = nullptr;
	uint32_t m_w = 0, m_h = 0, m_image_w = 0, m_image_h = 0;
	ImVec4 m_image_rect {0, 0, 1, 1};
	float m_next_bolt = 0.0f, m_bolt_t = -100.0f, m_bolt_x = 0.7f, m_bolt_y = 0.22f, m_bolt_amp = 0.0f;
	float m_bolt_pulses[3] {0.0f, 0.0f, 0.0f};
	float m_bolt_seed = 0.0f;
	std::mt19937 m_rng {0x91E10DA5u};
	std::vector<uint32_t> m_spv_vert, m_spv_frag;
	struct SurfaceDrop { float u, v, age, life, speed, size, velocity, tailU, tailV, phase, rate; };
	std::vector<SurfaceDrop> m_surface_drops;
	std::vector<uint8_t> m_matte_cpu;
	float m_drop_time = 0.0f;

	bool LoadShaders();
	SDL_GPUTexture* Texture2D(SDL_GPUTextureFormat format, uint32_t w, uint32_t h, SDL_GPUTextureUsageFlags usage);
	SDL_GPUTexture* Upload2D(SDL_GPUTextureFormat format, uint32_t w, uint32_t h, const void* pixels, size_t bytes);
	void MakeLightning(float now);
};

} // namespace Fx
