# Changelog

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### HENPRI on macOS

- Added a source build entry point for the playable Mac configuration (native
  arm64, Apple audio, required FFmpeg). Generic library builds can still omit video.
- Split the player guide and save-directory instructions from engine and historical
  notes. The HENPRI status page distinguishes author playtesting from synthetic
  and fixed-frame comparisons. No change to the renderer or game behavior.

### Tooling / diagnostics

- The macOS host gained `--ui-dump out.tsv@frame` (enabled/visible click registrations
  with effective rects), `--hover x,y@frame` (rollover-only UI) and
  `--flick x1,y1,x2,y2@frame` (flick gestures). `LuaEngine::DumpUiClickables`
  backs the dump.
- `tools/ui_click_sweep.py` enumerates every clickable layer per screen, clicks each
  one in an isolated process (copied save dir) and classifies OK / FILTERED (framework
  disables it) / DEAD (hit but no action) / ERROR / NO_VISIBLE_CHANGE (handler ran but
  the before/after screenshots are identical). First sweep of title/load/save/
  scenario/config/extra/backlog/gameconfig/gallery/confirm: 163 OK, 58 FILTERED
  (disabled/locked), 22 SKIPPED (quit/delete), 0 dead, 0 errors.
- `tools/ab_check.sh` freezes eight deterministic acceptance frames (title, story,
  load/save/config/backlog/CG UI, load-confirm result) and verifies their SHA-256.
- `tools/ui_click_sweep.py --mode drag` drags every registered drag target (sliders,
  pins); `--ui-dump` now carries `kind=drag` rows. `tools/ui_key_sweep.py` injects
  navigation keys per screen. `tools/save_roundtrip.sh` performs a full
  load→save-to-empty-slot→reload round trip with isolated saves.
- `tools/save_audit.py` + host `--savetag file@frame`: load every save, write an
  ARCV copy without opening the save UI, reload it and compare SSIM/layers. The
  first run flagged `1.80.mw.bb.2*` as missing on 3 saves; follow-up replay showed
  those are empty `tex=0` containers and restoring them changes 0.0% of pixels —
  the remaining SSIM difference (~0.94) is text/E-mote dynamic state, not a
  missing face. Documented in docs/remaining-work.md.
- Host dev options gained `--hover`, `--calllua` and `--flick` earlier; the audit
  uses `--calllua mwarea_open` for the message-window dock and `adv_save` for the
  in-game save page.
- Checkpoint text layers: `CaptureScene` now emits `font`+`print` for text
  layers and `RestoreScene` rebuilds them; because the load UI clears message
  text after `onLoad`, the engine replays the saved font/text once while the
  layer is still empty. Verified against save0007 (806x118/31 glyphs and
  606x56/2 glyphs, matching the native load).
- Drag dispatch: when the pressed point is a decorative child, `BeginDrag` now
  falls back to the topmost layer at that point owning dragin/drag (transparent
  full-screen drag surfaces). If the framework's event filter consumes dragin,
  the drag does not start at all, so a filtered surface is never moved.

### Script runtime

- `lyevent` re-registrations now **merge** into the stored event record instead
  of replacing it. `system/ui/save.lua` re-sends the slot handler (function /
  click / over / out, mode=enable) without `key`; replacing the attrs dropped
  the key, so `btn_clickex` could not move `btn.cursor` and save/load slot
  clicks did nothing. Only modern `lyevent` merges; legacy `setonclick` keeps
  replace semantics. Regression: `host_bridge_regressions`.
- The native ASB/IET runner now runs **every** instruction through the
  framework's tag filter before its built-in dispatch and macro fallback, the
  way the original does at `0x1400c5e75` (before the registry lookup). Only
  the synthetic compiled-flow records (`\x0bgoto`/`\x0bindex`) and the
  internal `[lua]` chunk are exempt. Consequences: the framework's
  `tags.stop` (quick-skip `exskip`) can consume a `[stop]`; a `[stop]` with
  attributes now halts instead of falling through; `tags.jump`/`tags.call`
  are evaluated once (the old duplicate pre-filter is gone); macro names are
  filtered too.
- `notes/vm-opcodes.md` (port workspace) records the reverse-engineered
  interpreter: there is no numeric opcode — a script is a stream of tag
  records dispatched by name; the 15-state suspend table lives at
  `0x1400c22cc`, the frame driver at `0x1400c0470`, fetch at
  `0x1400c0a45`, one-instruction exec at `0x1400c5710`, registry at
  `ctx+0x50`.

