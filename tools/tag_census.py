#!/usr/bin/env python3
"""tag_census.py — which engine tags does a title actually ask for?

ENGINE-REVERSE.md §5 ranks the implementation gaps by *measured* usage instead
of by name. This script produces that measurement from two independent
sources:

  * --corpus DIR  extracted scripts (.ast/.iet/.lua/.asb/.sb). Static: every
                  call site in the whole title, including branches a play-through
                  never reaches. Produce the directory with
                    artc extractall <pack> -o DIR --ext ast,iet,lua,asb,sb
                  (each volume separately, later volumes overwriting earlier
                  names, exactly like the pack chain resolves them).
  * --logs DIR    engine run logs. Dynamic: tag[trace] lines, which the engine
                  emits once per distinct attribute signature per run, so the
                  useful numbers are "how many runs reached it" and "how many
                  distinct signatures".

Call-site counting matches the literal call forms the framework uses:
`{"name"`, `tag{"name"`, `e:tag{"name"`, `eqtag{"name"`. A bare quoted name
(e.g. `getBtnInfo("slider")`) is *not* a call — this title has five of those
for the UI widget type "slider" and zero calls of the engine tag.

Both sources matter: logs only cover what was played, the corpus only proves
the code exists. A tag in the corpus but in no log is "written but not reached";
a tag in no corpus and no log is dead for this title.
"""
import argparse
import collections
import glob
import os
import re
import sys

# ENGINE-REVERSE.md §1: the engine's built-in tag table, read from the four
# contiguous string groups in HENPRI.exe.
ENGINE_TAGS = """
tag goto jump stop return call calllua exit debug callnative debugreload
debugprint caption dialog openbrowser statusbar mouse keyconfig avoid
rclick save autosave unison load slider reset uidel wait sceout scein
fontinit fontdefault scetween
chgmsg writebacklog backloglayer ime glyph alreadyread automode exec hide
lydel lyc lyprop lyrename lyevent lyshader lyedit lydrag lytween lysave
tweenset lytweendel anime
takess trans splay savess sfadeout sfadein sxfade sstop span sfade
sefadein seplay sestop sefadeout sepan sefade
wav print data font
""".split()

# ENGINE-REVERSE.md §4.1 (2026-11-28): tags our Lua side did not register.
UNIMPLEMENTED_21 = """
autosave avoid backloglayer callnative data debugprint debugreload goto ime
lysave openbrowser sefadein sefadeout sfadein sfadeout slider statusbar tag
uidel unison wav
""".split()

SCRIPT_EXTS = (".ast", ".iet", ".lua", ".asb", ".sb")
TRACE_RE = re.compile(r"tag\[trace\]:\s*([A-Za-z_@/][A-Za-z0-9_@/]*)")


def call_re(name):
    # `{"name"` covers plain, tag{, e:tag{ and eqtag{ call forms.
    return re.compile(r'\{\s*"' + re.escape(name) + r'"')


def quote_re(name):
    return re.compile(r'"' + re.escape(name) + r'"')


def scan_corpus(root, tags):
    calls = collections.Counter()
    files = collections.Counter()
    quoted = collections.Counter()
    per_ext = collections.Counter()
    paths = []
    for dirpath, _, filenames in os.walk(root):
        for fn in filenames:
            if not fn.lower().endswith(SCRIPT_EXTS):
                continue
            p = os.path.join(dirpath, fn)
            paths.append(p)
            per_ext[os.path.splitext(fn)[1].lower()] += 1
            try:
                text = open(p, "rb").read().decode("cp932", "replace")
            except OSError:
                continue
            for name in tags:
                hits = len(call_re(name).findall(text))
                if hits:
                    calls[name] += hits
                    files[name] += 1
                quoted[name] += len(quote_re(name).findall(text))
    return calls, files, quoted, per_ext, paths


def scan_logs(root, tags):
    runs = collections.Counter()
    sigs = collections.defaultdict(set)
    total_runs = 0
    for p in glob.glob(os.path.join(root, "*.log")):
        try:
            text = open(p, "rb").read().decode("utf-8", "replace")
        except OSError:
            continue
        lines = [m.group(1) for m in TRACE_RE.finditer(text)]
        if not lines:
            continue
        total_runs += 1
        for name in set(lines):
            if name in tags:
                runs[name] += 1
        for m in TRACE_RE.finditer(text):
            sigs[m.group(1)].add(m.group(0))
    return runs, sigs, total_runs


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--corpus", help="directory of extracted scripts")
    ap.add_argument("--logs", help="directory of engine logs (*.log)")
    ap.add_argument("--top", type=int, default=0, help="only the N busiest tags")
    ap.add_argument("--missing-only", action="store_true",
                    help="restrict the table to the 21 unimplemented tags")
    args = ap.parse_args()
    if not args.corpus and not args.logs:
        ap.error("give --corpus and/or --logs")

    tags = UNIMPLEMENTED_21 if args.missing_only else ENGINE_TAGS
    calls = files = quoted = None
    per_ext = {}
    paths = []
    if args.corpus:
        calls, files, quoted, per_ext, paths = scan_corpus(args.corpus, tags)
    runs = {}
    sigs = {}
    total_runs = 0
    if args.logs:
        runs, sigs, total_runs = scan_logs(args.logs, tags)

    if args.corpus:
        exts = " ".join(f"{k}:{v}" for k, v in sorted(per_ext.items()))
        print(f"corpus: {len(paths)} files ({exts})")
    if args.logs:
        print(f"logs: {total_runs} runs with tag traces")

    rows = []
    for name in tags:
        rows.append((
            name,
            calls[name] if calls else 0,
            files[name] if files else 0,
            quoted[name] if quoted else 0,
            runs.get(name, 0),
            len(sigs.get(name, ())),
        ))
    rows.sort(key=lambda r: (-r[1], -r[4], r[0]))
    if args.top:
        rows = rows[: args.top]

    print()
    print("| tag | call sites | files | quoted | runs | signatures |")
    print("|---|---|---|---|---|---|")
    for name, c, f, q, r, s in rows:
        print(f"| `{name}` | {c} | {f} | {q} | {r} | {s} |")


if __name__ == "__main__":
    main()
