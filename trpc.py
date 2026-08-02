#!/usr/bin/env python3
"""
trpc — the host-side compiler for Toriginal OS .trp packages.

This is the tool referenced by name in the kernel source itself
(trploader.c's TRP_CODE_LOAD_ADDR comment: "...and the trpc host-side
compiler's -Ttext flag. All three have to agree..."). It builds .trp
files the same way the on-target `trpbuild` shell command does — same
header layout, same manifest grammar, same auto-checksum behavior — but
can also compile real C source down to the flat binary payload trpbuild
expects you to hand it pre-built.

TRP FILE LAYOUT (must match kernel/include/trploader.h exactly):

    struct trp_file_header {
        uint32_t magic;            'TRPK' = 0x4B505254, little-endian
        uint32_t version;          1
        uint32_t manifest_offset;  = sizeof(header) = 24
        uint32_t manifest_len;
        uint32_t payload_offset;   = manifest_offset + manifest_len
        uint32_t payload_len;
    }                               (24 bytes, packed, no padding)
    <manifest text, manifest_len bytes>
    <payload bytes, payload_len bytes>

Subcommands:
    trpc new <dir>              scaffold a new C-source TRP project
    trpc build <dir> [-o out]   compile + package a project into a .trp
    trpc pack <manifest> <bin> -o out.trp   wrap an existing manifest +
                                             raw binary directly, no
                                             compilation (mirrors the
                                             on-target trpbuild command
                                             1:1 for prebuilt payloads)
    trpc info <file.trp>        dump header + manifest, verify checksum
    trpc verify <file.trp>      checksum/manifest validity check only
                                 (exit code reflects pass/fail)
"""

import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys

TRP_MAGIC = 0x4B505254  # 'TRPK', little-endian per trploader.h
TRP_VERSION = 1
TRP_HEADER_FMT = "<6I"
TRP_HEADER_SIZE = struct.calcsize(TRP_HEADER_FMT)  # 24 bytes
TRP_CODE_LOAD_ADDR = 0x500000
TRP_CODE_MAX_SIZE = 0x100000  # 1 MiB, see trploader.c TRP_CODE_MAX_SIZE

HERE = os.path.dirname(os.path.abspath(__file__))
TRPLIBC_DIR = os.path.join(HERE, "trplibc")

CROSS_CC = os.environ.get("TRPC_CC", "x86_64-linux-gnu-gcc")
CROSS_AS = os.environ.get("TRPC_AS", "x86_64-linux-gnu-as")
CROSS_LD = os.environ.get("TRPC_LD", "x86_64-linux-gnu-ld")
CROSS_OBJCOPY = os.environ.get("TRPC_OBJCOPY", "x86_64-linux-gnu-objcopy")

# Same spirit as the kernel Makefile's freestanding flags — no libc, no
# red zone (we could be interrupted asynchronously), no SSE (no FPU
# state save/restore guarantee), position-dependent since we're linked
# to a fixed absolute address, not relocated at load time.
CFLAGS = [
    "-ffreestanding", "-fno-pic", "-fno-pie", "-nostdlib", "-nostdinc",
    "-mno-red-zone", "-mno-sse", "-mno-sse2", "-mno-mmx",
    "-O2", "-Wall", "-Wextra",
    "-I", os.path.join(TRPLIBC_DIR, "include"),
]


# ─────────────────────────────────────────────────────────────────────────
# Manifest grammar — ported line-for-line from trp_manifest.c's
# trp_manifest_parse()/ci_find()/extract_value() so a manifest that
# passes here is guaranteed to pass the kernel's real gate too (and
# vice versa). Directive check order matches the kernel's MATCH() chain
# exactly, including that only the FIRST matching directive on a line
# is applied (early continue/break, not independent per-directive scans).
# ─────────────────────────────────────────────────────────────────────────

_DIRECTIVES = [
    "Execute at/:", "Window name/:", "Icon/:", "Priority/:", "Execute if/:",
    "mark executable/", "Language/:", "Version/:", "Assets/:", "Debug/:",
    "Resource request/:", "Description/:", "Args/:", "Checksum/:",
]


