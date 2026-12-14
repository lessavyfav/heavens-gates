# Changelog

Heaven's Gates was an effect from 0.1 to 0.14 (its history is in the effect's source, heavensgates-0.14). From 0.15
the plugin is the LFO, which started as HEAVENS LFO 0.1, and the file hvnsg8s.knl replaces the effect.

## 0.50 (2026-12-13)

- Lighter on the OP-1's processor, same sound: with SYNC, MONO, drums or an effect, every voice shares one modulation a block instead of working it out again (Tim's timing build: the worst block 75–83k cycles, from 83–127k in 0.49).
- For builders: `mod_now` keeps its answer per destination and position for consumers of a shared run (`mod_sh`); `test/speed_sum.c` has a mode `n` with note-ons between applies. Checked identical to 0.48 over random settings.

## 0.49 (2026-12-13, test build)

- Less work on the LFO page: the other pages' snapshot is skipped there, where nothing reads it. A timing build (`cpu/plugin.json`, `-DHL_CPU`) shows the LFO's own cycles in the title.

## 0.48 (2026-12-13, test build)

- Faster audio, same sound: the PITCH loop is a hardware loop, VOLUME's ramp a step shorter, and almost no slow divisions are left a block (0.2 at the defaults, from 6.0). The page does a fifth of 0.47's divisions a frame. Pixels and sound bit for bit 0.47's.

## 0.47 (2026-12-13)

- The page no longer lags (Tim: laggy with a lot randomized): the still parts (labels, values, box, window and step lines) are kept and put back each frame, and only the dots, tails, the playing step's line and the rotate marker are drawn. Looks and sounds as 0.46.

## 0.46 (2026-12-09)

