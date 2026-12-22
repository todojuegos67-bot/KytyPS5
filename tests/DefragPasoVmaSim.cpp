// Traído de todojuegos67-bot/kytyps5 (GPL-2). (mem-22) La pasada por pasos de BufferCache::Defragment con VMA REAL sobre
// lavapipe (local/defrag-gate.h, KYTY_COMPACTA_PASO): los mismos pasos que alli (una copia de su logica, no el fichero),
// con altas y bajas de buferes entre medias, la GPU tres fotogramas por detras, el hilo que suelta retenido, pasadas
// cerradas a medias y buferes nuevos borrados antes de acabar. Cada bufer lleva su marca en la memoria (visible por la CPU):
//  - ninguna marca se pierde ni se pisa, ninguna asignacion viva se solapa con otra, y al final no queda nada.
// (El fotograma mas largo es el memcpy que aqui hace de GPU: no dice nada de Windows.)
//   T=3rdparty; g++ -O2 -std=c++20 -w -I src/local -I $T/VulkanMemoryAllocator/include -I $T/Vulkan-Headers/include \
//       tests/DefragPasoVmaSim.cpp -o /tmp/dps -lvulkan && VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json /tmp/dps 10
// Errores metidos (cada uno en su proceso; tiene que fallar o caerse): 1 no retiene lo que se suelta; 2 no copia lo movido; 3 el nuevo borrado no se avisa.
#define VMA_IMPLEMENTATION
#define VMA_STATIC_VULKAN_FUNCTIONS 1
#include <vk_mem_alloc.h>
#include "defrag-gate.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
using namespace DefragGate;
static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev;
struct Buf { VkBuffer b = nullptr; VmaAllocation a = nullptr; uint64_t size = 0, marca = 0; bool borrado = false; uint32_t muere = 0; };
struct Out { uint64_t mal = 0, movs = 0, pasadas = 0, cerradas = 0, avisados = 0, soltado = 0; double peor = 0; };
struct Mov { uint64_t de = 0, a = 0; };