class ManifestError(Exception):
    pass


def _ci_find(hay: str, needle: str):
    """Case-insensitive substring search; returns (index) or None,
    mirroring ci_find()'s "does needle occur anywhere in hay" semantics
    (not just at line start)."""
    idx = hay.lower().find(needle.lower())
    return idx if idx >= 0 else None


def _extract_value(line: str, directive: str) -> str:
    idx = _ci_find(line, directive)
    if idx is None:
        return ""
    rest = line[idx + len(directive):]
    return rest.strip(" \t")


class Manifest:
    def __init__(self):
        self.execute_at = ""
        self.execute_at_found = False
        self.window_name = ""
        self.icon = ""
        self.priority = ""
        self.execute_if = ""
        self.mark_executable = False
        self.language = ""
        self.version = ""
        self.assets = ""
        self.debug_mode = False
        self.resource_request_high = False
        self.description = ""
        self.args = ""
        self.checksum = ""
        self.errors = []

    def add_error(self, msg, line_no=0):
        if line_no:
            msg = f"{msg} (line {line_no})"
        self.errors.append(msg)


_HEX_RE = re.compile(r"^[0-9a-fA-F]{64}$")


def parse_manifest(text: str) -> Manifest:
    m = Manifest()
    for line_no, raw in enumerate(text.splitlines(), start=1):
        line = raw
        if not line:
            continue

        if _ci_find(line, "Execute at/:") is not None:
            val = _extract_value(line, "Execute at/:")
            if not m.execute_at_found:
                m.execute_at_found = True
                m.execute_at = val
            # (fallbacks beyond the first aren't needed host-side; the
            # kernel gate only ever reads the first for entry_out anyway)
            continue
        if _ci_find(line, "Window name/:") is not None:
            m.window_name = _extract_value(line, "Window name/:"); continue
        if _ci_find(line, "Icon/:") is not None:
            m.icon = _extract_value(line, "Icon/:"); continue
        if _ci_find(line, "Priority/:") is not None:
            m.priority = _extract_value(line, "Priority/:"); continue
        if _ci_find(line, "Execute if/:") is not None:
            m.execute_if = _extract_value(line, "Execute if/:"); continue
        if _ci_find(line, "mark executable/") is not None:
            m.mark_executable = True; continue
        if _ci_find(line, "Language/:") is not None:
            m.language = _extract_value(line, "Language/:"); continue
        if _ci_find(line, "Version/:") is not None:
            m.version = _extract_value(line, "Version/:"); continue
        if _ci_find(line, "Assets/:") is not None:
            m.assets = _extract_value(line, "Assets/:"); continue
        if _ci_find(line, "Debug/:") is not None:
            val = _extract_value(line, "Debug/:")
            m.debug_mode = "true" in val.lower(); continue
        if _ci_find(line, "Resource request/:") is not None:
            val = _extract_value(line, "Resource request/:")
            if "high" in val.lower():
                m.resource_request_high = True
            continue
        if _ci_find(line, "Description/:") is not None:
            m.description = _extract_value(line, "Description/:"); continue
        if _ci_find(line, "Args/:") is not None:
            m.args = _extract_value(line, "Args/:"); continue
        if _ci_find(line, "Checksum/:") is not None:
            val = _extract_value(line, "Checksum/:")
            if val:
                if _HEX_RE.match(val):
                    m.checksum = val.lower()
                else:
                    m.add_error("Error: Checksum must be a 64-character sha256 hex digest", line_no)
            continue

    if not m.execute_at_found:
        m.add_error("Error: no Execute at directive found")
    elif not m.execute_at:
        m.add_error("Error: Execute at is empty")

    return m


def validate_manifest(m: Manifest, skip_file_check: bool):
    """Host-side equivalent of trp_manifest_validate_ex(). We have no
    target VFS to check Execute at against, so when skip_file_check is
    False we can only warn — this exists mainly for `pack`, where
    Execute at is expected to reference something that will actually
    exist on the target's filesystem separately from this package."""
    if not skip_file_check and m.execute_at:
        # No VFS here; nothing we can actually stat. Nothing to add.
        pass


