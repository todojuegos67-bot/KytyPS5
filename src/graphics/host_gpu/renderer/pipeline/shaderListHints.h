#ifndef EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_SHADERLISTHINTS_H_
#define EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_SHADERLISTHINTS_H_

#include <atomic>
#include <cstdint>
#include <filesystem>

// Shader list hints (Wolverine port): the shipped shader list (list.bin, read before ledger.bin) without the game's code.
// A release cannot ship list.bin (it holds the guest programs), so it ships list.hints: the same ledger records with
// each source's code and back code replaced by [u64 word count][u64 XXH3-64 of the words]. At the first start on a
// player's PC, Prepare finds those programs in the player's own game files and writes list.bin; Frank's startup
// precompile (ProgramCache::StartPrecompile) then compiles everything as for a played ledger.
//
// list.hints: "KytyLedgerHints1\n", then records framed as ledger.bin's ([u32 'KLDG'][u16 3][u8 kind][u8 0][u32 size]
// [u64 XXH3 of the payload][payload]): kind 'H' = a source ([u64 0][source tail, code fields as above]), 'P' = a
// permutation, as in the ledger. list.hints.applied: the XXH3-64 of the list.hints it was made from.
//
// Where the programs are (checked against the game's files, Marvel's Wolverine PPSA03671): each shader is a small
// ELF (.shader_text, .shader_header = AGC header '1234' v0x18, .metadata, .cfg) inside DAT1 assets of the archives the
// file `toc` lists (d/N/materialgraph, section 0xBBFC8900), and inside eboot.bin. Frank's shader_hash is the XXH3-64
// of the first shader_size bytes (header +68) of .shader_text (shader.cpp ShaderMapUserData).
namespace Libs::Graphics::ShaderLedger::Hints {

// list.hints -> list.bin in `directory` (the title's _ShaderList folder), from the game folder's files, when
// list.hints exists and list.bin was not made from this very list.hints. Progress: game files read / to read.
// True when list.bin was (re)written.
bool Prepare(const std::filesystem::path& directory, const std::filesystem::path& game,
             const std::atomic<bool>& stop, std::atomic<uint32_t>& done, std::atomic<uint32_t>& total);

// KYTY_MAKE_SHADER_HINTS=1: list.hints in `directory` from its list.hints, list.bin, ledger.bin and ledger-*.bin (ledgers of
// other PCs copied there). True when written.
bool Make(const std::filesystem::path& directory);

} // namespace Libs::Graphics::ShaderLedger::Hints

#endif // EMULATOR_SRC_GRAPHICS_HOST_GPU_RENDERER_PIPELINE_SHADERLISTHINTS_H_
