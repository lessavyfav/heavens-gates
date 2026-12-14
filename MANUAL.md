# Heaven's Gates

*A trance gate as an LFO: a patterned gate on volume, pitch or any knob.*

## Quick start

1. **Load it.** Shift + T4, pick **HVNSG8S** on a synth or drum sound, and play. It gates the volume on 01 CLASS.
2. **Pick a rhythm.** Turn blue for 30 patterns, then USER 01 to USER 10. Green sets the depth, white the shape, orange the mode. Shift gives rate, width, rotate and swing: hold it, or tap it to keep it on (see *The Main Page*).
3. **Gate something else.** Push orange for the Settings Page. Blue picks the target: pitch, an engine knob, an envelope stage or an effect knob. Hold Shift there for a second target (see *The Settings Page*).
4. **Edit the steps.** Push blue for the Step Edit Page. Blue picks a step and the other knobs set its own values. Shift + blue ties steps together. Push blue again to close it (see *The Step Edit Page*).
5. **Roll the dice.** Hold an encoder for half a second. The value spins; let go and every step gets a random value, shown as ???. Turn the knob to even them out (see *Get random*).
6. **Start over.** On the Step Edit Page, turn blue left past the first step to RESET or CLEAR, then push blue (see *Tie, reset and clear*).

**The Main Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Pattern | Depth | Shape | Mode |
| Shift + turn | Rate | Width | Rotate | Swing |
| Push | Step Edit Page | – | – | Settings Page |
| Hold | – | Random depths | Random shapes | – |
| Shift + hold | – | Random widths | Random rotations | – |

**The Settings Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Target | Offset | Trigger | Pol 1 |
| Shift + turn | Target 2 | Depth 2 | Rate 2 | Pol 2 |
| Push | Step Edit Page | – | – | Main Page |
| Hold | Random targets | Random offsets | – | Random pol 1 |
| Shift + hold | Random targets 2 | Random depths 2 | – | Random pol 2 |

## The Main Page

Heaven's Gates is an LFO that gates part of a sound to a rhythm: the volume, the pitch, an engine knob, an envelope stage or the effect. Each marked step of a pattern starts a **period**, one cycle of the gate, which lasts until the next marked step.

Load it with Shift + T4 on a synth or drum sound and pick **HVNSG8S**. It starts on 01 CLASS: SQU at 50 % width, gating the volume at full depth. It needs hundekraft 3.3.1 or newer.

Blue's push opens the Step Edit Page and orange's the Settings Page (see *The Settings Page* and *The Step Edit Page*). Holding an encoder randomizes (see *Get random*). USER 01 to USER 10, after the 30 patterns, are yours to fill (see *Tie, reset and clear*).

**Shift:** on every page, hold it, or tap it to keep the Shift row on until you tap it again. Pushes still open the pages, and holds randomize the Shift row. Leaving the page turns it off.

| Encoder | Turn | Shift + turn | Push or hold |
|---|---|---|---|
| blue | Pattern: 01 to 30, then USER 01 to USER 10 | Rate | Push: Step Edit Page |
| green | Depth: 0 to 100 %, or 0 to 24 semitones on PITCH | Width | Hold: random depths. Shift + hold: random widths |
| white | Shape: SQU, SIN, TRI, SAW or WAS | Rotate | Hold: random shapes. Shift + hold: random rotations |
| orange | Mode: FLIP, NORM or HOLD | Swing | Push: Settings Page |

Next to the title, STEPS lights up on the Step Edit Page and SETTINGS on the Settings Page.

## The window

The window shows one pass of the pattern, 16 steps, on every page. Its height is the target's full range.

- **Dark blue** is the gate at 100 % depth.
- **Light blue** is the gate as set.

Lower depth shrinks the light blue. Two controls on the Settings Page change it too (see *Target, polarity and trigger*): pol 1 sets which way it faces and the offset moves it up or down. With + the shape stands on the floor, with - it hangs from the top, and with +- it sits on the middle line.