# ─────────────────────────────────────────────────────────────────────────
# TRP file packing / reading
# ─────────────────────────────────────────────────────────────────────────

def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def ensure_checksum(manifest_text: str, payload: bytes) -> str:
    """Mirrors the on-target trpbuild's auto-checksum behavior: if the
    manifest doesn't already carry a Checksum/: directive and there's a
    payload to protect, compute and append one."""
    if payload and _ci_find(manifest_text, "Checksum/:") is None:
        digest = sha256_hex(payload)
        if not manifest_text.endswith("\n"):
            manifest_text += "\n"
        manifest_text += f"Checksum/: {digest}\n"
    return manifest_text


def pack_trp(manifest_text: str, payload: bytes, out_path: str):
    manifest_bytes = manifest_text.encode("utf-8")
    header = struct.pack(
        TRP_HEADER_FMT,
        TRP_MAGIC,
        TRP_VERSION,
        TRP_HEADER_SIZE,
        len(manifest_bytes),
        TRP_HEADER_SIZE + len(manifest_bytes),
        len(payload),
    )
    with open(out_path, "wb") as f:
        f.write(header)
        f.write(manifest_bytes)
        f.write(payload)


def read_trp(path: str):
    with open(path, "rb") as f:
        data = f.read()
    if len(data) < TRP_HEADER_SIZE:
        raise ManifestError(f"{path}: too small to be a TRP file")
    magic, version, mo, ml, po, pl = struct.unpack(TRP_HEADER_FMT, data[:TRP_HEADER_SIZE])
    if magic != TRP_MAGIC:
        raise ManifestError(f"{path}: bad magic 0x{magic:08x} (expected 0x{TRP_MAGIC:08x} 'TRPK')")
    if mo + ml > len(data) or (pl and po + pl > len(data)):
        raise ManifestError(f"{path}: header offsets/lengths out of bounds")
    manifest_text = data[mo:mo + ml].decode("utf-8", errors="replace")
    payload = data[po:po + pl] if pl else b""
    return {"version": version, "manifest_text": manifest_text, "payload": payload}


# ─────────────────────────────────────────────────────────────────────────
# Compilation: C/asm sources -> flat binary payload at TRP_CODE_LOAD_ADDR
# ─────────────────────────────────────────────────────────────────────────

def run(cmd, **kw):
    print("  $ " + " ".join(cmd))
    subprocess.run(cmd, check=True, **kw)


def compile_project(src_dir: str, build_dir: str) -> bytes:
    """Compile every .c/.s under src_dir plus crt0.s + trplibc.c, link
    at the fixed TRP load address, and return the raw flat binary."""
    os.makedirs(build_dir, exist_ok=True)

    objs = []

    def compile_c(path, tag):
        obj = os.path.join(build_dir, tag + ".o")
        run([CROSS_CC, *CFLAGS, "-c", path, "-o", obj])
        objs.append(obj)

    def compile_asm(path, tag):
        obj = os.path.join(build_dir, tag + ".o")
        run([CROSS_AS, "--64", path, "-o", obj])
        objs.append(obj)

    # trplibc runtime, always linked in
    compile_asm(os.path.join(TRPLIBC_DIR, "crt0.s"), "crt0")
    compile_asm(os.path.join(TRPLIBC_DIR, "syscall.s"), "syscall")
    compile_c(os.path.join(TRPLIBC_DIR, "trplibc.c"), "trplibc")

    # project sources
    found_any = False
    for fname in sorted(os.listdir(src_dir)):
        path = os.path.join(src_dir, fname)
        if not os.path.isfile(path):
            continue
        tag = "src_" + re.sub(r"[^A-Za-z0-9_]", "_", fname)
        if fname.endswith(".c"):
            compile_c(path, tag); found_any = True
        elif fname.endswith(".s") or fname.endswith(".S"):
            compile_asm(path, tag); found_any = True

    if not found_any:
        raise ManifestError(f"no .c/.s source files found in {src_dir}")

    elf_path = os.path.join(build_dir, "app.elf")
    ld_script = os.path.join(TRPLIBC_DIR, "trp_app.ld")
    run([CROSS_LD, "-T", ld_script, "--no-undefined", "-z", "noexecstack", "-o", elf_path, *objs])

    bin_path = os.path.join(build_dir, "app.bin")
    run([CROSS_OBJCOPY, "-O", "binary", elf_path, bin_path])

    with open(bin_path, "rb") as f:
        flat = f.read()

    if len(flat) > TRP_CODE_MAX_SIZE:
        raise ManifestError(
            f"compiled payload is {len(flat)} bytes, exceeds the kernel's "
            f"{TRP_CODE_MAX_SIZE}-byte (1 MiB) fixed load area"
        )

    return flat


