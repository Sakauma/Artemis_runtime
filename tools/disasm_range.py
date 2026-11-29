#!/usr/bin/env python3
"""disasm_range.py — annotated view of one handler function.

Reading an engine handler out of a raw objdump listing is mostly bookkeeping:
which attribute name does it read, which enum byte does it compare against,
which context field does it write. This tool does that bookkeeping.

Given a start address (from `tools/tag_registry.py`) it walks the listing until
the function ends (a `ret`/`int3` run followed by a new prologue, or an
explicit --end), and annotates:

  * `.rdata` string refs  -> the literal string, decoded from the PE
  * `mov r8d, N` before a string assign helper -> the attribute-name length
  * `[reg + 0xNN]` writes -> context field offsets the handler touches
  * call targets           -> a short list to look up separately

Usage
-----
    python3 tools/disasm_range.py --exe HENPRI.exe --asm /tmp/henpri_d.asm \
        --tag unison [--registry /tmp/registry.json] [--limit 400]
    python3 tools/disasm_range.py --exe HENPRI.exe --asm /tmp/henpri_d.asm \
        --start 0x1400ca760 --end 0x1400ca9d0
"""
import argparse
import json
import re
import struct
import subprocess


def load_sections(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt = struct.unpack_from("<H", data, pe + 20)[0]
    base = struct.unpack_from("<Q", data, pe + 24 + 24)[0]
    off = pe + 24 + opt
    sections = []
    for _ in range(nsec):
        name = data[off:off + 8].rstrip(b"\0").decode("latin1")
        vsize, va, raw_size, raw_off = struct.unpack_from("<IIII", data, off + 8)
        sections.append((name, base + va, raw_size, raw_off))
        off += 40
    return data, sections


class Image:
    def __init__(self, path):
        self.data, self.sections = load_sections(path)

    def va2off(self, va):
        for _n, base, size, off in self.sections:
            if base <= va < base + size:
                return off + (va - base)
        return None

    def string(self, va):
        off = self.va2off(va)
        if off is None:
            return None
        end = self.data.find(b"\0", off)
        if end < 0 or end - off > 96:
            return None
        raw = self.data[off:end]
        if not raw.isascii():
            return None
        return raw.decode("ascii")

    def section_of(self, va):
        for n, base, size, _off in self.sections:
            if base <= va < base + size:
                return n
        return None


LINE_RE = re.compile(r"^([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)$")
REF_RE = re.compile(r"#\s+0x([0-9a-f]+)")
FIELD_RE = re.compile(r"(?:mov|add|sub|or|and|xor|test|cmp)\s+(?:byte|word|dword|qword) ptr \[([a-z0-9]+) \+ (0x[0-9a-f]+)\]")
CALL_RE = re.compile(r"call\s+0x([0-9a-f]+)")
REG_RE = re.compile(r"mov\s+r8d, (0x[0-9a-f]+)")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--exe", required=True)
    ap.add_argument("--asm", required=True)
    ap.add_argument("--start", default=None)
    ap.add_argument("--end", default=None)
    ap.add_argument("--tag", default=None, help="look the handler up in --registry")
    ap.add_argument("--registry", default="/tmp/registry.json")
    ap.add_argument("--limit", type=int, default=600)
    ap.add_argument("--strings", action="store_true",
                    help="print only the annotated string refs")
    args = ap.parse_args()

    start = int(args.start, 0) if args.start else None
    reg = None
    if args.tag or start is not None:
        try:
            reg = json.load(open(args.registry))
        except OSError:
            reg = None
    if args.tag:
        for name, handler in reg["pairs"]:
            if name == args.tag:
                start = handler
                break
        if start is None:
            raise SystemExit(f"tag not in registry: {args.tag}")
    if start is None:
        ap.error("give --start/--end or --tag")
    end = int(args.end, 0) if args.end else None
    if end is None and reg:
        # Handlers are laid out contiguously in .text: the next registered
        # handler address is a safe upper bound for this function.
        higher = sorted({h for _n, h in reg["pairs"] if h > start})
        if higher:
            end = min(higher[0], start + 0x3000)

    img = Image(args.exe)
    body = []
    active = False
    pending_len = None
    calls, fields = [], []
    for line in open(args.asm, encoding="utf-8", errors="replace"):
        m = LINE_RE.match(line.strip())
        if not m:
            continue
        addr = int(m.group(1), 16)
        if addr < start:
            continue
        if end is not None and addr >= end:
            break
        if not active:
            active = True
        body.append(line.rstrip("\n"))
        text = m.group(3)
        # attribute-name length: `mov r8d, N` right before a string assign
        lm = REG_RE.search(text)
        if lm:
            pending_len = int(lm.group(1), 16)
        for fm in FIELD_RE.finditer(text):
            fields.append((addr, fm.group(1), fm.group(2), text.strip()))
        cm = CALL_RE.search(text)
        if cm:
            calls.append((addr, int(cm.group(1), 16)))
            pending_len = None
        ref = REF_RE.search(text)
        if ref:
            va = int(ref.group(1), 16)
            s = img.string(va)
            if s is not None:
                extra = f'string "{s}"'
                if pending_len is not None:
                    extra += f"  [len={pending_len}]"
                body[-1] += f"    ; {extra}"
            elif img.section_of(va) == ".text":
                body[-1] += f"    ; code {va:#x}"

    if args.strings:
        for line in body:
            if "; string " in line or "; code " in line:
                print(line)
        return
    for line in body[: args.limit]:
        print(line)
    if len(body) > args.limit:
        print(f"... ({len(body) - args.limit} more lines)")

    print("\n--- context fields touched ---")
    for addr, reg, off, text in fields:
        print(f"{addr:#x}  [{reg} + {off}]  {text}")
    print("\n--- call targets ---")
    seen = {}
    for addr, target in calls:
        seen.setdefault(target, 0)
        seen[target] += 1
    for target, count in sorted(seen.items(), key=lambda kv: -kv[1]):
        print(f"{target:#x}  x{count}")


if __name__ == "__main__":
    main()