### Tags

- The second audit round (42 `seton*`/`delon*` names, 13 `call` + 1 `jmp`
  dispatcher entries) corrected the event contract end to end:
  - `FilterEvent` now returns the original's three codes: 0 runs the handler,
    1 reports the event handled without running it, 2 reports it unhandled so
    the caller's default processing continues. A Lua error stays 0, as the
    original logs it and still dispatches.
  - `setonwindowbutton` publishes `s.status.windowbutton` only when a handler
    exists and only code 1 consumes the button; a handler that merely runs
    lets the host's close/minimize/restore happen (the framework's close
    handler itself sends `exit`).
  - `setonpush` keeps the original's two per-key tables (default on Decide,
    `keyrepeat` on Push); only a code-1 filter stops the rest of the frame's
    key dispatch, and `delonpush` clears both tables.
  - The six layer events carry their registration name to the Lua filter
    (`setonclick`, …) and click/rollover/drag events now pass the filter at
    all; a code-2 click falls back to the default click handling.
  - `setonvideofinish` fires on video EOF, `setonsoundfinish` and
    `setonautomode*` pass the filter with their registered attrs, and
    `NotifySetonEvent` raises the events this architecture has no internal
    trigger for (`exec command=backlog` raises `setonbacklogin`).
- `[httpget]`/`[httppost]` follow the original state machine: park the
  interpreter, clear `s.http.cancel`, drop a second in-flight request *after*
  clearing the flag, one request at a time. Results go to the variables named
  by `varname_code`/`varname_data`; error codes -1/-2/-3 keep the original
  Japanese texts; cancel releases the host request and writes no result. The
  macOS host performs requests with `NSURLSession` (no form URL-encoding, no
  timeout, GET has no body, multipart drops the urlencoded fields — all
  matching the binary); a missing URL reports -1 without reaching the host.
- `[debugreload]` discards the loaded-script index, re-parses the current
  script (load-time Lua chunks included) and keeps the instruction index;
  `dialog="0"` suppresses the notice. `[debugprint]` now logs the original's
  `file(line): data` shape, with `level` selecting the log severity.
- `[stop]` with `[autosave allow=2]` writes the engine snapshot to
  `autosave.dat`, and a failed `[load file=…]` with `type=` still runs the
  requested transition.

- Four engine tags that were dispatched as unknown no-ops now have semantics.
  They were chosen by measurement, not by name: a census over the whole script
  corpus of the reference title (463 files across 11 pf8 volumes) shows these
  are the only entries of the unimplemented set that its scripts name at all
  (`callnative` 15 call sites, `autosave` 3, `openbrowser` 3, `tag` 1; the
  other 17: zero).
  - `autosave` records `allow`'s three states (0/1/2, recovered from the
    handler's byte compares) instead of a boolean. The engine-native snapshot
    file is still not written (that needs a VM-state writer); the reference
    title's autosave is framework-level and already works.
  - `callnative` answers the original's "module cannot be loaded" result
    (an empty string) into the variable named by `result`, so the framework's
    `if ver == ""` branch is explicit instead of incidental.
  - `openbrowser` hands the URL to a new host hook (`SetBrowserHandler`); the
    macOS host opens http(s) links with `NSWorkspace` and refuses anything else.
  - `tag` performs the engine's dynamic dispatch for `data="name,k,v,…"`,
    which is what `system/ui.asb *calltag` uses.
- `tests/host_bridge_regressions.cpp` pins all four; the suite is 36/36.