A white dot follows the gate as it plays, with a short tail. A line under the window marks each period, and the playing step's line turns white. A small white triangle on the lines marks where rotate starts the pattern. With the KEY and SHOT triggers they follow the last note played.

The box marks the row the encoders turn; Shift, held or tapped on, moves it down. LFO OFF shows while the sound's LFO is off.

## Depth, shape and rate

**Depth** is how far the gate moves its target between shut and open. Pol 1, on the Settings Page, sets the direction.

**Width** is a share of each period. On SQU it sets how long the gate stays open. On SIN and TRI it moves the peak: at 0 % the cycle falls from the top, at 100 % it rises to it. On SAW and WAS it bends the curve.

**SAW** rises through each cycle and **WAS** falls; the page draws WAS as a mirrored SAW. At 50 % width both are straight. Lower widths make them exponential, higher ones logarithmic.

- SAW at 100 %: a sidechain pump.
- SAW at 0 %: a reverse swell.
- WAS at 0 %: a pluck.
- WAS at 100 %: hold, then cut.

**Mode:** NORM plays the gate as set, FLIP inverts it and HOLD keeps it open.

**Rate** is the length of a step. Synced rates follow the tempo, from 1/32 to 2/1; at 1/16 a pattern lasts one bar. Past 2/1 come free rates, 0.05 to 80 Hz, counted in steps a second.

**Rotate** sets where the pattern starts, in whole steps: at +4 it starts on step 5, at the white triangle. The window still shows the pattern as written, and destination 2 always starts on step 1. **Swing** delays every second step. 50 % is straight and 75 % a heavy shuffle; below 50 % the step comes early.

## The Settings Page

Push orange for the Settings Page; SETTINGS lights up. Push orange again for the Main Page. The LFO page always opens on the Main Page.

The encoders work as on the Main Page: blue picks from a long list, green sets an amount and white picks from a short list. Hold Shift for destination 2 (see *Destination 2*).

Blue's push opens the Step Edit Page here too, and holds randomize (see *Get random*).

| Encoder | Turn | Shift + turn | Push or hold |
|---|---|---|---|
| blue | Target: VOLUME, PITCH, an engine knob, an envelope stage or an effect knob | Target 2 | Push: Step Edit Page. Hold: random targets. Shift + hold: random targets 2 |
| green | Offset: -100 to +100 %, or -24 to +24 semitones on PITCH | Depth 2 | Hold: random offsets. Shift + hold: random depths 2 |
| white | Trigger: SYNC, KEY, MONO or SHOT | Rate 2 | – |
| orange | Pol 1: -, +- or + | Pol 2 | Push: Main Page. Hold: random pol 1. Shift + hold: random pol 2 |

## Target, polarity and trigger

**Target** is what the gate moves:

- **VOLUME:** each voice's level. On drums, the whole kit.
- **PITCH:** up to two octaves either way. Synth only.
- **INST** (**DRUM** on drums) and a coloured circle: one of the sound's four engine knobs.
- **ENV A**, **ENV D**, **ENV S** or **ENV R:** an envelope stage.
- **FX** and a coloured circle: a knob of the sound's effect.

On PITCH the depth and offset are in semitones. The knob, stage or effect knob being moved also moves on the OP-1's own synth pages.

**Pol 1** is the polarity, the direction the gate moves the target:

- **-** pulls it down while the gate is shut: the classic volume gate.
- **+** pushes it up while the gate is open.
- **+-** swings half the depth each way.

**Offset** moves the whole gate up or down. On VOLUME only a negative offset has an effect, because the volume can't rise above the sound's level.

**Trigger** sets what starts the pattern:

- **SYNC** runs on the tempo. Playing the tape, or a MIDI START, restarts it at step 1. At a free rate it reads **FREE**.
- **KEY** gives each voice its own pattern, started by its note.
- **MONO** runs one pattern for all voices, restarted by every note.
- **SHOT** works like KEY but plays one pass, then the target returns to its setting.

Drums and effect knobs have no voices, so KEY and MONO are the same there: every hit restarts the pattern.

VOLUME softens SQU's edges over 1.5 ms. On other targets SQU can click, so use a rounder shape there.

