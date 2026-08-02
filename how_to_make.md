# trpc — the Toriginal OS host-side TRP compiler

`trpc` builds `.trp` packages for [Toriginal OS](https://github.com/warqwert1212/Toriginal_OS.git) on
your dev machine, the same way the on-target `trpbuild` shell command
does, its same TRP file header layout, same manifest grammar, same
auto-checksum behavior, but it can also compile real freestanding C
down to the flat-binary payload `trpbuild` expects you to hand it
pre-built.


## Requirements

- Python 3
- An `x86_64-linux-gnu-*` cross toolchain (`gcc`, `as`, `ld`, `objcopy`).
  On Debian/Ubuntu: `apt install gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu`.
  If your host is already x86-64 Linux, the native `gcc`/`as`/`ld`/`objcopy`
  work too — set `TRPC_CC=gcc TRPC_AS=as TRPC_LD=ld TRPC_OBJCOPY=objcopy`
  as environment variables to use those instead of the `x86_64-linux-gnu-`
  prefixed names.

No other dependencies. Nothing is installed; just run `trpc.py` in place.

## Quick start

```sh
# make a new project (manifest.txt + source code)
python3 trpc.py new myapp

# Build it into myapp.trp
python3 trpc.py build myapp

# Inspect what you built
python3 trpc.py info myapp.trp

# Check it wasn't corrupted / re-verify its checksum
python3 trpc.py verify myapp.trp
```

Copy `myapp.trp` onto your Toriginal OS disk image (or serve it via
`trpm repo`) and run it with `run myapp.trp` or `trpm install myapp.trp`.

## Commands(in os)

| Command | What it does |
|---|---|
| `trpc new <dir>` | Scaffold a new C-source project: `manifest.txt` + `src/main.c` |
| `trpc build <dir> [-o out.trp]` | Compile `src/*.c` (or fall back to a prebuilt `code/` binary) and package into a `.trp` |
| `trpc build --raw <dir>` | Force use of `dir/code/`'s prebuilt binary even if `src/` exists |
| `trpc pack <manifest.txt> <binary> -o out.trp` | Wrap an already-built manifest + raw binary directly, no compilation — the low-level equivalent of the on-target `trpbuild` command |
| `trpc info <file.trp>` | Dump a package's header + full manifest, verify its checksum if it has one |
| `trpc verify <file.trp>` | Same check as `info`, but exits 0/1 for scripting |

## Project layout `trpc build` expects

```
myapp/
  manifest.txt      # required — see "Manifest grammar" below
  src/               # C/asm sources, compiled + linked + flattened
    sourecode.c
```

or, for a package wrapping an already-compiled binary (no compilation
step, mirrors on-target `trpbuild`):

```
myapp/
  manifest.txt
  code/
    app.bin          # first file found here becomes the payload, as-is
```

## Manifest grammar

Directives are matched case-insensitively, and can appear anywhere on
their line (`ci_find`-style substring match, ported 1:1 from the
kernel's `trp_manifest.c` so a manifest that validates here is
guaranteed to validate on-target too, and vice versa):

```
Execute at/: code/app.bin      # required
Window name/: My App           # optional
Icon/: assets/icon.png         # optional
Language/: bin                 # optional, default "bin"
Version/: 1.0                  # optional
Description/: what it does     # optional
Args/: --default --flags       # optional
mark executable/                # optional — force-mark executable even
                                 # with no payload (asset-only packages)
Resource request/: high         # optional — prompts the user on target
Checksum/: <64 hex chars>       # optional — trpc/trpbuild auto-fill this
                                 # if you don't; sha256 of the payload,
                                 # verified at load time
```

Only `Execute at/:` is required. Everything else is optional.

## Writing programs (trplibc)

Compiled programs are **freestanding** — no real libc, no argv, no
return address (the kernel `jmp`s straight into your code, it doesn't
`call` it). `trplibc/` provides the minimum you need:

```c
#include "trplibc.h"

int main(void) {
    trp_puts("Hello from Toriginal OS!\n");
    return 0;
}
```

`crt0.s` calls `main()` for you and turns its return value into a
`SYS_EXIT` syscall, so you don't need to call `trp_exit()` yourself
unless you want to exit early. Available calls (see
`trplibc/include/trplibc.h`): `trp_write`, `trp_read`, `trp_puts`,
`trp_putc`, `trp_exit`, `trp_getpid`, `trp_getppid`, `trp_yield`, plus
`trp_strlen`/`trp_memset`/`trp_memcpy`/`trp_strcmp`/`trp_utoa`/`trp_itoa`.
Anything else, `trp_syscall(num, a1..a6)` in `trp_syscall.h` is the raw
escape hatch — syscall numbers are kept in lockstep with the kernel's
`include/syscall.h`.

The syscall calling convention (`trplibc/syscall.s`) matches the
kernel's actual `SYSCALL`/`SYSRET` dispatch stub in `kernel/syscall.c`:
syscall number in `rax`, args in `rdi, rsi, rdx, r10, r8, r9` (same
convention Linux x86-64 uses, and for the same reason — `syscall`
clobbers `rcx`/`r11`, so arg 4 goes in `r10` instead of `rcx`).

## Why a fixed load address

Toriginal OS has no relocating loader yet — `trp_load()` `memcpy`s your
payload straight to a fixed address (`0x500000`) and jumps to its first
byte. That means your program has to already be linked to run from
that exact address; `trplibc/trp_app.ld` does that pinning for you.
1 MiB is the current ceiling (`TRP_CODE_MAX_SIZE` in `trploader.c`) —
`trpc build` checks this and errors out before you ship something the
kernel would refuse to load.

## Examples

`examples/hello-world/` — minimal starting point, same as `trpc new`
produces.


btw this was mostly made by a clanker I do NOT have the time to write all of this and some of it, is later fetures.