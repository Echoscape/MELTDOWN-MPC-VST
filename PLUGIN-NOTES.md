# Meltdown 2.0 (ECHOSCAPE): three-stage, band-split distortion for the MPC

**Signal flow:** input → Stage 1 → Stage 2 → Stage 3 → FX slot 1 → FX slot 2 → master compressor → output bus. Meltdown plays Thermal `.xml` presets and its own (see the top-level README for folders).

## Each stage

1. **Band:** with Band on, only the range from Band Low to Band High is processed. The lows and highs pass untouched.
   * Solo Band outputs only the processed band.
   * Refilter cuts the harmonics the distortion adds outside the band.
2. **Drive In:** sets how hard the signal hits the distortion. Auto Gain compensates the level.
3. **Type:** 34 distortion types, 17 families plus a "Hot" version of each:
   * Warm, Tube, Fuzz, Fold, Rectify, Crush, Clip, Tape, Sine, Harmonics, Ring, Dust, Octave, Sputter, Diode, Comb Burn, Squash.
   * **Heat** is the amount. Ctl 2 is Tone. Ctl 3 and Ctl 4 depend on the family, and their value text names them (e.g. "Folds 40%").
4. **Time and Feedback:** a feedback loop around the distortion, from metallic and short to echoing. FB Follow ties the feedback to the input level.
5. **Drive Out:** the level coming out of the distortion.
6. **Stage FX slot:** Bit Crush, Chorus, Compressor, Delay, Filter, Flanger, Freq Shift, Phaser or Reverb.
7. **Low Shelf / High Shelf** (±18 dB), **Side** (stereo width), **Spread** (a Haas-style widening) and **Level**.

## Master

* Two more FX slots (the same nine effects).
* A compressor.
* Input level, low and high cut, Dry/Wet and Output.
* Two drawn envelopes and two macros (on the XY pad of the PERFORM page and on Q-Links 1–2).

## PERFORM page (2.0)

Everything on it is live:

* **Three stage cards.** Each card shows:
  * the drive type's real transfer curve;
  * a heat bar showing how hard that stage is being pushed right now;
  * the type, the heat, and an on/off switch.
* **Output spectrum,** with each stage's band window marked in that stage's colour.
* **XY mixer:** X = Macro 1, Y = Macro 2.
* **Input and output meters,** and both drawn envelopes moving.

## XY pad, Q-Links and the MPC Live III touch strip

The PERFORM page's XY pad is mapped to **Q-Link 1 (X)** and **Q-Link 2 (Y)**. **Q-Link 3 is the XY Strip**: one control that moves the dot along a path (Strip Path: Diagonal, X only, Y only, Orbit, Zig-Zag), so a one-dimensional controller can play the whole pad.

**Touch strip:** press TOUCH STRIP until it shows **Q-LINK**. In that mode the strip plays the Q-Link you touched last:

* touch **Q-Link 3**, then slide the strip to sweep the XY Strip (both axes at once);
* touch **Q-Link 1** or **2**, then slide to move just X or just Y.

The XY parameters are ordinary automatable parameters, so you can also record strip moves as automation (set Record Automation to **W**), or MIDI-learn them from a controller.

## Pages

| Key | Page |
|---|---|
| F1 | PERFORM |
| F2–F4 | Stage 1–3, each with DRIVE / BAND / FX sub-tabs |
| F5 | FX SLOTS / MASTER / MOD (MOD also holds XY Strip and Strip Path) |

Q-Links on PERFORM: 1 Macro 1, 2 Macro 2, 3 XY Strip, 4 Preset, 5–7 stage heat, 8 Dry/Wet, 9–11 stage type, 12 Strip Path, 13–14 Stage 1 band, 15 FX1 Mix, 16 Output.