# ─────────────────────────────────────────────────────────────────────────
# Subcommands
# ─────────────────────────────────────────────────────────────────────────

def cmd_new(args):
    proj = args.dir
    src = os.path.join(proj, "src")
    os.makedirs(src, exist_ok=True)

    manifest_path = os.path.join(proj, "manifest.txt")
    if not os.path.exists(manifest_path):
        with open(manifest_path, "w") as f:
            f.write(
                "Execute at/: code/app.bin\n"
                f"Window name/: {os.path.basename(proj.rstrip('/'))}\n"
                "Language/: bin\n"
                "Version/: 0.1\n"
                "Description/: A trpc-built TRP program\n"
                "mark executable/\n"
            )
        print(f"wrote {manifest_path}")

    main_c = os.path.join(src, "main.c")
    if not os.path.exists(main_c):
        with open(main_c, "w") as f:
            f.write(
                '#include "trplibc.h"\n\n'
                "int main(void) {\n"
                '    trp_puts("Hello from a trpc-built TRP program!\\n");\n'
                "    return 0;\n"
                "}\n"
            )
        print(f"wrote {main_c}")

    print(f"\nproject scaffolded at {proj}")
    print(f"  build it with: trpc build {proj}")


def cmd_build(args):
    proj = args.dir
    manifest_path = os.path.join(proj, "manifest.txt")
    if not os.path.isfile(manifest_path):
        raise ManifestError(f"missing manifest.txt in {proj}")
    with open(manifest_path, "r") as f:
        manifest_text = f.read()

    src_dir = os.path.join(proj, "src")
    code_dir = os.path.join(proj, "code")

    if os.path.isdir(src_dir) and not args.raw:
        build_dir = os.path.join(proj, ".trpc-build")
        print(f"compiling {src_dir} ...")
        payload = compile_project(src_dir, build_dir)
    elif os.path.isdir(code_dir):
        # trpbuild-compatible: take the first file in code/ as-is
        entries = sorted(
            e for e in os.listdir(code_dir)
            if os.path.isfile(os.path.join(code_dir, e))
        )
        if not entries:
            raise ManifestError(f"{code_dir} exists but contains no files")
        with open(os.path.join(code_dir, entries[0]), "rb") as f:
            payload = f.read()
        print(f"using prebuilt payload: {code_dir}/{entries[0]}")
    else:
        raise ManifestError(
            f"{proj} has neither a src/ (C sources) nor a code/ "
            f"(prebuilt binary) folder for trpc to build from"
        )

    m = parse_manifest(manifest_text)
    validate_manifest(m, skip_file_check=bool(payload))
    if m.errors:
        print("manifest errors:", file=sys.stderr)
        for e in m.errors:
            print(f"  {e}", file=sys.stderr)
        raise ManifestError("build aborted: manifest failed validation")

    manifest_text = ensure_checksum(manifest_text, payload)

    out_path = args.output or (proj.rstrip("/\\") + ".trp")
    pack_trp(manifest_text, payload, out_path)

    print(f"\nbuilt {out_path}")
    print(f"  manifest: {len(manifest_text.encode('utf-8'))} bytes")
    print(f"  payload : {len(payload)} bytes"
          + (f" (of {TRP_CODE_MAX_SIZE} max)" if payload else ""))
    if payload:
        print(f"  checksum: {sha256_hex(payload)}")


