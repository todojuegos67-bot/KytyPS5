#!/usr/bin/env python3
# (lanzador-fx4) The launcher's own page off-line: builds arnes/arnes.cpp (src/port/ds-menu.cpp whole, ImGui's OpenGL backend
# on llvmpipe) and plays a script of input on it.
#   python3 ui.py --compilar <3rdparty> <fonts dir> [out exe]        (fonts dir: segoeui.ttf and seguisb.ttf, or free ones so named)
#   python3 ui.py <exe> <W> <H> <fps> <seconds> <script> <out.mp4 | dir/> <fonts dir> [background.rgb]
# The background: raw frames of prueba.py --secuencia=t0,dt,n,file.rgb at W x H (ARNES_FONDO_CADA=2: each one twice).
# ARNES_LISTA=1: names every letter not drawn 1:1. letras.cpp: before / after of the letters alone; letras-prueba.cpp: all of them.
import os, subprocess, sys, tempfile
AQUI = os.path.dirname(os.path.abspath(__file__)); RAIZ = os.path.dirname(os.path.dirname(AQUI))
def compilar(t, exe):
    inc = [AQUI + "/arnes", RAIZ + "/src", RAIZ + "/src/port", RAIZ + "/src/local", RAIZ + "/src/emulator/include", RAIZ + "/src/common/include"]
    inc += [t + "/" + d for d in ("fmt/include", "magic_enum/include/magic_enum", "magic_enum/include", "ffx_api/include", "Vulkan-Headers/include", "VulkanMemoryAllocator/include",
            "SPIRV-Headers/include", "SPIRV-Tools/include", "spdlog/include", "xxHash", "nlohmann_json/include", "stb", "tracy/public", "imgui", "imgui/backends", "cpuinfo/include")] + ["/usr/include/SDL2"]
    inc += [d for d in os.environ.get("ARNES_INC", "").split(":") if d] # (the build's generated headers, xbyak)
    f = ["-std=c++20", "-w", "-O1", "-DNOMINMAX", "-DVK_NULL_HANDLE=nullptr", "-DKYTY_PLATFORM_LINUX", "-DKYTY_LOCAL_VULKAN_RECORDING", '-DARNES_RAIZ="%s"' % RAIZ] + ["-I" + d for d in inc]
    with tempfile.TemporaryDirectory() as td:
        obj = []
        for src in [AQUI + "/arnes/arnes.cpp"] + [RAIZ + "/src/port/" + n for n in ("ds-i18n.cpp", "ds-settings.cpp", "ds-update.cpp")] + \
                [t + "/imgui/" + n for n in ("imgui.cpp", "imgui_draw.cpp", "imgui_widgets.cpp", "imgui_tables.cpp", "backends/imgui_impl_opengl3.cpp")] + ["stb"]:
            o = os.path.join(td, "%d.o" % len(obj)); obj.append(o)
            if src == "stb":
                src = os.path.join(td, "stb.cpp"); open(src, "w").write("#define STB_IMAGE_IMPLEMENTATION\n#include \"stb_image.h\"\n")
            subprocess.check_call(["clang++"] + f + (["-include", AQUI + "/arnes/shim.h"] if RAIZ in src else []) + ["-c", src, "-o", o])
        subprocess.check_call(["clang++", "-no-pie"] + obj + ["-Wl,--unresolved-symbols=ignore-all", "-lSDL2", "-lEGL", "-lGL", "-ldl", "-lpthread", "-o", exe])
if sys.argv[1] == "--compilar":
    compilar(sys.argv[2], sys.argv[4] if len(sys.argv) > 4 else "arnes-lanzador")
else:
    exe, W, H, fps, secs, script, out, fonts = sys.argv[1:9]
    bg = sys.argv[9:10]
    if out.endswith("/"):
        subprocess.check_call([exe, W, H, fps, secs, script, out, "settings.ini", fonts] + bg)
    else:
        fifo = out + ".rgb"
        os.mkfifo(fifo)
        try:
            e = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", W + "x" + H, "-r", fps, "-i", fifo, "-c:v", "libx264", "-crf", "16", "-preset", "medium", "-pix_fmt", "yuv420p", out])
            subprocess.check_call([exe, W, H, fps, secs, script, fifo, "settings.ini", fonts] + bg)
            e.wait()
        finally:
            os.remove(fifo)
