#!/bin/bash
# wolv-weave-b (2b): FindImageNoCreate frente al FindImage de la BASE, con el texto real de los dos (extraido de
# textureCache.cpp actual y de su version en origin/wolv-weave). Propiedad: si el worker da una imagen, FindImage de la
# base da la misma sin crear/liberar/solapar/escribir; si FindImage de la base la da sin nada de eso y no es un caso que el
# worker rechaza por diseno, el worker tambien. Mas 8 workers buscando bajo m_lock mientras el hilo GPU crea/borra/reusa
# huecos y el juego escribe y libera memoria (TSAN=1). Uso: run.sh [casos]; BUGX=1..4 errores metidos.
set -eu
W=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); S=$(dirname "$(readlink -f "$0")"); D=$(mktemp -d /tmp/sim-img.XXXX)
T=$W/src/graphics/host_gpu/renderer/cache/textureCache.cpp
git -C $W show origin/wolv-weave:src/graphics/host_gpu/renderer/cache/textureCache.cpp > $D/base.cpp
base=$(awk '/^ImageId TextureCache::FindImage\(ImageDesc& desc, bool exact_format\) \{/{p=1} p&&/MaterializeColorClear\(result, desc, metadata_base_layer\);/{exit} p' $D/base.cpp | sed '1d')
cur=$(awk '/^ImageId TextureCache::FindImage\(ImageDesc& desc, bool exact_format\) \{/{p=1} p&&/MaterializeColorClear\(result, desc, metadata_base_layer\);/{exit} p' $T | sed '1d')
match=$(awk '/^ImageId TextureCache::MatchExistingImage\(/{p=1} p{print} p&&/^\}$/{exit}' $T | sed '1d;$d')
nocreate=$(awk '/^ImageId TextureCache::FindImageNoCreate\(/{p=1} p{print} p&&/^\}$/{exit}' $T | sed '1d;$d')
case "${BUGX:-0}" in
 1) nocreate=$(printf '%s\n' "$nocreate" | sed 's/if (resolved.offload_state != 0) {/if (false) {/; s/resolved.info.resources < desc.info.resources/false/') ;;  # no mira recursos
 2) nocreate=$(printf '%s\n' "$nocreate" | sed 's/if (alias_refresh \&\& AliasAgeByFrames() \&\& /if (false \&\& /') ;;                                    # no mira alias viejo
 3) match=$(printf '%s\n' "$match" | sed 's/if (image.depth_id) {/if (false) {/') ;;                                              # asociacion de stencil como color
 5) cur=$(printf '%s\n' "$cur" | sed 's/result = MatchExistingImage(desc, exact_format, candidates);/result = MatchExistingImage(desc, !exact_format, candidates);/') ;;  # refactor roto (apagado distinto)
 4) nocreate=$(printf '%s\n' "$nocreate" | sed 's/std::scoped_lock lock {m_lock};//') ;;                                         # sin m_lock (TSan)
esac
[ -n "$cur" ] && [ -n "$base" ] && [ -n "$match" ] && [ -n "$nocreate" ] || { echo "no se pudo extraer el codigo real"; exit 1; }
{
cat $S/model.h
cat <<C
struct Cache {
	std::mutex m_lock; Slots m_slot_images; uint64_t tick = 1; int mutated = 0; int32_t got_mip = -1, got_layer = -1;
	struct { bool Current() const { return true; } uint64_t CurrentTick() const { return 7; } } m_scheduler;
	struct { bool HasGpuDirtyBytes(uint64_t, uint64_t) const { return false; } } m_buffer_cache;
	enum class WeaveImageMiss : uint8_t { None, Null, Absent, StaleAlias, Format, Resources, Metadata, VideoOut, Offload };
	static bool StencilReadFormat(vk::Format format) noexcept {
		return format == vk::Format::eS8Uint || format == vk::Format::eR8Uint || format == vk::Format::eR8Unorm;
	}
	bool SameBacking(const ImageInfo& a, const ImageInfo& b, bool exact) const {
		return a.data == b.data && a.tag == b.tag && (!exact || a.pixel_format == b.pixel_format);
	}
	ImageIds FindImagesInRegion(uint64_t address, uint64_t size, bool) const {
		ImageIds out;
		for (uint32_t i = 0; i < m_slot_images.v.size(); ++i)
			if (m_slot_images.gens[i] != 0 && m_slot_images.v[i].registered) {
				const auto& d = m_slot_images.v[i].info.data;
				if (d.address < address + size && address < d.address + d.size) out.ids.push_back({i, m_slot_images.gens[i]});
			}
		return out;
	}
	ImageId GetNullImage(const ImageDesc&) { ++mutated; return {}; }
	void FreeImage(ImageId) { ++mutated; }
	ImageId InsertImage(const ImageInfo&) { ++mutated; return {0, 1}; } // hueco 0: reservado
	OverlapResult ResolveOverlap(const ImageInfo&, BindingType, ImageId c, ImageId) {
		const auto& o = m_slot_images[c];
		if (o.info.data.address % 3 == 0) { ++mutated; return {c, 0, 0}; } // amplia/copia: escribe
		return {};
	}
	void TouchImage(Image&) {}
	void ValidateImageDesc(const ImageDesc&) {}
	ImageId Base(ImageDesc& desc, bool exact_format) {
		auto& command = m_scheduler; (void)command;
		const auto metadata_base_layer = desc.view_info.base_layer; (void)metadata_base_layer;
		if (desc.info.data.Empty()) { return GetNullImage(desc); }
$(printf '%s\n' "$base" | sed -n '/^\tImageId result {};/,$p' | sed 's/std::scoped_lock lock {m_lock};//' | sed 's/^\t\tTouchImage(image);$/\t\tTouchImage(image); got_mip = view_mip; got_layer = view_layer;/')
		const bool writes = desc.info.metadata.kind == ImageMetadataKind::Dcc || desc.info.metadata.kind == ImageMetadataKind::Cmask ||
		                    desc.type == BindingType::VideoOut; // MaterializeColorClear / comprobacion de video-out
		if (writes) ++mutated;
		return result;
	}
	// FindImage ACTUAL (con el emparejamiento sacado a MatchExistingImage): debe ser identico a la base.
	ImageId Cur(ImageDesc& desc, bool exact_format) {
		auto& command = m_scheduler; (void)command;
		const auto metadata_base_layer = desc.view_info.base_layer; (void)metadata_base_layer;
		if (desc.info.data.Empty()) { return GetNullImage(desc); }
$(printf '%s\n' "$cur" | sed -n '/^\tImageId result {};/,$p' | sed 's/std::scoped_lock lock {m_lock};//' | sed 's/^\t\tTouchImage(image);$/\t\tTouchImage(image); got_mip = view_mip; got_layer = view_layer;/')
		if (desc.info.metadata.kind == ImageMetadataKind::Dcc || desc.info.metadata.kind == ImageMetadataKind::Cmask ||
		    desc.type == BindingType::VideoOut) ++mutated;
		return result;
	}
	ImageId MatchExistingImage(const ImageDesc& desc, bool exact_format, const ImageIds& candidates) const {
$match
	}
	ImageId FindImageNoCreate(const ImageDesc& desc, bool exact_format, WeaveImageMiss& miss) {
$nocreate
	}
};
C
cat $S/sim.cpp
} > $D/sim.cpp
F="-std=c++20 -O2 -w -pthread"; [ "${TSAN:-0}" = 1 ] && F="$F -fsanitize=thread -g -O1"
g++ $F $D/sim.cpp -o $D/sim && $D/sim ${1:-2000000}