static Out Corre(uint32_t seed, bool pasos, int error) {
	Out o; std::mt19937_64 r(seed);
	VmaAllocatorCreateInfo ai {}; ai.instance = inst; ai.physicalDevice = pd; ai.device = dev; ai.vulkanApiVersion = VK_API_VERSION_1_2;
	VmaAllocator A; vmaCreateAllocator(&ai, &A);
	VkBufferCreateInfo bi {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = 65536; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	VmaAllocationCreateInfo ci {}; ci.usage = VMA_MEMORY_USAGE_AUTO; ci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
	uint32_t type = 0; vmaFindMemoryTypeIndexForBufferInfo(A, &bi, &ci, &type);
	const uint64_t block = 4 * MiB; // (a escala: buferes de 1/16)
	VmaPoolCreateInfo pc {}; pc.memoryTypeIndex = type; pc.blockSize = block; VmaPool P; vmaCreatePool(A, &pc, &P);
	VmaAllocationCreateInfo pci {}; pci.pool = P; pci.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT; pci.usage = VMA_MEMORY_USAGE_AUTO;
	std::map<uint64_t, Buf> bufs; uint64_t serie = 0;
	std::vector<VmaAllocation> retenidas; bool retiene = false;
	auto suelta = [&](VkBuffer b, VmaAllocation a) {
		if (retiene && a != nullptr && error != 1) { if (b) vkDestroyBuffer(dev, b, nullptr); retenidas.push_back(a); }
		else vmaDestroyBuffer(A, b, a);
	};
	auto marca = [&](VmaAllocation a) { VmaAllocationInfo i; vmaGetAllocationInfo(A, a, &i); return static_cast<uint8_t*>(i.pMappedData); };
	auto pinta = [&](Buf& b) { auto* p = marca(b.a); std::memcpy(p, &b.marca, 8); std::memcpy(p + b.size - 8, &b.marca, 8); };
	auto bien  = [&](const Buf& b) { auto* p = marca(b.a); return !std::memcmp(p, &b.marca, 8) && !std::memcmp(p + b.size - 8, &b.marca, 8); };
	auto alta  = [&] {
		Buf b; b.size = (256 + r() % (r() % 6 == 0 ? 1 << 20 : 60000)) & ~255ull; if (b.size < 256) b.size = 256; b.marca = r() | 1;
		bi.size = b.size;
		if (vmaCreateBuffer(A, &bi, &pci, &b.b, &b.a, nullptr) != VK_SUCCESS) { o.mal++; return; }
		pinta(b); vmaSetAllocationUserData(A, b.a, reinterpret_cast<void*>(++serie)); bufs[serie] = b;
	};
	VmaDefragmentationContext ctx = nullptr; VmaDefragmentationPassMoveInfo pase {}; std::vector<Mov> movs;
	bool abierta = false; uint32_t cursor = 0; Ritmo ritmo {}; State puerta {};
	int64_t ahora = 1; uint64_t regs = 0;
	auto baja = [&](uint64_t id, uint32_t f) { auto& b = bufs[id]; if (!b.borrado) { b.borrado = true; b.muere = f + 3; } };
	auto borrados = [&](uint32_t f) { // EraseRetired
		for (auto it = bufs.begin(); it != bufs.end();) {
			if (!it->second.borrado || it->second.muere > f) { ++it; continue; }
			for (auto& m: movs) if (m.a == it->first) { if (error != 3) it->second.a = nullptr; o.avisados++; }
			suelta(it->second.b, it->second.a); it = bufs.erase(it);
		}
	};
	auto cierra = [&] {
		VmaDefragmentationStats s {}; vmaEndDefragmentation(A, ctx, &s); ctx = nullptr; o.soltado += s.bytesFreed;
		VmaStatistics st; vmaGetPoolStatistics(A, P, &st); Finished(puerta, st.blockBytes - st.allocationBytes, s.deviceMemoryBlocksFreed, s.bytesFreed);
	};
	auto libera = [&] { retiene = false; for (auto a: retenidas) vmaFreeMemory(A, a); retenidas.clear(); };
	uint32_t vivos_meta = 1200; const uint32_t N = 3000;
	for (uint32_t f = 0; f < N + 200; f++) {
		const bool fin = f >= N; // (al final no hay mas altas ni bajas y todo es calma: la pasada abierta acaba)
		borrados(f);
		if (!fin) {
			if (f % 300 == 0) vivos_meta = 500 + r() % 900;
			size_t vivos = 0; for (auto& [k, b]: bufs) vivos += !b.borrado;
			for (int i = 0; i < 40 && vivos > vivos_meta; i++, vivos--) { auto it = bufs.lower_bound(r() % (serie + 1)); if (it != bufs.end()) baja(it->first, f); }
			for (int i = 0; i < 40 && vivos < vivos_meta; i++, vivos++) alta();
			for (int i = 0; i < 4; i++) { auto it = bufs.lower_bound(r() % (serie + 1)); if (it != bufs.end()) baja(it->first, f); alta(); }
			// (Uno que esta en la pasada, movido o por mover, y el nuevo de un movimiento.)
			if (abierta && r() % 3 == 0 && !movs.empty()) { const auto& m = movs[r() % movs.size()]; if (m.a && bufs.count(m.a)) baja(m.a, f); }
		}
		const bool malo = !fin && ((f / 100) % 5 == 4 || r() % 12 == 0); // (una racha mala de 100 fotogramas de cada 500)
		ahora += malo && f % 2 ? 40'000'000 : 16'670'000; regs += malo && !(f % 2) ? 200 : 5;
		if (malo && f % 2 && ritmo.media_ns > 25'000'000) regs += 200;
		Fotograma(ritmo, ahora, regs, 0);
		const auto t0 = std::chrono::steady_clock::now();
		const auto ns = [&] { return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count(); };
		struct Mide { Out& o; const decltype(ns)& n; bool on = false; ~Mide() { if (on) o.peor = std::max(o.peor, double(n()) / 1e6); } } mide {o, ns};
		const bool a_medias = abierta && cursor < pase.moveCount;
		if (abierta && !a_medias) {
			bool queda = false; for (auto& m: movs) if (m.de && bufs.count(m.de)) queda = true;
			if (queda) continue;
			for (uint32_t i = 0; i < pase.moveCount; i++) if (movs[i].a && !bufs.count(movs[i].a)) pase.pMoves[i].operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_DESTROY;
			abierta = false; const auto res = vmaEndDefragmentationPass(A, ctx, &pase); movs.clear(); libera(); if (res != VK_INCOMPLETE) cierra();
			for (auto& [k, b]: bufs) if (!bien(b)) o.mal++;
			continue;
		}
		if (ctx == nullptr) {
			if (f % 60 || fin) continue;
			VmaStatistics st; vmaGetPoolStatistics(A, P, &st);
			if (!ShouldStart(State {}, st.blockBytes - st.allocationBytes, block)) continue;
			VmaDefragmentationInfo di {}; di.pool = P; di.flags = VMA_DEFRAGMENTATION_FLAG_ALGORITHM_FAST_BIT; di.maxBytesPerPass = PassBytes; di.maxAllocationsPerPass = PassAllocations;
			vmaBeginDefragmentation(A, &di, &ctx);
		}
		uint32_t tope = UINT32_MAX;
		if (pasos) {
			tope = Movimientos(ritmo, a_medias, false);
			if (tope == 0) {
				if (!a_medias || !Abandona(ritmo)) continue;
				for (; cursor < pase.moveCount; cursor++) pase.pMoves[cursor].operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE;
				o.cerradas++; continue;
			}
		}
		mide.on = true;
		if (!a_medias) {
			retiene = true;
			if (vmaBeginDefragmentationPass(A, ctx, &pase) != VK_INCOMPLETE) { libera(); cierra(); continue; }
			o.pasadas++; movs.assign(pase.moveCount, {}); cursor = 0; abierta = true;
		}
		uint32_t hechos = 0; uint64_t bytes = 0;
		for (; cursor < pase.moveCount; cursor++) {
			auto& m = pase.pMoves[cursor]; VmaAllocationInfo inf; vmaGetAllocationInfo(A, m.srcAllocation, &inf);
			if (pasos && PasoLleno(hechos, bytes, inf.size, ns(), tope)) break;
			const uint64_t id = reinterpret_cast<uint64_t>(inf.pUserData); auto it = bufs.find(id);
			if (it == bufs.end() || it->second.a != m.srcAllocation) { m.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE; continue; }
			if (it->second.borrado) { m.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_DESTROY; it->second.a = nullptr; movs[cursor] = {id, 0}; continue; }
			Buf n = it->second; bi.size = n.size;
			if (vmaCreateAliasingBuffer(A, m.dstTmpAllocation, &bi, &n.b) != VK_SUCCESS) { o.mal++; m.operation = VMA_DEFRAGMENTATION_MOVE_OPERATION_IGNORE; continue; }
			void *d = nullptr; vmaMapMemory(A, m.dstTmpAllocation, &d);
			if (error != 2) std::memcpy(d, marca(it->second.a), n.size);
			vmaUnmapMemory(A, m.dstTmpAllocation);
			vmaSetAllocationUserData(A, m.srcAllocation, reinterpret_cast<void*>(++serie));
			it->second.a = nullptr; it->second.borrado = true; it->second.muere = f + 3; bufs[serie] = n; movs[cursor] = {id, serie};
			hechos++; bytes += inf.size; o.movs++;
		}
	}
	if (abierta || ctx != nullptr) o.mal++; // (nunca queda una a medias)
	// Solapes: por bloque, de menor a mayor.
	std::map<std::pair<VkDeviceMemory, uint64_t>, uint64_t> sitio;
	for (auto& [k, b]: bufs) if (b.a) { VmaAllocationInfo i; vmaGetAllocationInfo(A, b.a, &i); if (!sitio.emplace(std::pair {i.deviceMemory, i.offset}, i.size).second) o.mal++; if (!bien(b)) o.mal++; }
	for (auto a = sitio.begin(), b = a; a != sitio.end(); a = b) if (++b != sitio.end() && a->first.first == b->first.first && a->first.second + a->second > b->first.second) o.mal++;
	for (auto& [k, b]: bufs) vmaDestroyBuffer(A, b.b, b.a);
	VmaStatistics st; vmaGetPoolStatistics(A, P, &st); if (st.allocationCount != 0) { o.mal++; return o; }
	vmaDestroyPool(A, P); vmaDestroyAllocator(A); return o;
}
static int Prueba(int semillas, int error) {
	VkApplicationInfo app {VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_2;
	VkInstanceCreateInfo ic {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo = &app; if (vkCreateInstance(&ic, nullptr, &inst) != VK_SUCCESS) return 2;
	uint32_t n = 1; vkEnumeratePhysicalDevices(inst, &n, &pd); if (n == 0) return 2;
	float pr = 1; VkDeviceQueueCreateInfo q {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
	VkDeviceCreateInfo dc {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &q; if (vkCreateDevice(pd, &dc, nullptr, &dev) != VK_SUCCESS) return 2;
	int fallo = 0;
	for (bool pasos: {false, true}) {
		Out s; for (int k = 0; k < semillas; k++) { const auto o = Corre(1 + k, pasos, error); s.mal += o.mal; s.movs += o.movs; s.pasadas += o.pasadas; s.cerradas += o.cerradas; s.avisados += o.avisados; s.soltado += o.soltado; s.peor = std::max(s.peor, o.peor); }
		printf("%-8s | mal %llu | %llu movimientos en %llu pasadas, %llu cerradas a medias, %llu nuevos borrados antes | %llu MiB devueltos | fotograma mas largo %.2f ms\n", pasos ? "PASOS" : "DE UNA", (unsigned long long)s.mal,
		       (unsigned long long)s.movs, (unsigned long long)s.pasadas, (unsigned long long)s.cerradas, (unsigned long long)s.avisados, (unsigned long long)(s.soltado / MiB), s.peor); fflush(stdout);
		if (s.mal != 0 || s.movs == 0 || (pasos && s.cerradas == 0) || (pasos && s.avisados == 0)) fallo = 1;
	}
	return fallo;
}
int main(int argc, char** argv) {
	const int semillas = argc > 1 ? atoi(argv[1]) : 10;
	int       ko = 0;
	for (int error = 0; error <= 3; error++) {
		printf("== error metido %d\n", error); fflush(stdout);
		const pid_t hijo = fork();
		if (hijo == 0) { if (error) (void)!freopen("/dev/null", "w", stderr); _exit(Prueba(error ? 3 : semillas, error)); }
		int estado = 0; waitpid(hijo, &estado, 0);
		const bool mal = !WIFEXITED(estado) || WEXITSTATUS(estado) != 0;
		printf("%s\n", error ? (mal ? "cazado" : "NO CAZADO") : (mal ? "FALLA" : "bien"));
		if (mal != (error != 0)) ko++;
	}
	printf("%s\n", ko ? "FALLA" : "BIEN"); return ko;
}
