#!/usr/bin/env python3
"""tag_registry.py — recover the engine's tag → handler table from the binary.

ENGINE-REVERSE.md §1 lists 75 tag names read out of four contiguous string
blobs. That is *not* the whole engine surface: the engine registers each tag
with a handler function in a static-initialisation function, and the real
registry has 133 unique names (2026-11-29, HENPRI.exe). This script recovers
that table so implementation gaps can be measured against the truth.

Method
------
The registration block has one shape per tag:

    lea  rdx, [rip + …]   # <tag-name string in .rdata>
    …
    lea  rdx, [rip + …]   # <handler function in .text>
    call <pair ctor>

So: parse the PE section table, read the NUL-terminated string at every
`lea rdx` target in the registration function, and pair it with the next
`lea rdx` target that lands in .text. Tags that share a handler are aliases —
that is how `sfadein == splay`, `animedel == lydel` and every `seton*` was
confirmed.

Usage
-----
    objdump -d --no-show-raw-insn HENPRI.exe > /tmp/henpri_d.asm
    python3 tools/tag_registry.py --exe HENPRI.exe --asm /tmp/henpri_d.asm \
        [--lo 0x1400ba600 --hi 0x1400be900] [--json]

`--lo/--hi` bound the registration function's address range (the default is
the HENPRI.exe range; a different title needs its own).
"""
import argparse
import collections
import json
import re
import struct
import sys


def parse_sections(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt = struct.unpack_from("<H", data, pe + 20)[0]
    image_base = struct.unpack_from("<Q", data, pe + 24 + 24)[0]
    off = pe + 24 + opt
    sections = []
    for _ in range(nsec):
        name = data[off:off + 8].rstrip(b"\0").decode("latin1")
        vsize, va, raw_size, raw_off = struct.unpack_from("<IIII", data, off + 8)
        sections.append((name, image_base + va, raw_size, raw_off))
        off += 40
    return data, sections


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True)
    ap.add_argument("--asm", required=True)
    ap.add_argument("--lo", default="0x1400ba600")
    ap.add_argument("--hi", default="0x1400be900")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    lo, hi = int(args.lo, 0), int(args.hi, 0)

    data, sections = parse_sections(args.exe)

    def va2off(va):
        for _name, base, size, off in sections:
            if base <= va < base + size:
                return off + (va - base)
        return None

    def cstr(va):
        off = va2off(va)
        if off is None:
            return None
        end = data.find(b"\0", off)
        if end < 0 or end - off > 64:
            return None
        return data[off:end].decode("latin1", "replace")

    # Only executable sections can hold handlers; the registration
    # block interleaves .rdata string refs with .text handler refs.
    text = [(n, b, s) for n, b, s, _ in sections if n.startswith(".text")]
    ref = re.compile(
        r"^([0-9a-f]+):.*?lea\s+rdx, \[rip [+-] (?:0x[0-9a-f]+)\]\s+#\s+0x([0-9a-f]+)")
    blocks = []
    for line in open(args.asm, encoding="utf-8", errors="replace"):
        m = ref.match(line.strip())
        if not m:
            continue
        addr = int(m.group(1), 16)
        if lo <= addr < hi:
            blocks.append((addr, int(m.group(2), 16)))

    def in_text(va):
        return any(b <= va < b + s for _n, b, s in text)

    pairs = []
    for i, (_addr, va) in enumerate(blocks):
        if i + 1 >= len(blocks):
            break
        name = cstr(va)
        handler = blocks[i + 1][1]
        # Paired tags register with a leading slash (/voice, /font, ...).
        # Engine tag names are lowercase; the longest ones are the
        # seton*/delon* registry entries (setoncommandskipin is 18 chars).
        if not name or not re.fullmatch(r"[a-z/][a-z0-9_/]{0,31}", name):
            continue
        if not in_text(handler):
            continue
        pairs.append((name, handler))

    aliases = collections.defaultdict(list)
    for name, handler in pairs:
        aliases[handler].append(name)

    if args.json:
        print(json.dumps({"pairs": pairs,
                          "aliases": {f"{h:#x}": n
                                      for h, n in aliases.items() if len(n) > 1}},
                         indent=2))
        return

    unique = {n for n, _ in pairs}
    print(f"registrations: {len(pairs)}  unique names: {len(unique)}")
    print()
    print("| tag | handler | notes |")
    print("|---|---|---|")
    for name, handler in pairs:
        others = [n for n in aliases[handler] if n != name]
        note = f"alias of `{others[0]}`" if others else ""
        print(f"| `{name}` | `{handler:#x}` | {note} |")


if __name__ == "__main__":
    main()