- The registry handlers were then read one by one (ENGINE-REVERSE.md §1.5.1
  in the port workspace; four analysis notes cover ~1200 lines of evidence):
  - `font` is not an in-place style setter: it copies the current FontDesc,
    applies the attribute map, stores it back and pushes it on a per-slot
    stack (`0x1400cd360`); `/font` pops it (`0x1400cd850`). The stack is now
    implemented and `/font` is registered - the framework wraps temporary
    spans in `font color=… /font`, so without the pop a read-name colour
    leaked into the next name on the same slot.
  - `skip` stores `allow` (default on) / `unread` and turns the command and
    control skip flags off on `allow=0`; `voice` is `seplay` plus an unused
    replay record while `/voice` only records; `unison` is a network sync and
    is stubbed to answer `s.result = ""` without opening a socket.
  - `lua`, `statusbar`, `vibrate`, `purchase` and `trophy` share one handler
    that is literally `ret 0` in this build, so a no-op is the original
    behaviour; `uidel` only removes a slider widget we do not have.
  - Not implemented, but now specified instead of guessed: `avoid` is an
    input-suppression overlay (not read-skip), `backloglayer` is the backlog
    viewer config, `slider` is an engine-drawn two-layer widget, `ime` is real
    IMM32 integration and `lysave` needs a per-layer snapshot API.
- Three audits then compared the handlers we *do* implement with the original
  ones (ENGINE-REVERSE §1.5.3–§1.5.5), which found contract differences on the
  hot path:
  - `lyc` builds a solid bitmap from `width`+`height`+`color` when the image
    is missing (20 colour-only call sites), anchors a fresh layer at the
    bitmap centre, and deletes a same-id layer first so a rebuild starts from
    defaults; `lyprop`'s `clip` gate and `lyc mask` are still open.
  - `exec command="skip"` (25 sites) now sets/toggles the engine skip flag and
    publishes `s.status.commandskip`; it was a no-op before.
  - `chgmsg` honours `stack="0"`, names an id-less selection instead of
    choosing "", and `/chgmsg` on an empty stack is a no-op rather than a
    reset; `rt`'s `omitblankline` is "true unless 0"; `indent`'s missing range
    defaults to 0 (no indent).
  - Open, documented in §1.5.5: per-layer `prohibit`/`indent`/`wordparts`
    (UI text currently inherits the body's rules), `print` overflow paging,
    the first-selection font reset, `clip`, `mask` and `clickablethreshold`.
- The animation audit then fixed the two `lytween` differences that change
  this title's visible behaviour: a tween's completion action (`delete`,
  `handler=calllua`, `file`/`label`) now runs, and a new tween no longer
  cancels a same-attribute tween, so "fade out, wait, fade in" sequences work.
  A delayed tween also writes its `from` when the tag arrives. The remaining
  `lytween`/`trans`/`anime` differences are listed in ENGINE-REVERSE §1.5.6.
- `prohibit` / `wordparts` / `indent` rules are now stored per message layer,
  as the original stores them on the layer object: the UI and the body text no
  longer share one rule set (the framework alternates between them), and a
  deleted layer takes its rules with it. `compositor_regressions` gained a
  per-layer rule test.
- `print` now handles overflow the way the original does: it publishes
  `s.overflowed`, and when the font's `overflow` flag is off it pages by
  queueing `@` (click), `rp` (clear) and a print of the remaining text; a
  fragment that cannot fit one line is dropped with a log. The reference title
  sets `overflow=1` everywhere, so its frames are unchanged.
- The macOS CGL compositor suite (`-DARTC_TEST_CGL=ON`, off in CI) is green
  again. Three of its failures were real render bugs and one was a lifetime
  bug:
  - a layer whose image header cannot be peeked (TGA, WebP…) waited with
    w/h 0 and drew nothing after the texture attached; AttachDecoded now
    adopts the decoded size when the script set none;
  - `lyprop clip` was dropped when the image had not decoded yet; the clip is
    remembered and applied when the texture lands (restored anime frames keep
    their crop);
  - `PeekImageSize` learned TGA, so those layers have their size in the same
    tick like PNG/JPEG;
  - `Compositor` had no destructor, so dropping one with a live decode pool
    hit `std::thread`'s joinable-thread terminate; the destructor now joins.
  Two checks were stale expectations (fixed pixels that moved when effect
  padding became part of the advance; inspecting restored anime layers before
  a Draw attaches their textures) and were updated.
- `trans` honours `type` and `input` like the original: type=0 is an
  immediate cut that discards the retained frame (the script does not wait),
  type=1 stays a plain fade even when a rule is named, type=2 is the rule
  wipe; `input=0` makes the transition unskippable (the following `wait`
  consumes the flag), and a coloured rule image is rejected with an error
  instead of being silently converted.
- The layer audit's remaining gaps are closed:
  - `clip` is parsed as four floats and no longer dropped when the same lyprop
    sets `intermediate_render` (10 of the title's 80 clips were being ignored,
    so shader layers showed uncropped media);
  - `clickablethreshold` is honoured by hit testing: layers keep a 32x32
    alpha grid built at upload and sample it through the UV crop, so
    transparent button regions no longer take clicks;
  - `lyc mask` multiplies the layer's alpha by a mask image at upload (a
    missing mask errors and creates no layer). The title's 17 masked layers
    are save/load/CG/favorite thumbnails, previously drawn as plain rectangles.
