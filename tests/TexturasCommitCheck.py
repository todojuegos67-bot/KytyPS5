#!/usr/bin/env python3
# (mt PROHIBIDO GRABAR, pg5, docs §25 B2) RenderExecutor::TransitaTexturasCommit (descriptors.cpp) repite LITERALMENTE la
# eleccion de los Transit de texturas de CommitBindings: el bloque de cada imagen, con UNA sola sustitucion listada
# (GetImage -> ImagenCommitMt: sin LRU con el modo activo). Si alguien cambia CommitBindings y no la copia, falla.
# Controles: una linea cambiada en la copia y una sustitucion no listada, detectados.
# uso: python3 -I tests/TexturasCommitCheck.py [src/graphics/host_gpu/renderer/pipeline/descriptors.cpp]
import sys

p = sys.argv[1] if len(sys.argv) > 1 else 'src/graphics/host_gpu/renderer/pipeline/descriptors.cpp'
s = open(p).read()
A = "		for (uint32_t i = 0; i < program.info.images.size(); i++) {\n"
SUST = [("ImagenCommitMt(m_context.GetTextureCache(), descriptors.images[i].image_id)",
         "m_context.GetTextureCache().GetImage(descriptors.images[i].image_id)")]


def bloque(texto, desde, fin):
    i = texto.index(A, texto.index(desde))
    return texto[i:texto.index(fin, i)]


def compara(texto):
    orig = bloque(texto, "void RenderExecutor::CommitBindings(", "			binding.layout = image.backing.state.layout;\n")
    copia = bloque(texto, "void RenderExecutor::TransitaTexturasCommit(", "			if (apunta) binding.layout = image.backing.state.layout;\n")
    for a, b in SUST:
        copia = copia.replace(a, b, 1)
    return orig == copia, orig.count("image.Transit(")


ok, n = compara(s)
print(f"copia == CommitBindings (Transit: {n}): {ok}")
c1, _ = compara(s.replace("vk::ImageLayout::eShaderReadOnlyOptimal,\n				              vk::AccessFlagBits2::eShaderRead, range, vk_buffer);\n			}\n			if (apunta)",
                          "vk::ImageLayout::eGeneral,\n				              vk::AccessFlagBits2::eShaderRead, range, vk_buffer);\n			}\n			if (apunta)", 1))
c2, _ = compara(s.replace("ImagenCommitMt(m_context.GetTextureCache(), descriptors.images[i].image_id)",
                          "m_context.GetTextureCache().TryGetImage(descriptors.images[i].image_id)", 1))
print("control linea cambiada en la copia:", "detectado" if not c1 else "NO detectado")
print("control sustitucion no listada:", "detectado" if not c2 else "NO detectado")
bien = ok and n == 5 and not c1 and not c2
print("OK" if bien else "FALLO")
sys.exit(0 if bien else 1)
