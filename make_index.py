#!/usr/bin/env python3
"""Rebuild index.txt (and each package's .data list) from the repo. Run from the repo root after any change.

  pkgs/<name>.trp      the program (version and description are read from its manifest)
  pkgs/<name>.dep      optional: names of packages it needs, separated by commas
  data/<name>/...      optional files the program needs (big files are split into parts named
                       <file>.part00, <file>.part01 ... so each download stays small)
  src/<name>.c         optional sources; run build_pkgs.py to turn them into pkgs/<name>.trp

index.txt line: name sha256 file [datasha256] v=VERSION d=Description dep=a,b sz=BYTES
A package whose .trp is missing here keeps its old index line, so nothing disappears by accident.
"""
import hashlib, pathlib, re, struct

def sha(b): return hashlib.sha256(b).hexdigest()

def manifest(blob):
    if len(blob) < 24 or struct.unpack_from("<I", blob, 0)[0] != 0x4B505254:
        return {}
    off, mlen = struct.unpack_from("<II", blob, 8)
    out = {}
    for ln in blob[off:off + mlen].decode("utf-8", "replace").splitlines():
        k, _, v = ln.partition("/:")
        out[k.strip().lower()] = v.strip()
    return out

old = {}
idx = pathlib.Path("index.txt")
if idx.exists():
    for ln in idx.read_text().splitlines():
        w = ln.split()
        if w and not w[0].startswith("#"):
            old[w[0]] = ln + "\n"

lines = {}
for p in sorted(pathlib.Path("pkgs").glob("*.trp")):
    name = p.stem
    if not re.fullmatch(r"[a-z0-9_-]{1,47}", name):
        print("skipped (use a-z 0-9 - _ only):", p)
        continue
    blob = p.read_bytes()
    m = manifest(blob)
    droot = pathlib.Path("data") / name
    files = sorted(f for f in droot.rglob("*") if f.is_file() and not f.name.startswith("LICENSE")) if droot.is_dir() else []
    data = pathlib.Path("pkgs") / (name + ".data")
    datasha = ""
    if files:
        rows = []
        for f in files:
            rel = f.relative_to(droot).as_posix()
            dest = re.sub(r"\.part\d+$", "", rel)
            rows.append(f"{sha(f.read_bytes())} {f.as_posix()} /pkgs/data/{name}/{dest}\n")
        data.write_text("".join(rows))
        datasha = " " + sha(data.read_bytes())
    elif data.exists():
        data.unlink()
    ver = re.sub(r"[^0-9A-Za-z.\-]", "", m.get("version", "")) or "1.0"
    desc = re.sub(r"[^0-9A-Za-z.,\-]+", "_", m.get("description", "").strip()).strip("_")[:70]
    dep = pathlib.Path("pkgs") / (name + ".dep")
    deps = ",".join(w for w in re.split(r"[\s,]+", dep.read_text().strip()) if re.fullmatch(r"[a-z0-9_-]{1,47}", w)) if dep.exists() else ""
    line = f"{name} {sha(blob)} pkgs/{p.name}{datasha} v={ver}"
    if desc: line += f" d={desc}"
    if deps: line += f" dep={deps}"
    line += f" sz={len(blob)}\n"
    lines[name] = line

kept = [n for n in old if n not in lines]
for n in kept:
    print("kept the old line (no pkgs/%s.trp here):" % n, n)
    lines[n] = old[n]
idx.write_text("".join(lines[n] for n in sorted(lines)))
print(len(lines), "package(s) listed")
