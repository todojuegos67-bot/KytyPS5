#!/usr/bin/env python3
# (primer-arranque) The Spanish texts the launcher shows about the game folder and the shader preparation, as the code
# passes them to I18n::T / Tr (literals, kept as written): a C++ list for prueba-i18n.cpp, which checks each one has its
# row in ds-i18n.cpp (else a player of another language reads Spanish).
#   claves-i18n.py <out.inc> <file>...
import re, sys

CALL = re.compile(r'\b(?:I18n::T|Tr)\(\s*((?:"(?:[^"\\]|\\.)*"\s*)+)\)')

def main():
    out, files = sys.argv[1], sys.argv[2:]
    keys = []
    for f in files:
        text = open(f, encoding="utf-8").read()
        for m in CALL.finditer(text):
            lit = m.group(1).strip()
            if lit not in keys:
                keys.append(lit)
    if not keys:
        sys.exit("claves-i18n.py: no texts found")
    with open(out, "w", encoding="utf-8") as o:
        for k in keys:
            o.write("    " + k + ",\n")

if __name__ == "__main__":
    main()