- Rotate sets where the pattern starts (Tim's idea): the window shows the pattern as written, a small white triangle on the step lines marks where destination 1 starts, and at +4 it starts on step 5. Destination 2 always starts on step 1, so rotate can shift a gate against the second target. The rotation dice move the marker.

## 0.45 (2026-12-08)

- Rotate and the rotation dice move destination 1 only (Tim); destination 2 plays the pattern as written.

## 0.44 (2026-12-02)

- The line under the window that follows the playing step is 55 % white (8C 8C 96) instead of white, still 2 px (Tim: nice to see, but the dot and its tail are the main feedback). The other step lines stay grey. Works on the OP-1 (Tim).

## 0.43 (2026-12-02)

- The dim text is 65 % of its bright colour (Tim's pick from 0.42's trial; 0.40's was about 40 %): blue 44 5C A6, green 00 9A 61, grey 72 72 7A, orange A6 3B 24, for every dim label and value, the header's STEPS / SETTINGS / <PUSH and a dim target circle. The window's dimmed periods on the Step Edit Page keep 0.40's blue (2A 37 60): at 65 % they'd outshine the selected period's own dark part. Works on the OP-1 (Tim: "this is good").

## 0.42 (2026-12-02, test build)

- A brightness trial (Tim: 0.41's dims still dark): on the Main Page the dim row's columns each get their own level, as a share of their bright colour: RATE 55 % (3A 4E 8C), WIDTH 65 % (00 9A 61), ROTATE 75 % (84 84 8D), SWING 85 % (D9 4D 2F). 0.40's dims are about 40 %, 0.41's 50 %. Everything else as 0.41.

## 0.41 (2026-12-02, test build)

- The dim text is a quarter brighter (Tim: too hard to read except in a very dark room), still dim enough to read as inactive: each dim colour's channels x 1.25 (blue 2A 37 60 to 35 45 78, green 0B 5A 3D to 0E 71 4C, grey 48 48 4F to 5A 5A 63, orange 6A 2A 1E to 85 35 26). Heaven's Gates is the trial; the other plugins follow once Tim likes it. Nothing else changed.

## 0.40 (2026-12-02)

- Faster, same LFO: at the default settings it does about a tenth of 0.39's slow divisions a block, and exactly what 0.39 did (checked over random settings and patterns).
- For builders: the rates' divisions are shifts, the depth's divisions unsigned (GCC makes them multiplies), the gate is worked out once a block per destination instead of once per voice and page, VOLUME's ramp is 16 x 16. `test/speed_sum.c` compares two builds.

## 0.39 (2026-12-01)

- 100 % depth is a destination's whole range, on every target (Tim: a + square at 100 % on WOOF's MIX swung only
  0 .. 37 %). The OP-1's own knob modulation, which Heaven's Gates hands its modulation to, moves a knob by that knob's
  LFO scale (the third value of its range row) rather than by its range, so a knob whose scale isn't its range fell
  short of the top (a custom effect's knobs: about 37 %) or got there early. The modulation now goes in rescaled to
  each knob's range (in pieces where it needs more than one call), still through the OP-1's own calls, for the
  instrument and drum knobs, the envelope, the drum envelope and the effect knobs, and on the pages that show the
  modulated knobs. Where a knob's scale already was its range, nothing changes. Works on the OP-1 (Tim).

## 0.38 (2026-11-29)

- Shift can latch (Tim; as Sketch+ 0.26, now every plugin's default): a quick tap of Shift on the page turns the
  Shift row on (bright, in the box), another tap turns it off. Holding Shift works as before, and a hold never
  latches. Turns and holds follow the latch (a latched green hold rolls the widths); quick pushes don't, so STEPS
  and SETTINGS still open. Leaving the page turns it off. The manual and MANUAL.md say so in the quick start, on
  the Main Page and under the window.

## 0.37 (2026-11-28)

- The manual opens with a quick start (Tim: "now that this thing does so much"): a page of its own, six numbered
  cards in hundekraft's quick start style (load it, pick a rhythm, gate something else, edit the steps, roll the
  dice, start over) and a map of both pages, each encoder's turn, Shift + turn, push, hold and Shift + hold. The
  same in MANUAL.md.
- The manual's leftovers from the pushes that randomized (before 0.35) say hold now (the intro, Fig. 4, step
  editing), and the encoder cards give a hold its own line ("Hold:") instead of "Push: hold: ...".
- The plugin is 0.36's, with the version number.
- The manual again, still 0.37 (Tim: a manual change doesn't move the version; the manual files are replaced): landscape
  A4, one section to a page, text on the left and knobs or screens on the right, about a third shorter. Tim's order:
  quick start, the main page, the window, depth / shape / rate, the settings page, target / polarity / trigger,
  destination 2, step edit page, tie / reset / clear, get random, the patterns, good to know. A section that leans on
  a later one says so ("see ...").

## 0.36 (2026-11-28)

- The holds show themselves (Tim, his pick of three mock-ups): past the hold's 0.4 s the held value spins, three
  random characters of the font about 17 times a second (a new set every 40 blocks, 58 ms), like a slot machine;
  on release it blinks off twice (83 blocks, 120 ms, off / on / off) and then reads ???, the first time too. The
  hold's state is shared with the page (`hl_hold`, `hl_rolled`, `hl_hold_field`: the page's value a hold rolls).
  A target's circle and WAS's S go with the text.
- Step editing reads ??? too (Tim: on 0.35's settings page the values only turned ??? after leaving the page; step
  editing was showing the selected period's own values). A value every period has from a hold reads ??? there as
  everywhere; a hand edit makes it CUST and the periods show their values again.
- POLAR reads POL 1, to match POL 2 (Tim).

## 0.35 (2026-11-28)

- Hold to randomize (Tim): an encoder push held 0.4 s gives every period of the pattern its own random value for that
  knob; a quicker push does the push's job (STEPS, SETTINGS) when it lets go, and green and white quick pushes do
  nothing, so a mode switch can't randomize by mistake. Main page: green depths, white shapes; Shift: widths,
  rotations. Settings page: blue targets, green offsets (half the reach), orange polarities; Shift: targets 2,
  depths 2, polarities 2. Every value step editing can set has one.
- The random values are stored as the periods' own, like CUST (the pattern's, shared, saved), with a flag per value
  (`hl_steps.rnd`) so they read ??? until one period is edited by hand (then CUST). Turning the knob evens them.
  Step text version 3 (the flags); versions 1 and 2 still read. Rotations stay the sound's (per pass, not per period;
  the words saved with R246's patch call, as the core's turn does). Older sounds' random rolls still play and read ???.
- The pushes come through the feature's input filter (down and up, before the core) while the page is up (its screen
  id and words); `op1_input.screen` and the page's last draw tell.

