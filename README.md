<p align="center">
  <img src="media/banner.gif" alt="Heaven's Gates, a patterned trance gate as an LFO for the OP-1: its page cutting through four features, each with its encoder's dot lit: pick a rhythm (patterns and shapes), gate two things (VOLUME and an FX knob, the second dot at half the speed), edit the steps (a period gets its own shape and depth), roll the dice (a held encoder spins, then every period gets a random depth and shape)" width="100%">
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/heavens-gates/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/lessavyfav/heavens-gates?style=flat-square&label=release&color=698EFF"></a>
  <img alt="Original OP-1 with hundekraft 3.3.1 or newer" src="https://img.shields.io/badge/OP--1-hundekraft_3.3.1+-00ED95?style=flat-square">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-E8E8EE?style=flat-square"></a>
</p>

<h3 align="center">A patterned trance gate for the original OP-1, as an LFO</h3>

<p align="center">
  Pick <b>HVNSG8S</b> in the LFO list and it gates a synth or drum sound to a rhythm:<br>
  its volume, its pitch, an engine knob, an envelope stage or the effect.<br>
  30 patterns, five shapes, a second destination, step editing, and dice.
</p>

<p align="center">
  An LFO plugin by <a href="https://github.com/lessavyfav">lessavyfav</a>, an original design.<br>
  For the original OP-1 with <a href="https://hundekraft.github.io/op1-workshop/">hundekraft</a> 3.3.1 or newer.
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/heavens-gates/releases/latest/download/hvnsg8s.knl"><img alt="Download hvnsg8s.knl" src="https://img.shields.io/badge/download-hvnsg8s.knl-FF5B37?style=for-the-badge"></a>
  &nbsp;
  <a href="https://github.com/lessavyfav/heavens-gates/releases/latest"><img alt="The manual (PDF) is on the Releases page" src="https://img.shields.io/badge/manual-PDF-698EFF?style=for-the-badge"></a>
</p>

<br>

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="media/patterns.gif" alt="The Main Page cycling through patterns and shapes, the playhead running through each">
      <p><b>Pick a rhythm.</b> 30 patterns from straight sixteenths to gallops, claves and riffs, then ten of your own. Each marked step starts a period of SQU, SIN, TRI, SAW or WAS.</p>
    </td>
    <td width="50%" valign="top">
      <img src="manual/img/hvnsg8s-step.png" alt="The Step Edit Page: step 2 of 5 with a SAW of its own">
      <p><b>Edit the steps.</b> Push blue and give any period its own shape, depth, width or target. Tie steps together, reset or clear.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="manual/img/hvnsg8s-random.png" alt="The Main Page with random depths, shapes and widths, shown as ???">
      <p><b>Roll the dice.</b> Hold an encoder for half a second and every step gets a random value of it.</p>
    </td>
    <td width="50%" valign="top">
      <img src="manual/img/hvnsg8s-settings.png" alt="The Settings Page: target, offset, trigger and polarity">
      <p><b>Gate anything.</b> Push orange for the Settings Page: the target, its offset, what starts the pattern, and the direction it moves.</p>
    </td>
  </tr>
</table>

<p align="center">
  <img src="media/destination2.gif" alt="Destination 2: three examples of a second target at its own rate, the playhead running" width="560"><br>
  <b>Destination 2.</b> A second target with its own depth, polarity and rate: a fast chop over a slow sweep, or three against four.
</p>

## Install

1. Download [`hvnsg8s.knl`](https://github.com/lessavyfav/heavens-gates/releases/latest/download/hvnsg8s.knl) (the latest build is also in this repo: [`hvnsg8s.knl`](hvnsg8s.knl)).
2. In the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/), add it under **Your plugins**, press **Review changes** and send it to the OP-1. Then press **T1** on the OP-1.
3. On a synth or drum sound, press Shift + **T4** and pick **HVNSG8S**, then play. It starts on 01 CLASS, gating the volume.

It needs an original OP-1 running hundekraft 3.3.1 or newer. It replaces the older Heaven's Gates effect and HEAVENS LFO.

## The knobs

**The Main Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Pattern | Depth | Shape | Mode |
| **Shift + turn** | Rate | Width | Rotate | Swing |
| **Push** | Step Edit Page | | | Settings Page |
| **Hold** | | Random depths | Random shapes | |
| **Shift + hold** | | Random widths | Random rotations | |

**The Settings Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Target | Offset | Trigger | Pol 1 |
| **Shift + turn** | Target 2 | Depth 2 | Rate 2 | Pol 2 |
| **Push** | Step Edit Page | | | Main Page |
| **Hold** | Random targets | Random offsets | | Random pol 1 |
| **Shift + hold** | Random targets 2 | Random depths 2 | | Random pol 2 |

Shift works held, or tap it to keep the Shift row on until you tap it again.

## Good to know

- **Rate:** synced rates follow the tempo from 1/32 to 2/1; at 1/16 a pattern lasts a bar. Past 2/1 come free rates, 0.05 to 80 Hz.
- **Mode:** NORM plays the gate as set, FLIP inverts it and HOLD keeps it open.
- **Your patterns:** edits belong to the pattern, so every sound on it plays them, and they stay on the OP-1. USER 01 to USER 10 start as 16 plain steps and work as presets on any sound.
- **Trigger:** SYNC runs on the tempo and restarts with the tape; KEY gives each voice its own pattern, started by its note; MONO restarts one pattern on every note; SHOT plays one pass.

## More

- **The manual:** the PDF is on the [Releases page](https://github.com/lessavyfav/heavens-gates/releases/latest), and the same text is in [MANUAL.md](MANUAL.md), with every pattern explained.
- **Building it, the tests and how it works:** [DEVELOPING.md](DEVELOPING.md).

## License

GPL-3.0-or-later with the OP-1 firmware permission (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). By lessavyfav. Built on hundekraft's kennel SDK. Not affiliated with Teenage Engineering or hundekraft.
