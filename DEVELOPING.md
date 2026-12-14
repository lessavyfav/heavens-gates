# Developing Heaven's Gates

The LFO type (HVNSG8S) for hundekraft on the original OP-1 (R246). The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `hvnsg8s.knl`, replaced with each release.

Heaven's Gates was an effect up to 0.14. This LFO started as HEAVENS LFO 0.1 and from 0.15 takes the name and the file, `hvnsg8s.knl`, so installing it replaces the effect. The folder and source names here (`heavenslfo`, `hl_*`) are from that first version.

Status: **0.50**, 2026-12-13: released (Tim: "ok, let's prep them all"), lighter on the processor, the worst block 75–83k cycles on Tim's timing build. **0.47**, 2026-12-13: the still page, tried with 0.48–0.50's timing builds. **0.46**, 2026-12-09: rotate as a start marker, destination 2 unrotated (Tim's idea). **0.45**, 2026-12-08: rotate moves destination 1 only. **0.44**, 2026-12-02: the playing step's line 55 % white, works (Tim: "Yes, release 0.44"). **0.43**, 2026-12-02: every dim colour at 65 % of its bright one, works (Tim: "this is good"). **0.42**, 2026-12-02: a test build, the Main Page's dim row at 55 / 65 / 75 / 85 % of the bright colours (Tim: 0.41 still dark), tried (Tim: "65% feels right"). **0.41**, 2026-12-02: a test build, the dim colours x 1.25 (Tim: dim text too hard to read), tried (Tim: "Still dark"). **0.40**, 2026-12-02: faster, the same LFO (0.39 exactly), not yet on the OP-1. **0.39**, 2026-12-01. The host tests pass; 0.18 works on the OP-1 (Tim: "Everything's good except Lilac"), 0.20 looks good (Tim), 0.21 tried (lines on TRI / SIN with - and FLIP), 0.23 tried (the mirror only moved SAW), 0.24 / 0.25 tried (the S close, then "really close"), 0.26 looks good (Tim), 0.22 / 0.27 (step editing) / 0.28 (no two-bar patterns) / 0.29 / 0.30 (shared patterns, USER 01..10) / 0.31 (tails, white picks the period) tried (Tim: the lilac trace a column off at SQU / WAS edges, fixed in 0.32) / 0.32 tried (Tim: the tails' verticals overshoot at SQU / WAS jumps, fixed in 0.33) / 0.33 / 0.34 (the STEPS SETTINGS <PUSH header) not yet / 0.35 (hold to randomize) tried (Tim: the settings page showed ??? only after leaving the page, fixed in 0.36) / 0.36 (the spin and blink, POL 1) tried (Tim: it spins) / 0.37 (the manual's quick start; the plugin as 0.36) not yet / 0.38 (the Shift latch, as Sketch+ 0.26, which works on the OP-1) not yet / 0.39 (100 % depth is a destination's whole range) works (Tim: "Yes, full range").

## Files

| Path | What |
|---|---|
| `heavenslfo/hl_lfo.c` | The LFO type: the clock, the runs, the targets, the controls, the LFO list row, the feature |
| `heavenslfo/hl_screen.c` | The LFO page (main and settings), drawn in code over `usbout.svg` |
| `heavenslfo/hl_words.c`, `.h` | The 8 parameter words: layout, defaults, decoding, the rates, the modulation |
| `heavenslfo/hl_lfo.h` | State shared by the type and its page |
| `heavenslfo/hl_steps.c`, `.h`, `hl_store.h` | Step editing (0.27): a pattern's periods, their own values, ties, the text, and the 40 shared places in op1rsettings (0.30) |
| `heavenslfo/hg_model.c`, `.h`, `hg_tables.h` | The effect 0.14's gate model, unchanged (copied: the packer wants every source in the plugin folder; `test/gen_tables.py` writes the tables) |
| `test/lfo_test.c` | Host tests (words, rates, controls, clock, KEY / MONO / SHOT, free rates, every target, drums, step editing and its store) |
| `test/speed_sum.c` | Old against new for a speed change: a checksum of everything the LFO writes over random words, steps and blocks (build line at its top) |
| `test/preview.c`, `opfont_render.py`, `hl_sheet*.py` | The page as PNGs in the OP-1's own font (`ex:key=value:...:name` scenes take any settings; `cbits=`, `own=`, `stepm=1`, `sel=` a CUSTOM set) |
| `manual/make_page.py` | The manual page in hundekraft's manual layout, and its PDF |

## How it works

- **Hook point:** kennel's "LFO types" (`op1_feature_lfo.h`): a feature file (`kind: feature`) whose `op1_lfo_type`
  runs in R246's MIDI LFO class. Word 7's high byte is the marker `0x96`, outside quad's family
  (`(b & 0xB2) == 0xA0`), pond `0xA7`, matrix `0xB3` and the foreign types' `0xC5`.
- **The words:** one 128-bit stream (bit 0 = word 0 bit 0), laid out in `hl_words.h`. The rolls' seeds are in the
  words, so a push's random values are saved with the sound.
- **Time:** the feature tick (every 64-sample block, before the metronome) runs the effect 0.14's clock: the beat
  clock, step 1 on the edge of R246's tape mode (L1 `0xFF802960`) into rec or play, and on MIDI START. A free rate
  (rate 0..47, 80 Hz to 0.05 Hz in steps a second) advances the runs by a Q24 step a block instead. KEY and SHOT give
  each of the 6 synth voices its own run, restarted at its note-on; MONO, drums and effect targets share one per
  position; SYNC at a free rate has its own run, restarted at a tape start.
- **Targets:** VOLUME scales each voice's envelope (`0xFF801D50`, 128 Q15 values, pass 0), ramped over the call;
  on drums it scales the drum bus (`0xFF800BB4`, pass 5). PITCH scales each voice's phase steps (`0xFF801950`,
  pass 0) by 2^(semitones / 12), synth only. Knob, envelope and effect targets use R246's own calls, as quad does
  (`0x01A1DFEC`, `0x019F69B0`, `0x01A1DE68`, `0x01A1E57C`). No smoothing (0.15).
