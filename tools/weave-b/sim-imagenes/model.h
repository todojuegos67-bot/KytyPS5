// Modelo minimo de los tipos de TextureCache que leen FindImage (base) y FindImageNoCreate/MatchExistingImage (2b).
#pragma once
#include <array>
#include <atomic>
#include <compare>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <vector>
#define EXIT(...) do { std::fprintf(stderr, __VA_ARGS__); std::abort(); } while (0)
namespace vk { enum class Format : uint32_t { eUndefined, eS8Uint, eR8Uint, eR8Unorm, eRGBA8, eRG16, eR32 }; }
enum class BindingType : uint8_t { Texture, StorageImage, RenderTarget, VideoOut };
enum class ImageMetadataKind : uint8_t { None, Dcc, Cmask, Htile };
enum class VideoOutCompression : uint8_t { Uncompressed, Compressed };
struct ImageSubresources { uint32_t levels = 1, layers = 1; auto operator<=>(const ImageSubresources&) const = default; };
struct Range { uint64_t address = 0, size = 0; bool Empty() const { return size == 0; } bool operator==(const Range&) const = default; };
struct ImageInfo {
	Range data; vk::Format pixel_format = vk::Format::eRGBA8; ImageSubresources resources;
	struct { ImageMetadataKind kind = ImageMetadataKind::None; VideoOutCompression compression {}; Range range; } metadata;
	struct { uint32_t width = 1, height = 1, depth = 1; } extent;
	uint32_t tag = 0; // lo que SameBacking compara ademas del rango (modelo: formato de tiling)
};
struct ViewInfo { vk::Format format = vk::Format::eRGBA8; uint32_t base_level = 0, base_layer = 0; };
struct ImageDesc { BindingType type = BindingType::Texture; ImageInfo info; ViewInfo view_info; };
struct ImageId {
	uint32_t index = 0, gen = 0;
	explicit operator bool() const { return gen != 0; }
	bool operator==(const ImageId&) const = default;
};
struct Image {
	ImageInfo info; ImageId depth_id; bool registered = true, alias_owner = false, gpu_modified = false, buf_mod = false;
	uint8_t offload_state = 0; uint64_t tick_accessed_last = 0;
	bool IsGpuModified() const { return gpu_modified; }
	void MarkBufferModified() { buf_mod = true; }
};
struct Slots {
	std::vector<Image> v; std::vector<uint32_t> gens;
	Image& operator[](ImageId id) { return v[id.index]; }
	const Image& operator[](ImageId id) const { return v[id.index]; }
	const Image* try_get(ImageId id) const { return id.index < v.size() && gens[id.index] == id.gen ? &v[id.index] : nullptr; }
};
struct ImageIds {
	std::vector<ImageId> ids;
	auto begin() const { return ids.begin(); } auto end() const { return ids.end(); }
};
inline bool g_alias_age = true;
inline bool AliasAgeByFrames() { return g_alias_age; }
namespace Common::FrameSkips { inline bool Enabled() { return false; } inline std::atomic<uint64_t> g_flip {0}; }
struct OverlapResult { ImageId image; int32_t mip = -1, layer = -1; };