## 0.34 (2026-11-28)

- The header (Tim's mock-up, now that two pushes toggle something): STEPS SETTINGS <PUSH after the title, at 0.33's
  CLICK FOR SETTINGS size and height. STEPS is the blue pair (dim, bright in step editing), SETTINGS the red pair
  (dim, bright on the settings page), <PUSH always the labels' dim grey. STEPS at x 129, <PUSH ending at the window's
  right edge, SETTINGS between; the font's "<" sits 0.8 units high, so it's drawn a unit lower (0.2 low). Four text
  slots more (NSLOTS 39: each keeps its colour, so dim and bright are separate).

## 0.33 (2026-11-28)

- The tails' straight verticals (Tim's photos of 0.32: at SQU and WAS jumps, both traces' tails ran past the
  waveform's top and down through the floor and step lines). 0.31's tail thickened each column by its slope to stay
  2 px across, which at a jump padded the column by half the jump at each end. Now a 2 px brush is stamped every half
  device pixel along the path: slopes, flats and jumps are all 2 px wide, and a jump ends where the path does.

## 0.32 (2026-11-28)

- Destination 2's trace no longer sits a column off at SQU and WAS jumps (Tim's photos). While the core's frame
  governor is busy, the window is drawn in column pairs sampled at the pair's middle, and the trace's invert tested
  each column on its own, so at a sharp edge it drew lilac over the blue. It now reads the window as drawn: the same
  column pairs, the SQU cuts, and the rows `fill()` drew (`win_in`). The preview tool takes `heavy=1` for the pairs.

## 0.31 (2026-11-28)

- Step editing's settings page: white picks the period, with or without Shift (Tim: no trips back to the main page
  for several depth 2s); it reads STEP 2 OF 5 on both rows in place of TRIGGER and RATE 2, which step editing
  doesn't change. Left past the first period: RESET, CLEAR, as blue.
- Destination 2's dot is an exact invert, decided a device pixel at a time (Tim: it wasn't black over the blues at
  its edges): lilac over black, black over anything the window drew. It used to decide each row by its middle column.
- Both dots trail a tail like Snake's (Tim): the last 10 device columns of their path, 2 px across it at any slope,
  joined across jumps, no fade; through the window's start to its end. The dots stay 3 px.

## 0.30 (2026-11-28)

- Edited patterns are shared and saved (Tim: "used in all instances"): the steps belong to PATTERN's places, not to
  sounds. Edit 01 CLASS and it reads 01 CUST for every sound that plays 01, after a power cycle too, until you edit it
  again, RESET or CLEAR. A sound keeps only its pattern's number (no step id in the words any more).
- USER 01 to USER 10 after the 30 (codes 36..45): 16 single steps until edited, keeping their names; RESET puts
  them back. They work as presets on any synth or drum sound.
- The names carry their numbers, never wider than PATTERN (Tim): 01 CLASS, 02 16TH, 03 8TH, 04 4TH, 05 HALF, 06 BAR,
  07 UPBT, 08 GALP, 09 TREE, 10 DOTD, 11 3-3-2, 12 FIVES, 13 SIXES, 14 SON, 15 RUMBA, 16 BOSSA, 17 PAIRS, 18 BURST,
  19 SKIP, 20 PUMP, 21 L-SHT, 22 STUT, 23 STAB, 24 FILL, 25 BUILD, 26 ACCL, 27 DECL, 28 HART, 29 MORS, 30 DROP.
- The store is 40 places in op1rsettings (`hvnsg8s.p1` .. `p40`). 0.27..0.29's per-sound sets aren't carried over:
  a sound saved CUSTOM plays 01 CLASS. No copy on write, frozen presets or "no room" any more.

## 0.29 (2026-11-28)

