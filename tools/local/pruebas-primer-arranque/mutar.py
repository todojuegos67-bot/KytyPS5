#!/usr/bin/env python3
# (primer-arranque) An error put in on purpose, for the battery to catch: mutar.py <file> <old> <new>, or
# mutar.py <file> --borrar-linea <text> (the line holding it removed). Fails if the text is not there exactly once.
import sys
f, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(f, encoding="utf-8").read()
if a == "--borrar-linea":
    lines = s.split("\n")
    hits = [i for i, l in enumerate(lines) if b in l]
    if len(hits) != 1:
        sys.exit(f"mutar.py: {b!r} in {len(hits)} lines of {f}")
    del lines[hits[0]]
    s = "\n".join(lines)
else:
    if s.count(a) != 1:
        sys.exit(f"mutar.py: {a!r} {s.count(a)} times in {f}")
    s = s.replace(a, b)
open(f, "w", encoding="utf-8").write(s)
