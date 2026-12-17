#!/usr/bin/env python3
"""Build every src/<name>.c (with src/<name>.manifest) into pkgs/<name>.trp using the OS packer.
Usage: python3 build_pkgs.py [path/to/freeNT/tools/trp/trpc.py]   then: python3 make_index.py"""
import pathlib, subprocess, sys

here = pathlib.Path(__file__).resolve().parent
trpc = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else here.parent / "freeNT" / "tools" / "trp" / "trpc.py"
(here / "pkgs").mkdir(exist_ok=True)
for c in sorted((here / "src").glob("*.c")):
    man = c.with_suffix(".manifest")
    if not man.exists():
        continue
    subprocess.run([sys.executable, str(trpc), "build", str(c), "-m", str(man), "-o", str(here / "pkgs" / (c.stem + ".trp")), "-w", "/tmp/trp_pkg_work"], check=True)