- Two always-on behaviours were restored from the audio/flow audits:
  - script volumes are applied: every voice is multiplied by the BGM/SE master
    (`s.bgmvol` / `s.sevol`) and SE channels by `s.segain.<id>`, at output
    time, so the in-game volume sliders work and SE is no longer ~5% loud;
  - `[jump cond=…]` goes through the framework tag filter again: the native
    runner used to short-circuit jump/call before the filter, so conditional
    jumps always jumped (the title's config-reset path was dead).
- `wait` follows the original's attribute semantics: `video=` holds until that
  movie instance ends (missing instance completes at once), only `input=1` is
  click-skippable, and `input=2` is a no-op while the engine skip switch is
  engaged (the brand-logo and animated-frame waits work again). `[wait
  time=0]` deliberately keeps waiting for pending blocking animation — that is
  how the intro was verified — but an explicit `input=0` can no longer be cut
  short by a click.
- `[setonsoundfinish]` awards the whole tag table to the sound-finished event
  (the original packs attrs into an event on the source): `handler`/`function`
  and `call`+`file`/`label` dispatch, an id-less event binds BGM, an id that
  never existed is a no-op instead of firing on the next frame, and the event
  only fires after the channel actually played. This restores se.lua's voice
  chain (`sesys_secount` reads p.fl/p.md/p.ct) and bgmsw's call handler.
- `[exec command=fullscreen|minimize]` reach the host through a new window
  command hook; the macOS host toggles fullscreen and minimizes/restores.
- The remaining audio-audit items: `seplay skippable=1` is dropped while
  fast-forwarding, a fade without `gain` targets silence (not full volume),
  and a save/load restores the audible state — the checkpoint carries an
  optional audio section (live channels' file/loop/gain/pan plus sound-finish
  events) and a load replays it through the normal tags, which the framework
  deliberately leaves to the engine.
- Three recovered handlers are now implemented: `[slider]` is an
  engine-composed two-layer widget (orientation from width|height, initial
  position from var_name, `onslide(int)`, clicks/drags consumed, `uidel`
  removes it), `[avoid]` shows its overlay while the app is inactive and
  publishes `s.status.avoid`, and `[lys ave]` dumps a layer's surface as PNG
  into the save directory (`Compositor::SnapshotLayer` reads the texture back;
  desktop GL). `[backloglayer]` and `[ime]` stay documented as blocked: the
  first needs the engine-side backlog viewer model this port replaced with a
  Lua UI, the second a host text-input backend, and this title uses neither.
- The CGL suite's threshold/mask/lys ave blocks ran after the GL context was
  cleared (`glGenTextures` returns 0 without an error there); they now sit
  before the teardown. The host's window-activation callback also checks
  `has_lua()` — it could fire before the Lua engine existed (first run crashed).
- The video audit's visible differences: a full-screen movie is skipped while
  the engine is fast-forwarding (`0x1400e46c2`), `loop` follows the original's
  "present and not the one-byte string '0'" rule instead of accepting only
  "1", `skip` defaults to 1 (any input can end an un-annotated movie), a
  same-id video layer is deleted before it is recreated, and skipping a movie
  publishes `s.clickskip=1` (the framework's `trans_flag()` reads it).
- `[setonwindowbutton]`/`[delonwindowbutton]` register one event per `button`
  (0 close, 1 maximize/restore, 2 minimize) and `NotifyWindowButton` dispatches
  them, applies the `[avoid windowbutton]` policy and publishes
  `s.status.windowbutton`; the macOS host routes the real close/minimize/
  restore notifications through it, so the framework's close handler (save the
  window size, `store{file="exit"}`, `[exit]`) runs instead of the process
  dying on the spot.
- `[caption]` without `data` clears the window title; `[avoid]` keeps its old
  file when the attribute is empty and always rewrites the windowbutton policy.
- `tools/tag_registry.py` silently dropped tag names longer than 16 characters
  (all 17–18 char `seton*`/`delon*`), so the registry had 139 names; relaxed to
  32 it finds **149** (10 more: `setonwindowbutton`, `setoncommandskipin/out`,
  `setoncontrolskipin/out` and their `delon*` twins). Coverage is now
  143/149 ≈ 96%.
- Command-skip state now behaves like the engine's: `[skip allow=1]` publishes
  `s.status.commandskip=1` (it used to stay 0), and a real transition fires the
  registered `[setoncommandskipin/out]` events — the framework's UI listens for
  them. `[exec command=skip]` goes through the same state helper.
- The events audit's visible differences:
  - every `[lyevent]` registration applies again — a later `mode=enable/disable`
    for the same (id, type) gates the handler instead of being dropped as a
    duplicate (disabled save slots no longer light up, the dragout re-enable
    works);
  - `[mouse autohide=ms]` hides the cursor after that much pointer idle time
    and brings it back on activity; `autohide=0` forces it visible; the warp
    values are atoi like the original;
  - `[glyph]` honours `left`/`top` and, with `homing=1`, the layer follows the
    text pen (re-homed after every print and after an `rp` page clear, which
    returns it to the pen origin); `rplayer`/`rpleft`/`rptop` position the
    replacement layer.
  `[lyedit]`/`[link]`/`[lydrag]` remain documented differences (placeholder /
  zero uses in this title).
- The scripting audit's fixes:
  - a tween's completion event carries the whole tag table (adv_mw's
    glyph_anime lost c/max/max2/name/time2, so its self-chained animation
    stopped);
  - `[var system=get_message_layer_width]` answers from the message layer's
    rendered width; `fullscreen`/`minimize` ask the host for the real state;
    an unknown `system=` command no longer writes the command name;
  - `[keyconfig]` without `role` reports an error and is a no-op;
  - control skip is restored: `[keyconfig role=14]` keys are polled and
    holding one publishes `s.status.controlskip` and fires
    `setoncontrolskipin/out` through the framework's event filter (Ctrl-skip).
