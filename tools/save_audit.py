#!/usr/bin/env python3
"""Read every HENPRI save, create an ARCV copy through the engine, reload it and
compare against the original native save.

For each savedata/saveNNNN.dat:
  reference: load native save, capture frames 2600/2700/2800
  copy:      load native save, dispatch [save] at frame 2600
  reload:    load the ARCV copy, capture the same frames

The save point (2600 = load+100) and the comparison frames line up: both native
reference and ARCV reload show the state 100/200/300 frames after the load.
Outputs per slot: SSIM (ffmpeg), missing/extra layer ids, and a side-by-side
contact sheet + GIF/MP4 for visual review.
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

FRAMES = [3600, 3700, 3800]
SAVE_FRAME = 3500


def run(binary, game, save_dir, args, log):
    cmd = [binary, game, "--os", "windows", "--save-dir", save_dir,
           "--window", "800x450"] + args
    # ARTC_NO_PRESENT: the fixed-clock acceptance runs render into the
    # compositor FBO (snapshots read that); swapping the window only ties the
    # run to the display's vsync/App-Nap rate. Without it a background window
    # periodically throttles to a few fps and blows the timeout.
    env = dict(os.environ, ARTC_FIXED_CLOCK="1", ARTC_NO_PRESENT="1")
    with open(log, "w") as out:
        p = subprocess.run(cmd, stdout=out, stderr=subprocess.STDOUT, env=env, timeout=600)
    return p.returncode


def ssml(a, b):
    cmd = ["ffmpeg", "-hide_banner", "-i", a, "-i", b, "-lavfi",
           "[0:v][1:v]ssim", "-f", "null", "-"]
    p = subprocess.run(cmd, capture_output=True, text=True)
    m = re.search(r"All:([0-9.]+)", p.stderr)
    return float(m.group(1)) if m else float("nan")


def hstack(a, b, out):
    cmd = ["ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", a, "-i", b,
           "-filter_complex", "hstack=inputs=2", out]
    subprocess.run(cmd, check=False)


def layer_ids(root, path):
    ids = set()
    if not os.path.exists(path):
        return ids
    for line in open(path, errors="replace"):
        m = re.search(r"dump-layers: id=([^ ]+) ", line)
        if m:
            ids.add(m.group(1))
    return ids


def audit_slot(binary, game, slot, out_root):
    name = f"save{slot:04d}.dat"
    base = os.path.join(out_root, name[:-4])
    if os.path.isdir(base):
        shutil.rmtree(base, ignore_errors=True)
    os.makedirs(base, exist_ok=True)
    save_dir = os.path.join(base, "savedata")
    if os.path.isdir(save_dir):
        shutil.rmtree(save_dir)
    shutil.copytree(os.path.join(game, "savedata"), save_dir)

    ref_shots = []
    for f in FRAMES:
        p = os.path.join(base, f"ref-{f}.png")
        ref_shots.append(p)
    args = ["--frames", "3900", "--load-slot", f"{name}@2500"]
    for f, p in zip(FRAMES, ref_shots):
        args += ["--snapshot", f"{p}@{f}"]
    args += ["--dump-layers", "ref@3700"]
    rc = run(binary, game, save_dir, args, os.path.join(base, "ref.log"))

    arcv = os.path.join(save_dir, "arcv_" + name)
    args = ["--frames", "3600", "--load-slot", f"{name}@2500",
            "--savetag", os.path.basename(arcv) + "@3500"]
    rc2 = run(binary, game, save_dir, args, os.path.join(base, "save.log"))
    saved = os.path.exists(arcv)
    if not saved:
        return {"slot": name, "ref_rc": rc, "save_rc": rc2, "reload_rc": -1,
                "saved": False, "ssim": float("nan"), "ref_layers": 0, "ar_layers": 0,
                "missing_face": 0, "extra_ui": 0, "other_missing": 0, "other_extra": 0,
                "missing_samples": [], "extra_samples": [], "dir": base}

    ar_shots = []
    for f in FRAMES:
        p = os.path.join(base, f"ar-{f}.png")
        ar_shots.append(p)
    args = ["--frames", "3900", "--load-slot", os.path.basename(arcv) + "@2500"]
    for f, p in zip(FRAMES, ar_shots):
        args += ["--snapshot", f"{p}@{f}"]
    args += ["--dump-layers", "ar@3700"]
    rc3 = run(binary, game, save_dir, args, os.path.join(base, "reload.log"))

    ssims = [ssml(a, b) for a, b in zip(ref_shots, ar_shots) if os.path.exists(a) and os.path.exists(b)]
    # per-frame side-by-side video (1 fps, 3 frames) for quick review
    hs = []
    for i, (a, b) in enumerate(zip(ref_shots, ar_shots)):
        if os.path.exists(a) and os.path.exists(b):
            p = os.path.join(base, f"side-{i}.png")
            hstack(a, b, p)
            hs.append(p)
    if hs:
        subprocess.run(["ffmpeg", "-y", "-hide_banner", "-loglevel", "error",
                        "-framerate", "1", "-i", os.path.join(base, "side-%d.png"),
                        "-vf", "format=yuv420p", os.path.join(base, "compare.mp4")], check=False)

    ref_ids = layer_ids(base, os.path.join(base, "ref.log"))
    ar_ids = layer_ids(base, os.path.join(base, "reload.log"))
    missing = ref_ids - ar_ids
    extra = ar_ids - ref_ids
    missing_face = sorted(i for i in missing if i.startswith("1.80.mw.bb"))
    extra_ui = sorted(i for i in extra if i.startswith(("500.z", "600.", "zzamask")))
    other_missing = sorted(missing - set(missing_face))
    other_extra = sorted(extra - set(extra_ui))

    return {
        "slot": name, "ref_rc": rc, "save_rc": rc2, "reload_rc": rc3,
        "saved": saved, "ssim": min(ssims) if ssims else float("nan"),
        "ref_layers": len(ref_ids), "ar_layers": len(ar_ids),
        "missing_face": len(missing_face), "extra_ui": len(extra_ui),
        "other_missing": len(other_missing), "other_extra": len(other_extra),
        "missing_samples": missing_face[:6] + other_missing[:6],
        "extra_samples": extra_ui[:6] + other_extra[:6],
        "dir": base,
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", default="build-mac/artemis-mac")
    ap.add_argument("--game", required=True)
    ap.add_argument("--out", default="/tmp/save-audit")
    ap.add_argument("--workers", type=int, default=4)
    ap.add_argument("--slots", default="", help="comma separated numbers")
    args = ap.parse_args()
    src = os.path.join(args.game, "savedata")
    slots = sorted(int(m.group(1)) for f in os.listdir(src)
                   if (m := re.fullmatch(r"save(\d{4})\.dat", f)) and
                   (not args.slots or str(int(m.group(1))) in args.slots.split(",")))
    os.makedirs(args.out, exist_ok=True)
    print(f"saves: {slots}")
    rows = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = [ex.submit(audit_slot, args.binary, args.game, s, args.out) for s in slots]
        for fut in concurrent.futures.as_completed(futs):
            r = fut.result()
            rows.append(r)
            print(f"{r['slot']}: saved={r['saved']} ssim={r['ssim']:.4f} "
                  f"layers={r['ref_layers']}->{r['ar_layers']} "
                  f"missing_face={r['missing_face']} extra_ui={r['extra_ui']} "
                  f"other={r['other_missing']}/{r['other_extra']}", flush=True)
    rows.sort(key=lambda r: r["slot"])
    report = os.path.join(args.out, "report.md")
    with open(report, "w") as f:
        f.write("# Save load/compare audit\n\n")
        f.write("| slot | saved | min SSIM | layers ref→arcv | missing face | extra UI | other missing/extra | output |\n")
        f.write("|---|---|---|---|---|---|---|---|\n")
        for r in rows:
            f.write(f"| {r['slot']} | {r['saved']} | {r['ssim']:.4f} | "
                    f"{r['ref_layers']}→{r['ar_layers']} | {r['missing_face']} | "
                    f"{r['extra_ui']} | {r['other_missing']}/{r['other_extra']} | "
                    f"`{r['dir']}/compare.mp4` |\n")
        f.write("\n## Missing samples\n")
        for r in rows:
            f.write(f"- {r['slot']}: missing={r['missing_samples']} extra={r['extra_samples']}\n")
    print("report:", report)
    return 0


if __name__ == "__main__":
    sys.exit(main())
