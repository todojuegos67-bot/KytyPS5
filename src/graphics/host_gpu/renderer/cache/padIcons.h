#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_PADICONS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_PADICONS_H_

// (iconos-xbox) The game's own button icons (Wolverine, PPSA03671) as Xbox ones when the player uses an Xbox or
// compatible pad (Tipo de mando, KYTY_WOLV_PAD_TYPE / PortHooks::g_pad_xbox). The game draws its prompts with Coherent
// Gameface (<img src='coui://%s' class='%s'/>, eboot 0x19fb7b0; the icon record comes from the data-driven table
// lookup 0x19fad30, its path at record+0x10 and its class at record+0x30): the icons are textures of the game's
// packed archives, with no Xbox set in the game. The emulator recognises those textures by the hash of their guest
// bytes when they are uploaded (the table: built in + "iconos-xbox.txt" beside the exe) and writes, over the host
// image, an Xbox icon drawn here (original drawings: nothing from Microsoft or from the game). The guest memory is
// never changed: going back to PlayStation re-uploads the game's own bytes.
//
// KYTY_WOLV_XBOX_ICONS=0 turns it off. KYTY_WOLV_ICON_DUMP=1 writes every small texture uploaded (hash, size,
// format, linear host bytes) to _ShaderDump/iconos, to fill the table.

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.hpp>

namespace Kyty::Graphics::PadIcons {

// One icon of a texture: the whole texture (w == 0) or one rectangle of an atlas, in mip-0 texels.
struct Entry {
	uint32_t    x = 0, y = 0, w = 0, h = 0;
	std::string name; // a b x y lb rb lt rt ls rs l r dpad dup ddown dleft dright menu view slash pad (the pad picture)
};

[[nodiscard]] bool Enabled();
[[nodiscard]] bool DumpEnabled();
// 1 when the Xbox icons must show now (forced Xbox, or Automatic with a non-PlayStation pad in use).
[[nodiscard]] bool WantXbox();
// (kbm) The set to show now: 0 the game's own, 1 Xbox, >= 2 keyboard / mouse (2 + 4 * key-map revision, so a rebind
// redraws the keys). Keyboard when Tipo de mando = Teclado, or Automatic while the keyboard / mouse is the device in use.
[[nodiscard]] int WantSet();
// The icons of the texture with this hash of its guest bytes; null when it is not a button icon.
[[nodiscard]] const std::vector<Entry>* Lookup(uint64_t hash);
// True when the table holds a big picture (the pad of Opciones -> Controles): textures up to 2048 are then hashed too.
[[nodiscard]] bool HasLarge();
// '[iconos-xbox] sustituido <names>' once per texture.
void LogReplaced(uint64_t hash, const std::vector<Entry>& entries);
// True when a texture of this size over 1024 must be hashed (the pad picture's size; any with a pad line in the txt).
[[nodiscard]] bool LargeSize(uint32_t w, uint32_t h);
[[nodiscard]] bool IsPad(const std::vector<Entry>& entries);
// The pad picture of Opciones -> Controles by its exact size + RGBA8 format (ps5_controller.texture, 1477x831: the
// only texture of that size in the game, iconos/index.txt), whatever its hash: its table entry and that entry's hash.
[[nodiscard]] const std::vector<Entry>* PadBySize(uint32_t w, uint32_t h, vk::Format format, uint64_t* hash);
// Formats the replacement can be written in.
[[nodiscard]] bool FormatSupported(vk::Format format);
// Writes one mip level (w x h texels, rows of row_texels texels) of the replacement in `format` at dst.
// `scale` = mip-0 width / w, so the atlas rectangles keep their place on every level.
// `set` as WantSet (1 Xbox, >= 2 keyboard / mouse keys of the current map).
void Render(const std::vector<Entry>& entries, vk::Format format, uint32_t w, uint32_t h, uint32_t row_texels,
            uint32_t scale_x, uint32_t scale_y, uint8_t* dst, int set = 1);
// Bytes of one level for Render.
[[nodiscard]] uint64_t LevelBytes(vk::Format format, uint32_t w, uint32_t h, uint32_t row_texels);
// Dump (KYTY_WOLV_ICON_DUMP): true the first time a hash is seen.
[[nodiscard]] bool DumpFirstSeen(uint64_t hash);
void               DumpWrite(uint64_t hash, uint32_t w, uint32_t h, uint32_t levels, uint32_t layers,
                             vk::Format format, uint32_t guest_format, uint32_t tile, const uint8_t* host,
                             uint64_t host_bytes, uint32_t row_texels);

} // namespace Kyty::Graphics::PadIcons

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_CACHE_PADICONS_H_