- More scripting-audit details: `[savess]` appends `.png` only to an
  extensionless name and reads its size with atoi; a layer `[video]` probes
  `file`→`.mja`→`.ogv`; `[var system=get_message_tags]` exposes the message
  layer's font attributes as the `font,key,value,…` entry the framework
  parses; and the first `[chgmsg]` selection of a layer resets its font state
  to the fontdefault values (a recreated layer resets again).
- Native save write-back: the 1003 archive now has encoders mirroring the
  decoder (`EncodeNativeSystemBank` for BOWX/BOWS, `EncodeNativeSave` with the
  text/layer command journals and the bank object, `EncodeNativeGlobals` for
  BOWG), round-tripped through the decoders in the tests. Whether an original
  Windows build accepts the files is not testable here and stays documented.
- `[debugprint level= data=]` logs through the engine log (the original
  formats it into the debug console).
- Live2D is not part of this build: the executable has no live2d/cubism/moc3
  strings and ships only d3dcompiler_47/iarsys64, and this title has no
  image_l2d.lua (its characters go through E-mote). Recorded as a build
  variant, not an implementation gap.
- The whole `seton*`/`delon*` family (42 names, two handlers) is wired: the
  six layer events install into the same `ILayer` slots as `[lyevent]` and
  carry their registration name to the Lua event filter; the dispatcher's
  file/label/call/handler execution is shared (`DispatchSetonAttrs`);
  `setonwindowbutton` has its default slot, `setonvideofinish` fires on video
  EOF, `setonpush` keeps `key=0` so `delonpush` can remove it, and the
  command/control-skip events carry the registered attributes under the
  `ctx+0x48` gate. `NotifySetonEvent(tag)` lets a host raise the two events
  this architecture has no internal trigger for (`setonbacklogin/out`,
  `setondirchg`); `exec command=backlog` raises `setonbacklogin`.
- The engine's real tag table has **149 unique names** (six of them paired
  `/name` tags), not the 75 the four contiguous string blobs suggest: each
  name is registered with a handler function in a static initialiser. The
  name-length filter in the registry tool originally cut everything past 16
  characters, hiding the long `seton*`/`delon*` entries; see the note above.
  `tools/tag_registry.py` recovers that map, and it shows ten groups of names
  sharing one handler. Six are now registered here as genuine aliases:
  `sfadein`/`sfadeout`/`sefadein`/`sefadeout` are `splay`/`sstop`/`seplay`/
  `sestop` (folded inside `TagAudio`), `animedel` is `lydel`, and `linkreset`
  is `linkenable`.