## Destination 2

Hold Shift on the Settings Page for a second target, moved by the same gate. It starts OFF; once you pick a target, it starts at + 50 %.

| | Shift + turn |
|---|---|
| blue | Target 2: OFF, or any target except target 1 |
| green | Depth 2: 0 to 100 %, or 0 to 24 semitones on PITCH |
| white | Rate 2: SAME, or a rate of its own |
| orange | Pol 2: -, +- or + |

**Rate 2** plays the same pattern and shape at another speed. Set the volume to 1/16 and a filter to 2/1 for a fast chop over a slow sweep, or a knob to 1/8T against 1/16 for three against four. A note or a tape start restarts both.

While Shift is held here, the window shows destination 2. A lilac dot follows it on every page. Rotate doesn't move destination 2, so a rotated volume gate can land off a second target.

## The Step Edit Page

Push blue on the Main Page or the Settings Page to open the Step Edit Page and edit the pattern one period at a time. STEP shows where you are: 2 OF 5 is the second of five periods. Push blue again to close it.

A period is a marked step and the steps after it, up to the next mark. In 04 4TH each period is four steps long; in 02 16TH every step is a period. The page calls them steps.

Each period can have its own shape, depth, width, target, offset, pol 1, target 2, depth 2 and pol 2. Mode, rotate, swing, trigger and rate 2 belong to the whole pattern and read dim.

Push orange to switch between the period's Main Page values and its Settings Page values; SETTINGS lights up next to STEPS.

| | Main Page values | Shift | Settings Page values | Shift |
|---|---|---|---|---|
| blue | Period | Tie | Target | Target 2 |
| green | Depth | Width | Offset | Depth 2 |
| white | Shape | – | Period | Period |
| orange | – | – | Pol 1 | Pol 2 |

With the Settings Page values up, white picks the period, so you can set several in a row. With the Main Page values up, Shift + blue ties steps (see *Tie, reset and clear*).

## Tie, reset and clear

**Tie:** Shift + blue right joins the next step onto the period. The next period loses a step, or goes if it had only one. Shift + blue left splits off the last step as a new period with the same values. TIE shows the period's length.

**Saving:** the first edit renames the pattern CUST after its number, so 04 4TH becomes 04 CUST. Edits belong to the pattern: every sound on 04 plays them, and they stay on the OP-1 until you edit, reset or clear them. USER 01 to USER 10 start as 16 single steps and keep their names, so they work as presets on any sound.

Outside the Step Edit Page, a control reads CUST when some periods have their own value, or ??? when all came from a hold (see *Get random*). Turning it gives every period the new value.

**Reset and clear:** on the Step Edit Page, turn blue left past the first period for RESET, then CLEAR. The window previews the result. Push blue to apply it, or turn right to cancel.

- **RESET** restores the pattern and its name. A USER pattern goes back to 16 single steps.
- **CLEAR** makes every step a period with no values of its own and sets this sound's DEPTH and DEPTH 2 to 0. It can't be undone.

## Get random

Hold an encoder for half a second to give every period its own random value for that control. Hold Shift as well for the control below it. A quick push never randomizes.

While you hold, the value spins. Let go and it blinks twice, then reads ???. Hold again for new values, or turn the knob to give every period the same value. Edit one period by hand and ??? becomes CUST.

| Hold | Main Page | Settings Page |
|---|---|---|
| blue | – | Targets. Shift: targets 2 |
| green | Depths, up to the set depth. Shift: widths, 10 to 90 % | Offsets, up to half the range. Shift: depths 2 |
| white | Shapes. Shift: rotations | – |
| orange | – | Pol 1. Shift: pol 2 |

Random values belong to the pattern, like edits on the Step Edit Page: every sound on that pattern plays them, and they stay when the OP-1 is off. Rotations belong to the sound, one for each pass, repeating every 8 passes, and move destination 1 only. A random target is never the period's other target.

## The patterns

`x` starts a period and each `.` extends it by a step. At SQU 50 %, a two-step period plays open, shut. The classic trance gates are 01 CLASS, 03 8TH, 08 GALP, 21 L-SHT and 22 STUT. For a sixteenth offbeat, use 03 8TH with ROTATE at +1. USER 01 to USER 10 follow the 30.