- **Depth and polarity:** the depth is how far the target moves from shut to open, whatever the polarity (as quad's
  and the master LFO's): - is `depth x (s - 1)`, + is `depth x s`, +- is `depth x (s - 1/2)`, plus the offset;
  32767 = the target's whole reach (a knob's range, full level, 24 semitones).
- **The window:** dark blue the full waveform (depth 100 %, no offset), light blue the current range, both filled
  from the target's own setting: the floor for +, the middle for +-, the top for - (0.29, Tim: - hangs from the top,
  turned over, so the window shows the target raised or pushed down; before, - drew the level up from the floor).
  A 3 px white dot (0.16) rides the light edge at the gate's position (`hl_ui.q`, from the tick), with a tail of the
  last 10 device columns of its path (0.31; 0.33: a 2 px brush stamped along it, `TAIL_PX` / `TAIL_W`); destination 2's is a per-pixel invert. A 1 px gap between
  two SQU cycles keeps them apart (0.22: only SQU; FLIP turns TRI / SIN over, so they meet at the top, where a gap
  cut a line through every peak).
- **Destination 2 (0.18):** target, depth, offset and polarity of its own (`hl_dest d2`, bits 65..71 and 104..117),
  the same gate; each destination is applied in its own pass with its own consumers (`use_v2`, `use_s2`). Its playhead
  is a lilac dot (black over the blues, 0.19); the window shows it while Shift is held on the settings page. 0.19:
  RATE turns via `hl_rate_order` (1/32 .. 2/1,
  then free slow .. fast); 1/1 and 2/1 added to the model (HG_NRATES 9, HG_BEATS 6144). 0.20: RATE 2 (in place of
  0.19's ROTATE 2): destination 2's own rate (`hl_dest.rate / free / grate`), its own runs (`rv2`, `rs2`, `fs2`),
  advance (`dbp_of[1]`) and cycles; its dot at its own position (`hl_ui.q2`).
- **The other pages (0.21):** R246's screens read an LFO's effect from one snapshot (`0xFF8010B8`: 8 words, slot,
  type, pass; `0xFF8010D4` fresh), posted by the audio side after an LFO call that returned nonzero, only once the
  screen took the last one; each reader (`0x01A28210` synth knobs, `0x01A2843C` envelope, `0x01A28DA0` FX, the drum
  ones) takes it only fresh and of its pass (0..5). `post_view` posts ours for the page in view (synth page
  `0x01B4EE88`; drums: FX only), at the tick and at the top of each apply, with this block's modulation put into the
  words by R246's own calls.
- **Step editing (0.27, shared since 0.30):** `hl_steps` is a pattern's steps (which steps start a period, 16) and per
  period the values it has of its own (`has[]`: shape, depth, width, target, offset, polarity, target 2, depth 2,
  polarity 2). 0.30 (Tim): the steps belong to PATTERN's 40 places (01..30 named, USER 01..10 = codes 36..45), not to
  sounds: a sound keeps only its PATTERN code, an edit changes that place for every sound (a named one reads NN CUST
  until RESET), USER places start as 16 single steps. `hl_store` keeps a set a place in RAM (the audio side and the
  page read it, the key thread edits in place) and in op1rsettings as text (`hvnsg8s.p1` .. `p40`, 6 bits a letter,
  `-` for none), read at `OP1_EV_BOOT_DONE` and written on `OP1_EV_SERVICE` half a second after the last edit. The
  engine uses the periods' own shapes and widths through effective rolls (`hl_steps_rolls`), and their own targets
  per destination through `hl_seg_dest` (`mod_now` records the target in `hl_run.t`, the apply functions route on it).
  The names (`hl_place_name`) carry their numbers: never wider than PATTERN.
- **Full range (0.39):** R246's knob modulation (FX knobs and drum envelopes `0x01A1DE68`, engine knobs `0x01A1DFEC` / `0x01A1E57C`, the envelope `0x019F69B0`) adds `mod x scale / 32768`, `scale` being the third value of the knob's range row `{min, max, scale}` (FX `0x01DE5C50 + type * 0x30 + k * 6`, engine `0x01DE5890 + e * 0x40 + k * 8`, envelope `0x01DE5710 + k * 6`, drum envelope `0x01DE56C8 + k * 6`), then clamps to `min .. max`. So `hl_lfo.c` hands it `m x (max - min) / scale` (`full_total`), in pieces of at most 32767 (`IN_PIECES`: at most 16, always at least one call), and 100 % depth is the knob's whole range. `lfo_test.c`'s mocks model the scale (`test_full_range`: every scale at 37 % of its range).
- **CPU (squeezed 2026-12-02, bit-exact):** a libgcc division is about 190 cycles on the Blackfin, and the LFO ran 57 a block at the defaults. Now: the rates' divisors (1, 2, 4, 8) are shifts (`rate_sh`); `mod_of`'s divisions by 24 / 100 go unsigned, which GCC does as a multiply; `gate_at` keeps its last answer per destination for the block (SYNC and MONO asked the same question up to 13 times); VOLUME's ramp is added up and its product 16 x 16. 6 divisions a block at the defaults, 11 with KEY, 28 over random settings (was 106).
- **CPU, 0.48 (source only, after 0.47's try; bit-exact):**
  - PITCH's per-step loop is a 5-instruction hardware loop, was 11 instructions and two taken jumps a step: the first step's test went into the start value (`last_in = ~x[0]`), and the rare path is marked with `__builtin_expect`.
  - VOLUME's ramp starts at `g0 << sh`, so 6 instructions a sample instead of 7.
  - `clock()` divides for `dbp` only when the step or bar length changes.
  - SHOT's offset after its pass uses `hl_div_range`, so no libgcc call.
  - Stepped divisions (Chop And Punch's speed lesson 4, `docs/chopunch-speed-pass.md`, widened): `hg_dv_div` in `hg_model.h` keeps the last answer and remainder, and those of the last 4 move sizes, so the same move again is two adds and a carry. Exact for x ≥ 0 and d ≤ 2^30; anything else divides. One memo per caller and stream: `hg_gate_m` takes an `hg_dm` (the run position and the shape's slope); the audio side keeps one per destination and KEY / SHOT voice (`hl_cache.dm`, `run_stream`), `clock()` one for its phase, the page one for the window and one for the looks. The hold's division is keyed on its two inputs. `test/dm_test.c` checks it against C over 30 M cases (edges, window and block steps, back steps, jumps, x < 0, d changing, the clock): 0 differ; planted bugs are caught.
  - Divisions a block (`speed_sum` with `COUNT_DIV`): 0.2 at the defaults, 0.3 with KEY, 11.3 over random settings (0.47: 6.0 / 10.8 / 27.5).
  - Proof: `speed_sum` r / d / dk identical to 0.47 (400 runs each); every m from -32768 to 32767 through the old and new `pitch()` on 3 buffer kinds (runs, edge values, all different), and 4 M random and edge blocks through `gain()`, all identical; 439 pass.
  - The page (the hub: divisions in per-frame loops, step and bar drawing, labels). Divisions a frame, host count (`test/divcount.c`, default panel, 57 scenes x 300 frames, weighted by frames): kept frames 155.7 → 16.4, full redraws 720.5 → 148.8. On random settings (`random`): kept 146 → 21, full 963 → 316. Full redraws include the first frame's one-time tables (about 1,500 now).
  - What changed on the page: `line_min` takes whole units from tables (`uq`) for the box, step lines and playing step; the step width is a table (`su_of`); the playheads' gate looks are kept (64 entries for window columns, 64 for edge heights, keyed on the still signature, cycles, rolls, steps, q and which); the tail steps x and y by remainders (`d256`), and a flat stretch halves instead of dividing; the dot column and the selected step divide only when they must; `hl_words.c`'s numbers, width and rate text divide unsigned (`opaque()`); the knob dots are whole numbers (they were soft-float doubles every frame).
  - Blackfin only (the host can't see these): GCC folded unsigned divisions back into signed library calls (an empty asm hides the value) and made `ady - ys1 * steps` a `___modsi3` (the same fix on `ys1`). The memo's `wcol` struct copy became a `memcpy`, which the core doesn't export; it's copied field by field (`wcol_cp`). Imports: 0.47's, less the four soft-float helpers.
  - Chop And Punch's five lessons, for Heaven's Gates: 1 (divisions in per-frame step loops) the shapes and the run position now step (above), the tail's flat stretches halve; left are `bend`'s division in SAW / WAS and the tail's on slopes. 2 (labels folding back to `___divsi3`) the number helpers are clean on the Blackfin (`opaque()`, `sq_num` doesn't divide at `Os`); `rescale` still divides, on CUSTOM edits only. 3 (an overlay over a page that redraws) doesn't apply: the page is ours (an empty SVG under it), and nothing is kept while R246's LFO OFF is up. 4 done (above). 5 (a rare call blocking LSETUP) clean: `synth_dest` / `fx_dest`'s per-sample loops are hardware loops with no calls (`loops.py`).
  - Left: most of a full redraw's 149 are the first frame's tables, the window's run-position divisions when the column steps change size, and `bend`.
  - Proof: 171 pictures the same as 0.47's, and 342 runs of 300 frames (three panels, cache on and off) the same, pixel for pixel. 65,784 B (0.47: 65,368), .bss 110,568 (0.47: 100,800; the memos and tables).
- **The timing build (0.48, as Chop And Punch's barcpu):** `cpu/plugin.json` packs the same five sources with `"cflags": ["-DHL_CPU"]`. Its id, file (`build/cpu/hvnsg8s.knl`), feature name, LFO type, claims and step-set store (`hvnsg8s.p<n>`) are all hvnsg8s's (Tim, 2026-12-13: one id, so hundekraft sees it as a version), so it replaces `hvnsg8s.knl` and shares its settings. Until then it had its own id, `hvnscpu`. The readout replaces the title, in thousands of cycles:
  - White: our audio work a block, which is the tick plus every apply call until the next tick. Not the trigs (0.49): they run in R246's note-on on the key or a sequencer thread (`0x019673DC`, before `core_note_on`), and an audio callback that cut into one was counted whole (Tim's 577k / 625k with the key held). It shows the peak of the last 256 blocks, then the peak since either position's words, LFO on or slot changed. Every block counts.
  - Grey: the page a frame, from the top of `screen_update` to the playheads' last dot, counting only frames that no audio block cut into (otherwise that block's whole audio work would count too). It shows the peak of the last 32 frames that kept the still part, then the peak of the full redraws since the still part changed. "-" means none yet.
  - The readout is drawn after the still part, so the cache works as in hvnsg8s (300 frames: the same puts and keeps).
  - Host: build the preview with `-DHL_CPU`, then `HL_CPU_A=<now>,<max>` and `HL_CPU_WARM=<n>`. The page's numbers there are made up from its drawing calls. Mock: `build/hvnscpu-readout-mock.png`.
  - `speed_sum` checksums with `-DHL_CPU` are identical to 0.47's; lfo_test passes 439. 68,272 B.
  - Green (0.49, between white and grey): of the white "now" block, the cycles inside R246's knob routines (`KN_CALL` in `IN_PIECES`: `0x01A1DE68`, `0x01A1DFEC`, `0x01A1E57C`, `0x019F69B0`), so ours is white minus green. Mock: `build/cpu/readout-split-mock.png` (`HL_CPU_A=<now>,<max>,<knob>`).
  - Third 0.49 timing build (parts): the title row shows, all from the white "now" block, white the total, blue the tick, green the applies (thousands), grey how many applies, then orange the peak of `cpu_probe`, a 4,000-nop hardware loop timed outside the white number each tick (about 4 when nothing cuts in). The page's grey numbers and the knob share aren't shown (Tim's photos of the second build: R246's knob routines 3–4k of 86–126k). 69,412 B, sha 38358e53; mock `build/cpu/readout-parts-mock.png`. The second build is `build/old/hvnsg8s-cpu-0.49b.knl`.
  - 0.49 split: 68,572 B, sha 412795ff (the first 0.49 timing build, 68,164 B, sha 2633d91d, is `build/old/hvnsg8s-cpu-0.49a.knl`). The normal 0.49 packs byte for byte as before.
  - 0.49 first: 68,164 B, sha 2633d91d; `speed_sum` r / d / dk identical to 0.48, with and without `-DHL_CPU`; 439 pass.
- **0.49 (local, exact):** `post_view` returns before the configuration, destinations and `mod_now` on the LFO page (position 0, `SYNTH_PAGE` not 0..2), where it posted nothing anyway; it ran up to 17 times a block there. Checked and not done: a dead band for envelope knob 4 (HG targets only envelope knobs 0..3, `env_full`, and R246's `0x019F69B0` already compares the stage word before it calls into the voices) and putting back only the still runs the playheads crossed (kennel clears the raster each frame, the MDMA0 clear in `raster_begin_frame`, so every run must go back). `hvnsg8s-0.49.knl` 65,812 B, sha bb955c3b.
- **0.50 (local, exact): one modulation a block per shared run.** `mod_now` keeps, per destination and position (`mod_sh`), the answer for consumers on a shared run (SYNC, MONO, drums, FX: `run_stream` 6), keyed on the block, the words' read (`gen`), the steps and their version, and the run's place and SHOT flag. With SYNC, voices 2–6 no longer walk `run_of` / `gate_at` / `hl_seg_dest` (Tim's timing photos pointed at cold code: 13 applies a block at 4–7k each, the tick 31–36k). Host, Tim's settings: applies 1,350 → 1,187 basic blocks a block; the tick unchanged (no exact cut found). `speed_sum` gained mode `n` (note-ons between two applies of a block): r / d / dk / n identical to 0.48, both builds; without the run-place key `n` differs. `hvnsg8s-0.50.knl` 66,236 B, sha 882bb6c2; timing build 69,836 B, sha ddc15426.
- **0.51 (local): the tick's hot code compiled for size.** `HL_SMALL` (`optimize("Os")`, Blackfin only) on `hl_tick`, `gate_at`, `mod_now` (hl_lfo.c) and `mod_of` (hl_words.c). No repeated work was left in the tick: its four gate computations (two positions x two destinations) feed the playheads and the applies' memos. Same C, so the results can't change (the host build ignores the attribute; checks as 0.50). bfin footprint (functions entered): tick 12.1 → 11.0 KB, applies 6.9 → 6.1 KB; `mod_of` now calls `___umulsi3_highpart` (libgcc, linked in) for its constant divisions. Not `hg_gate_m`: the page runs it per column. `hvnsg8s-0.51.knl` 65,100 B, sha bc8f5c07; timing build 68,668 B, sha dfdd7626 (0.50's is `build/old/hvnsg8s-cpu-0.50.knl`).
- **0.51 undone (2026-12-13).** On the OP-1 the size-compiled tick was a wash (tick ~2k lower, applies 2–4k higher, white peak unchanged at 75–83k), so `HL_SMALL` is gone and the source is 0.50 again: it repacks byte-identical to `hvnsg8s-0.50.knl` (882bb6c2) and the 0.50 timing build (ddc15426, back in `build/cpu/`). 0.51 builds in `build/old/`. Don't retry -Os on block-rate code.
- **The still part (0.47):** see the comment over `still_keep` in `hl_screen.c`. In short:
  - The window, labels and box are kept as lit pixel runs (64 KB) once their signature has held three frames, and put back each frame before the playheads are drawn.
  - The signature is the words, the steps, the page state, the panel and a dry run of the text part.
  - Nothing is kept on a record frame, while LFO OFF is up, or while a held value spins. The still part is drawn afresh every 90 frames.
  - `test/preview.c` with `HL_FRAMES=<n>` runs frames with the cache on (`HL_STILL_OFF=1`: off) and prints per-frame pixel hashes from the harness's stand-in raster (`host_line`, `host_text`). `test/rast.c` rasterizes a preview's draw list for the old-against-new compare.
- **The Shift latch (0.38):** `hl_input` sees the Shift key (0x26): a tap (released within 0.25 s, nothing in
  between) while the page is up (`page_up`: its screen id and a frame in the last 0.4 s) flips `hl_latch`. `hl_turn`
  and the holds take it as Shift; a quick push checks Shift held only, so STEPS / SETTINGS still open. An event off
  the page, a gap in the frames or another screen lets it go.
- **The LFO list:** at `OP1_EV_REGISTER` the feature adds a `hvnsg8s` row to `lfo_types` in `op1_factory.db`
  (after the highest id, default words as JSON) and marks it in the core's `kennel_owned` table, with the core's own
  helpers (`kennel/kn_core_rows.h`). The core's boot pass (`kn_cr_finish`) removes a marked row whose type isn't
  registered, so the row goes once the file does (and 0.1's `heavens lfo` row goes on the first boot with 0.15).
  Sounds saved with it then load as tremolo, off (`kn_patch_safe.c`).

## Build

Needs the hundekraft 3.3.1 (or 3.3.2: same bytes) source/SDK and the Blackfin cross compiler
(`toolchain/build-mac.sh`).

```sh
cp -r heavenslfo <hundekraft-source>/ext/kennel/synth_sdk/plugins/hvnsg8s
cd <hundekraft-source>/ext/kennel
python3 tools/kennel/pack.py synth_sdk/plugins/hvnsg8s -o build/hvnsg8s.knl
```

Check the packer's import list: a struct copy or a byte loop can become `memcpy`, which the core doesn't export.

The timing build: copy `heavenslfo/*.c`, `heavenslfo/*.h` and `cpu/plugin.json` into an empty `synth_sdk/plugins/hvnsg8s/` (the same id, so one build at a time), then `python3 tools/kennel/pack.py synth_sdk/plugins/hvnsg8s -o build/cpu/hvnsg8s.knl`. Delete the SDK copy afterwards.

Host tests and the page preview, from `test/` (`SDK` = `<hundekraft-source>/ext/kennel/synth_sdk`):

```sh
cc -std=gnu99 -DOP1_HOST -I mock -I ../heavenslfo -I $SDK lfo_test.c harness.c ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c ../heavenslfo/hl_steps.c -lm -o lfo_test && ./lfo_test
cc -std=gnu99 -DOP1_HOST -I mock -I ../heavenslfo -I $SDK preview.c harness.c ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c ../heavenslfo/hl_steps.c -o preview
cc -std=gnu99 -O1 -I ../heavenslfo dm_test.c -o dm_test && ./dm_test
python3 opfont_render.py --font <op1_246/content/display/opfont.svg> --out screens
```

The font is read from your own firmware's `opfont.svg` at render time and never copied here. The README's banner and GIFs in `media/` come from the same renders (`test/readme_gifs.py`, `test/readme_dest2_gif.py`; the banner `test/readme_banner_montage.py <opfont.svg> ../media/banner.gif`, on `test/readme_banner.py`'s card).

## To check on the OP-1

- HVNSG8S shows in the Shift + T4 list on the first boot after installing, and HEAVENS LFO's entry has gone.
- The free rates (right past 2/1), 1/1 and 2/1, and FREE on the settings page.
- The window on the OP-1's screen: the dark and light blues; 0.29's - hanging from the top.
- 0.21: the engine, envelope and FX pages follow the gate with a key held; the drum FX page too.
- 0.26: SHAPE WAS reads as the stock SAW in a mirror: the backward S as heavy as the text, spaced as SAW's S and A.
- 0.30: an edit of 04 heard on another sound on 04, after a power cycle too; USER 01..10; the numbered names on the screen.
- 0.27: step editing. The blue push in and out; per-period shape / depth / width / target / polarity / target 2 /
  depth 2 heard as set; ties; CUSTOM and CUST; RESET and CLEAR. The steps after a power cycle (op1rsettings), a
  hold-to-save preset keeping its steps after later edits, and the step lines under the window.
- VOLUME on engines with their own envelope, and on drums (the bus, pass 5); KEY with chords; SHOT's end; MIDI START.
- 0.48: it loads (no `memcpy` import), and looks and sounds as 0.47. Check PITCH, VOLUME, the tail, and the knob dots after INST / DRUM / FX.
- The timing build (`build/cpu/hvnsg8s.knl`), in place of hvnsg8s.knl: it loads as a version of Heaven's Gates, HVNSG8S still lists, and your sounds and step sets are as before. Photograph the readout while holding each of these for a few seconds: the defaults; PITCH and VOLUME on a heavy synth with FX; two destinations with KEY and chords; TRI / SIN / random; Settings and STEP. Then put the normal hvnsg8s.knl back.

GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE).