- The window shows which way the gate moves the target (Tim): - now hangs from the top, the full waveform turned
  over and the light part coming down by the depth, as + stands on the floor and +- sits on the middle line (before,
  - drew the level up from the floor). So CLASSIC on VOLUME shows blocks where the volume is cut. The SQU gaps go in
  every view.

- CLASSIC plays REV GAL's steps, `xxx.xxx.xxx.xxx.` (Tim: "rev gal is actually the classic trance gate"), and REV
  GAL is gone from PATTERN: 30 patterns. A sound saved with REV GAL (code 8) plays CLASSIC (`hl_pat_get`); the
  table keeps its entry so the other codes don't move. ROLL, saved before 0.28, plays the new CLASSIC.
- Step editing: a period can have its own OFFSET (settings page, green) and POL 2 (Shift + orange) too (Tim); outside
  STEP they read CUST and turning them evens every period. A period's own offset keeps its share when its target
  changes range. Every step set is 16 steps. The text is version 2 (9 values a period); 0.27 / 0.28's version 1
  still reads, a 32-step set keeping its first bar.
- No CUSTOM entry at the end of PATTERN (Tim): the pattern the steps came from reads CUSTOM in its own place in the
  list, and the original isn't there until RESET. RESET brings back its name and settings and lets the steps go
  (the sound's id cleared). CLEAR also puts DEPTH and DEPTH 2 at 0 (the window shows it).

## 0.28 (2026-11-28)

- No two-bar patterns (Tim: they'd confuse step editing). PATTERN offers 31, each one bar at 1/16 (`HL_NPAT`), then
  CUSTOM. A sound saved with ROLL, GALROLL, RISER or DRIFT plays its first bar (CLASSIC, GALLOP, HALF, THREES:
  `hl_pat_get`), so step editing always has 16 steps. The model's tables keep the four (stored codes unchanged,
  CUSTOM still 35).

## 0.27 (2026-11-28)

- Step editing (Tim): the blue push, on either page, toggles STEP. Blue picks a period (a marked step and the steps
  run on from it: "2 OF 5"); Shift + blue ties the next step on (right) or frees the period's last step (left), one
  step at a time ("TIE 3 STEPS"). Each period can have its own shape, depth, width (main page), target, polarity,
  target 2 and depth 2 (settings page); mode, rotate, swing, offset, trigger, rate 2 and polarity 2 stay the whole
  pattern's and read dim. The window dims the other periods and the selected period's step line is blue. (Per-period
  rate dropped: "ditch rate".)
- The first change makes the pattern CUSTOM, which PATTERN offers after the 35 named ones while the sound has steps.
  Outside STEP a control some periods set themselves reads CUST (??? stays the pushes'); turning it evens every
  period, as with ???.
- Blue left past the first period: RESET, then CLEAR (Tim); the window previews them and the blue push out does them.
  RESET goes back to the named pattern the steps came from (they stay: PATTERN back to CUSTOM undoes it); CLEAR makes
  every step a period of its own with nothing of its own. Right past the last period goes round to the first.
- The step lines under the window: one line a period, a gap where the next starts, for every pattern.
- The engine: a period's own shape and width over the rolls (`hl_steps_rolls`); its own target, polarity and depth
  per destination (`hl_seg_dest`: the offset and a knob depth keep their share of a new target's reach; an own depth
  applies to the full gate, so random depths don't scale it); a period leaving VOLUME ramps the gain back to unity.
- Storage (`hl_steps.c`): a CUSTOM sound's words carry a step-set id (7 spare bits, read only with PATTERN CUSTOM;
  ids 8, 16 and 24 never given out, as 0.18's leftover offset-2 bits could read as them). The sets are text in
  op1rsettings ("hvnsg8s.s<id>a/b", "hvnsg8s.ids"), loaded and saved on the main loop half a second after the last
  edit. Copy on write: a sound key edits its own set in place; a hold-to-save freezes the set, so the next edit
  copies it and the preset keeps its steps. A set turned off CUSTOM is kept while a sound key holds its id. A sound
  with steps on another OP-1 plays one period over the whole pattern.

## 0.26 (2026-11-28)

- The backward S fitted to Tim's close-ups of 0.25's WAS and of the stock SAW ("really close but let's get it
  perfect"): WAS is SAW in a mirror, so the S is placed and sized as the stock S, mirrored. Letter centres (fitted to
  the text model within 0.2 units) gave the A-to-S spacing 9.22 units against the stock S-to-A 8.64; the stock S's
  strokes measured 1.6 px (0.25's 2 px read 26 % heavier than the label), with square ends (the font's caps), and
  its foot 0.53 units above the A's (0.25's: 0.76). Now 19.92 units right of x, 5.7 x 11.58 from 0.68 above y,
  1.6 px strokes, square ends. The preview tool kerns W-A -1.4, A-W -1.05 and S-A -0.18 units, as measured.

## 0.25 (2026-11-28)

- The backward S fitted to Tim's photo of 0.24 ("the S shouldn't be dimmed and the letter spacing is off"): R246
  kerns the A about 1 unit closer after the W, so the S, placed where the text model's next letter goes, stood 13 px
  off the A (stock gaps 2..7 px); its 1.2 px strokes came out grey beside the text's 2 px, and it was about 1.75
  units short. Now 20.55 units right of x (about 5 px after the A), 5.6 x 10.9 from 0.4 above y, 2 px strokes. The
  preview tool kerns W-A by -1 unit, as R246.

## 0.24 (2026-11-28)

- 0.23's mirror didn't work on the OP-1 (Tim's photo): R246's text draw only moves its glyphs, so "saw" came out
  unmirrored and a word's width to the left. Now WA is text and the backward S is drawn with lines (hl_screen.c
  back_s): two half circles of half its width joined by a cubic spine, as the OP-1's S is built, mirrored; its box
  from the text model (21.96 units right of x, 5.1 x 10.21), 1.2 px strokes. The preview tool gives lines over 1.5 px
  round joints.

## 0.23 (2026-11-28)

- SHAPE's WAS reads as SAW in a mirror, the S backward (Tim's idea): WAS is SAW played backwards. The page draws
  "saw" through R246's text transform mirrored (set right-aligned at x 0, drawn x -> x0 - x), so no width is
  needed; A and W are symmetric in the OP-1 font. (On the OP-1 it only moved the word: see 0.24.)

## 0.22 (2026-11-28)

- No black lines through TRI and SIN in the - view with MODE FLIP (Tim's photos: "only with polarity negative and
  mode flipped"). FLIP turns the gate over, so those cycles meet at the top, and the 1 px gap at each cycle start cut
  a line down through every peak. The gap now only goes between two SQU cycles (each cycle's own shape with random
  shapes), where it keeps neighbouring blocks apart.

## 0.21 (2026-11-27)

- The other pages follow the gate with keys held (Tim on 0.20: the blue dial animates on the synth page, "BUT if I
  press a key the animation stops"). R246's pages show an LFO from one snapshot that the audio side posts after an
  LFO call, only once the screen has taken the last one, and each page uses it only when it is fresh and its own pass;
  with a key held ours didn't reach the page. The LFO now posts the snapshot itself for the page in view (engine,
  envelope, FX; the drum FX page), at its tick and at the top of each of its calls, before R246 can. A drum knob or
  envelope target is left to R246 (its words are per drum key).

## 0.20 (2026-11-27)

- RATE 2 replaces 0.19's ROTATE 2 (Shift + white on the settings page; Tim: "more radical"): destination 2 runs the same
  pattern and shape at its own rate. SAME at first (follows RATE), then it turns as RATE: 1/32 .. 2/1, then free slow
  to fast. Destination 2 has its own runs, so KEY, MONO, SHOT and SYNC each keep its own place; a note or a tape start
  restarts both. Its dot rides at its own position. A 0.18 OFFSET 2 of 0 reads as SAME.

## 0.19 (2026-11-27)

Tim on 0.18 on the OP-1: "Everything's good except Lilac", the slits and the rate knob.
- Destination 2's dot is lilac over black and black over the blues, drawn a row at a time.
- ROTATE 2 replaces OFFSET 2 (Shift + white on the settings page): destination 2's pattern slides -15..+15 steps on top
  of ROTATE, so it can open on other steps. A 0.18 OFFSET 2 of 0 reads as ROTATE 2 of 0.
- The + and +- views no longer cut the cycle gaps: they made black slits through the lobes (Tim's photos). The - view
  keeps them.
- RATE turns as the stock LFOs: left faster to 1/32, right slower to 2/1, then on past 2/1 the free rates from 0.05 Hz
  getting faster to 80 Hz. New synced rates 1/1 and 2/1. Saved rates keep their meaning (only the turn order changed).
  The beat count wraps at 6144 beats (was 1536), so 2/1's 8 passes of 32 steps fit.

## 0.18 (2026-11-27)

- Destination 2 (Tim's idea): the same gate on a second target. On the settings page, Shift: TARGET 2 (blue, off until
  picked), DEPTH 2 (green), OFFSET 2 (white), POL 2 (red). Each target list skips the other destination's, so they never
  double up. Holding Shift there shows destination 2's range in the window.
- Destination 2 gets its own 3 px playhead dot in quad's lilac, under destination 1's white one.
- Pointing the LFO at itself was looked at and dropped: with one gate it only bends the shape, or (rate) drifts off the beat.

## 0.17 (2026-11-27)

- The settings page follows the main page's layout: blue the long list (TARGET, as PATTERN), green the amount (OFFSET),
  white the short list (TRIGGER, as SHAPE), red POLARITY.
- A knob target's marker is a filled circle in the knob's colour, centred on the capitals (was a small square).

## 0.16 (2026-11-27)

- A playhead: a white dot, 3 px, rides the edge of the light blue, where the pattern is and what the target gets right
  now (Tim's idea). With KEY or SHOT it follows the last note; it hides once a SHOT has stopped.

## 0.15 (2026-11-27)

The LFO takes the name: HEAVENS GATES on the screen, HVNSG8S in the LFO list, hvnsg8s.knl.

- Green turns DEPTH, 0 to 100 % (PITCH: 0 to 24 semitones); WIDTH moved to Shift + green. The direction is the
  polarity's job, so the depth has no negative side. A green push gives random depths, Shift + green push random widths.
- RATE (Shift + blue) runs from the synced rates (1/2 to 1/32, turning right) on into free rates turning left past
  1/2: 0.05 Hz up to 80 Hz, in steps a second, as the stock LFOs do. At a free rate SYNC reads FREE: the pattern runs on
  its own and still starts at step 1 when the tape starts.
- CLICK FOR SETTINGS after the title, in the red encoder's dim colour.
- The window, the same on both pages: dark blue the full waveform, light blue the current range. + and +- are filled
  from the target's own setting (the floor, the middle) as an audio waveform; - shows the level from the floor.
- The settings page: offset on green and target on white (green for amounts, white for choices, as on the main page);
  smoothing is gone (the shapes make the curves). No Shift controls there.
- The words have a new layout: sounds saved with HEAVENS LFO 0.1 load with the tremolo LFO, switched off.
- Sounds that used the effect load with the stock filter effect, switched off (hundekraft's patch check).

## 0.1, as HEAVENS LFO (2026-11-27)
First version: Heaven's Gates 0.14's gate as an LFO type, HEAVENS LFO in the OP-1's LFO list.

- The main page is the effect's: pattern / rate, width / amount, shape / rotate, mode / swing, with the green and white
  pushes. DEPTH is AMOUNT, -100 to +100 % (semitones on PITCH).
- A red push opens the settings page: trigger (SYNC, KEY, MONO, SHOT), target (VOLUME, PITCH, engine knobs, envelope
  stages, effect knobs), smoothing on Shift + green, offset and polarity.
- SYNC uses the effect's 0.14 clock: play starts the pattern at step 1. MIDI START does too.
- The random values from a push are saved with the sound (the effect's aren't).
- The LFO list entry is added at boot and marked, so hundekraft removes it once the plugin is gone.
- Not yet tried on the OP-1.
