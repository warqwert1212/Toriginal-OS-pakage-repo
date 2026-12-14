#!/usr/bin/env python3
"""Rebuild index.txt from pkgs/*.trp. Run it from the repo root after adding or changing a package."""
import hashlib, pathlib, re
lines = []
for p in sorted(pathlib.Path("pkgs").glob("*.trp")):
    name = p.stem
    if not re.fullmatch(r"[a-z0-9_-]{1,47}", name):
        print("skipped (use a-z 0-9 - _ only):", p)
        continue
    lines.append(f"{name} {hashlib.sha256(p.read_bytes()).hexdigest()} pkgs/{p.name}\n")
pathlib.Path("index.txt").write_text("".join(lines))
print(len(lines), "package(s) listed")