**Straight time**

| Pattern | Steps | Why |
|---|---|---|
| 01 CLASS | `xxx.xxx.xxx.xxx.` | Short, short, long: the classic trance gate |
| 02 16TH | `xxxxxxxxxxxxxxxx` | A period every step, a plain LFO |
| 03 8TH | `x.x.x.x.x.x.x.x.` | Half as fast, with room to breathe |
| 04 4TH | `x...x...x...x...` | One period a beat: a pumping duck |
| 05 HALF | `x.......x.......` | Two slow swells a bar |
| 06 BAR | `x...............` | One swell or fade a bar |
| 07 UPBT | `..x...x...x...x.` | Opens on the "and": offbeat bass, plucks |

**Gallops and threes**

| Pattern | Steps | Why |
|---|---|---|
| 08 GALP | `x.xxx.xxx.xxx.xx` | Long, short, short |
| 09 TREE | `x..x..x..x..x..x` | Threes over four; the accent drifts |
| 10 DOTD | `x..x..x..x..x...` | Dotted eighths, like a synced delay |
| 11 3-3-2 | `x..x..x.x..x..x.` | The tresillo, syncopated |
| 12 FIVES | `x....x....x.....` | 5-5-6, long and lopsided |
| 13 SIXES | `x.....x.....x...` | 6-6-4, slower and lopsided |

**Claves**

| Pattern | Steps | Why |
|---|---|---|
| 14 SON | `x..x..x...x.x...` | Son clave, 3-2 |
| 15 RUMBA | `x..x...x..x.x...` | Son with the third hit late |
| 16 BOSSA | `x..x..x...x..x..` | Bossa nova, smoother |

**Riffs**

| Pattern | Steps | Why |
|---|---|---|
| 17 PAIRS | `xx..xx..xx..xx..` | A double pump every beat |
| 18 BURST | `xxxx....xxxx....` | Four chops, then a half-bar hold |
| 19 SKIP | `xx.xx.xx.xx.xx.x` | Short-long, a skipping shuffle |
| 20 PUMP | `x.xx.xx.x.xx.xx.` | Long-short, resetting halfway |
| 21 L-SHT | `xxx.x.xxxxx.x.x.` | Long-short: more a riff than a chop |
| 22 STUT | `x.xx.xx.x.xxxxxx` | Long-short, then a roll into the next bar |
| 23 STAB | `x..x..x.......x.` | Three stabs and a pickup |
| 24 FILL | `x...x...x...x.x.` | Four on the floor with a pickup |
| 28 HART | `x.x.....x.x.....` | Lub-dub, twice a bar |
| 29 MORS | `x.xxx.x.xxx..x..` | Irregular, less predictable |

**Bar shapes**

| Pattern | Steps | Why |
|---|---|---|
| 25 BUILD | `x...x...x.x.xxxx` | Speeds up through the bar |
| 26 ACCL | `x.......x...x.x.` | Each period half the one before |
| 27 DECL | `x.x.x...x.......` | Slows into a long tail |
| 30 DROP | `xxxxxxxxxxxx....` | Three beats of 16ths, then a hang |

## Good to know

- Heaven's Gates adds itself to the LFO list when the OP-1 starts. Remove the plugin and the entry goes after a restart; sounds that used it load with the tremolo LFO, switched off.
- Some engines make their own envelope, so VOLUME may do nothing on them. Use an envelope stage or the effect instead.
- This version replaces the Heaven's Gates effect (0.14 and earlier). Sounds that used the effect load with the stock filter effect, switched off.
- Older sounds: REV GAL plays 01 CLASS, which now has its rhythm. The two-bar ROLL, GALROLL, RISER and DRIFT play 01 CLASS, 08 GALP, 05 HALF and 09 TREE. A CUSTOM pattern from 0.27 to 0.29 plays 01 CLASS. Sounds from HEAVENS LFO 0.1 load with the tremolo LFO.
