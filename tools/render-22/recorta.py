#!/usr/bin/env python3
"""recorta.py <memoryAddressSpace.inc> <salida.inc>: las funciones de GuestBackingStore que usa copia-unica-test.cpp, tal
cual estan en el emulador (asi la prueba no se queda con una copia vieja)."""
import sys
s = open(sys.argv[1], encoding="utf-8").read()
s = s[s.index("class GuestBackingStore {"):]
def trozo(ini, cierre="}"):
    i = s.index(ini); assert s.count(ini) == 1, ini
    j = s.index("{", i); n = 0; k = j
    while True:
        n += {"{": 1, "}": -1}.get(s[k], 0); k += 1
        if n == 0: break
    while cierre == "};" and s[k - 1] != ";": k += 1
    return s[i:k] + "\n"
def linea(ini):
    i = s.index(ini); return s[i:s.index("\n", i)] + "\n"
o = [trozo("struct MapEntry {", "};"), trozo("std::map<uint64_t, uint32_t>::iterator CoverageSplit("),
     trozo("void AddCoverage("), trozo("bool MapsEmplace("), trozo("void MapsErase("),
     linea("static constexpr uint64_t RegionEpochBits"), linea("static constexpr uint64_t RegionEpochCount"),
     trozo("std::unique_ptr<std::atomic<uint64_t>[]> m_region_epochs = [] {", "};").rstrip() + "\n",
     trozo("void TouchRegions("), trozo("[[nodiscard]] uint64_t RegionEpoch("), trozo("bool CoverageUnique("),
     linea("struct HostReadTranslation {"), trozo("HostReadTranslation& HostReadTranslationOf("),
     trozo("bool FindContainingUnlocked("), trozo("bool IsUniqueRangeAcrossMappings("), trozo("bool IsUniqueRange(")]
open(sys.argv[2], "w", encoding="utf-8").write("\n".join(o))