def cmd_pack(args):
    with open(args.manifest, "r") as f:
        manifest_text = f.read()
    with open(args.binary, "rb") as f:
        payload = f.read()

    m = parse_manifest(manifest_text)
    if m.errors:
        print("manifest errors:", file=sys.stderr)
        for e in m.errors:
            print(f"  {e}", file=sys.stderr)
        raise ManifestError("pack aborted: manifest failed validation")

    manifest_text = ensure_checksum(manifest_text, payload)
    pack_trp(manifest_text, payload, args.output)
    print(f"built {args.output}")


def _print_info(path):
    trp = read_trp(path)
    m = parse_manifest(trp["manifest_text"])

    print(f"TRP file: {path}")
    print(f"  version       : {trp['version']}")
    print(f"  manifest size : {len(trp['manifest_text'].encode('utf-8'))}B")
    print(f"  payload size  : {len(trp['payload'])}B")

    if m.errors:
        print("  manifest errors:")
        for e in m.errors:
            print(f"    {e}")
        return False

    print(f"  execute at    : {m.execute_at}")
    if m.window_name: print(f"  window name   : {m.window_name}")
    if m.icon: print(f"  icon          : {m.icon}")
    print(f"  language      : {m.language or 'bin (default)'}")
    if m.version: print(f"  version       : {m.version}")
    if m.description: print(f"  description   : {m.description}")
    if m.args: print(f"  args          : {m.args}")
    if m.mark_executable: print("  marked executable")
    if m.resource_request_high: print("  requests high resources")

    ok = True
    if m.checksum:
        actual = sha256_hex(trp["payload"])
        matches = (actual == m.checksum)
        print(f"  checksum      : {m.checksum}")
        print(f"  checksum      : {'MATCHES payload' if matches else 'MISMATCH - payload does not match!'}")
        ok = matches
    elif trp["payload"]:
        print("  checksum      : (none - not integrity-protected)")

    return ok


def cmd_info(args):
    _print_info(args.file)


def cmd_verify(args):
    ok = _print_info(args.file)
    sys.exit(0 if ok else 1)


def main():
    p = argparse.ArgumentParser(prog="trpc", description="Host-side compiler for Toriginal OS .trp packages")
    sub = p.add_subparsers(dest="cmd", required=True)

    p_new = sub.add_parser("new", help="scaffold a new C-source TRP project")
    p_new.add_argument("dir")
    p_new.set_defaults(func=cmd_new)

    p_build = sub.add_parser("build", help="compile + package a project into a .trp")
    p_build.add_argument("dir")
    p_build.add_argument("-o", "--output", help="output .trp path (default: <dir>.trp)")
    p_build.add_argument("--raw", action="store_true", help="use dir/code/ prebuilt binary even if src/ is present")
    p_build.set_defaults(func=cmd_build)

    p_pack = sub.add_parser("pack", help="wrap an existing manifest + raw binary into a .trp, no compilation")
    p_pack.add_argument("manifest")
    p_pack.add_argument("binary")
    p_pack.add_argument("-o", "--output", required=True)
    p_pack.set_defaults(func=cmd_pack)

    p_info = sub.add_parser("info", help="dump a .trp's header + manifest")
    p_info.add_argument("file")
    p_info.set_defaults(func=cmd_info)

    p_verify = sub.add_parser("verify", help="check manifest validity + checksum, exit 0/1")
    p_verify.add_argument("file")
    p_verify.set_defaults(func=cmd_verify)

    args = p.parse_args()
    try:
        args.func(args)
    except ManifestError as e:
        print(f"trpc: error: {e}", file=sys.stderr)
        sys.exit(1)
    except subprocess.CalledProcessError as e:
        print(f"trpc: build step failed: {' '.join(e.cmd)}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
