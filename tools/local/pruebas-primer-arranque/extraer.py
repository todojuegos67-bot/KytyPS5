#!/usr/bin/env python3
# (primer-arranque) Copies functions of the port's real sources, as they are, into a file the battery compiles on Linux:
#   extraer.py <source> <out> <first line of a function>...
# A function is from its first line (at column 0) to the first "}" alone at column 0 after it. Fails if one is missing
# or there twice: the battery always tests the code that ships.
import sys

def main():
    src, out, heads = sys.argv[1], sys.argv[2], sys.argv[3:]
    text = open(src, encoding="utf-8").read()
    lines = text.split("\n")
    parts = []
    for head in heads:
        starts = [i for i, l in enumerate(lines) if l.startswith(head)]
        if len(starts) != 1:
            sys.exit(f"extraer.py: {head!r} in {src}: {len(starts)} times (1 expected)")
        i = starts[0]
        j = i
        if lines[i].count("{") > 0 and lines[i].count("{") == lines[i].count("}"):  # a function on one line
            parts.append(f"// ---- {src}:{i + 1} ----\n" + lines[i] + "\n")
            continue
        while j < len(lines) and lines[j] != "}":
            j += 1
        if j == len(lines):
            sys.exit(f"extraer.py: no end of {head!r}")
        parts.append(f"// ---- {src}:{i + 1} ----\n" + "\n".join(lines[i:j + 1]) + "\n")
    open(out, "w", encoding="utf-8").write("\n".join(parts))

if __name__ == "__main__":
    main()