### Tooling

- `artc extractall <pack> -o <dir> [--ext a,b]` bulk-extracts pf8 entries, so a
  whole title's scripts can be dumped for census/diff work.
- `tools/tag_registry.py` recovers the tag -> handler registry and the alias
  groups from the PE plus a disassembly, so coverage is measured against the
  engine's real table instead of a string-blob subset.
- `tools/tag_census.py` joins the two measurements — static call sites in an
  extracted corpus and dynamic `tag[trace]` hits in run logs — into one table,
  with `--missing-only` for gap review.

## [0.1.0] — 2026-11-28

First version prepared for public consumption as a library.

### Library surface

- `artemis::core` is installable and consumable via
  `find_package(artemis_runtime 0.1 REQUIRED)`; engine headers and the vendored
  Lua headers ship with it.
- `examples/embed/` is a minimal, buildable host showing the
  open/start/draw lifecycle.
- The macOS host no longer hardcodes a title: window/menu titles and the
  window-size preference folder follow `ARTC_APP_NAME` or the data
  directory's name, and `[caption]` overrides the title at runtime.
- Release packaging through CPack (`TGZ` binary and source packages); the
  source package builds and passes the test suite on its own.

### Quality gates

- The host regression suite is green on macOS (35/35) and covered by CI on
  Linux and macOS, including an install/packaging smoke test.
- The suite gained a glyph-atlas face-isolation regression (two live faces
  must never share an atlas cell).

### Tooling

- CI covers Linux and macOS (build + 35-test suite + install/packaging smoke +
  building `examples/embed` against the install), a sanitizer job (ASan+UBSan)
  and a CLI exit-code check. Supported targets are Android, macOS and Linux;
  Windows is not a target (the games run natively there), and the OpenHarmony
  backend inherited from upstream was removed along with its `__OHOS__` and
  `_WIN32` branches - the supported targets are POSIX only.
- `tools/text-calibration.sh` renders a frame at several `ARTC_TEXT_SCALE`
  factors and reports the em size each produces.
- `artemis-mac` debug captures are named `artemis-snap-*`/`artemis-window-*`.

### Documentation

- `ENGINE-REVERSE.md`: the engine's built-in tag table (75 tags), the `font`
  attribute vocabulary and easing names, recovered from the shipped binary
  and mapped against this implementation.
- `THIRD_PARTY_NOTICES.md` now covers the `stb_image` and `stb_truetype`
  copies vendored under `src/render/`.
- In-game screenshots are explicitly excluded from the project license and
  from release packages; the repository itself no longer carries any.
- `docs/README.md` indexes every document by audience, `docs/releasing.md` is
  the release checklist, `SECURITY.md` states the parser threat model, and
  `CONTRIBUTING.md` + the PR template carry the pre-merge gates.
- Machine-specific paths were removed from the design/evidence documents.

### Robustness

- Parsing a truncated native snapshot no longer reads through a null pointer
  (the BOWX signature compare ran before the length check).
- `runtime_regressions` now fuzzes the native-save decoder with 600
  deterministic single-byte corruptions; every one must be rejected cleanly.
- CI runs the whole suite under AddressSanitizer and UndefinedBehaviorSanitizer;
  a 5600-frame real-workload run on macOS is also clean.

### Engine fixes carried in this line

- Image decoding runs on a small worker pool with a per-frame barrier, so a
  scene change no longer stalls on 2-3 synchronous PNG decodes; results are
  cached by file and reused within a burst.
- A `lyc` that resolves synchronously (cache hit) now supersedes in-flight
  decodes for that layer, fixing layered character parts that were drawn with
  the previous image's pixels.
- `[font size=…]` overrides live for one message instead of leaking into the
  rest of the scene, which doubled the text size and pushed it off-screen.
- Mouse wheel / trackpad scrolling is delivered to the engine (backlog).
- `[caption]` and `[mouse]` tags are implemented.

[0.1.0]: https://github.com/Sakauma/Artemis_runtime/releases/tag/v0.1.0
