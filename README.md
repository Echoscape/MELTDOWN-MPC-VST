# Meltdown by ECHOSCAPE

Meltdown: a three-stage band-split distortion (34 drive types, feedback, stage FX, tone, width, drawn envelopes and macros) that also plays Thermal presets (.xml).

![Meltdown](previews/Meltdown_PERFORM.png)

| | |
|---|---|
| ![S1_DRIVE](previews/Meltdown_S1_DRIVE.png) | ![S1_BAND](previews/Meltdown_S1_BAND.png) |
| ![S1_FX](previews/Meltdown_S1_FX.png) | ![S2_DRIVE](previews/Meltdown_S2_DRIVE.png) |
| ![S2_BAND](previews/Meltdown_S2_BAND.png) | ![S2_FX](previews/Meltdown_S2_FX.png) |
| ![S3_DRIVE](previews/Meltdown_S3_DRIVE.png) | ![S3_BAND](previews/Meltdown_S3_BAND.png) |
| ![S3_FX](previews/Meltdown_S3_FX.png) | ![FX_SLOTS](previews/Meltdown_FX_SLOTS.png) |
| ![MASTER](previews/Meltdown_MASTER.png) | ![MOD](previews/Meltdown_MOD.png) |

## Downloads (version 2.0.0)

- [`ECHOSCAPE-Meltdown-v2.0.0-MPC-Gen1.zip`](dist/ECHOSCAPE-Meltdown-v2.0.0-MPC-Gen1.zip): MPC Live, Live II, One, One+, X, X SE, Key 61/37, Force (32-bit)
- [`ECHOSCAPE-Meltdown-v2.0.0-MPC-Gen2.zip`](dist/ECHOSCAPE-Meltdown-v2.0.0-MPC-Gen2.zip): MPC Live III, MPC XL and later (64-bit); effects also load on the MPC Sample
- [`ECHOSCAPE-Meltdown-v2.0.0-Windows-CLAP.zip`](dist/ECHOSCAPE-Meltdown-v2.0.0-Windows-CLAP.zip): Windows 64-bit CLAP
- [`ECHOSCAPE-Meltdown-v2.0.0-Windows-VST3.zip`](dist/ECHOSCAPE-Meltdown-v2.0.0-Windows-VST3.zip): Windows 64-bit VST3

The same zips can be attached to a GitHub release.


## Meltdown Classic (version 1.2.0)

The original Meltdown, kept as its own plugin with the v1.2 skin:

![Meltdown Classic](previews/MeltdownClassic_PERFORM.png)

- [`ECHOSCAPE-Meltdown-Classic-v1.2.0-MPC-Gen1.zip`](dist/classic/ECHOSCAPE-Meltdown-Classic-v1.2.0-MPC-Gen1.zip)
- [`ECHOSCAPE-Meltdown-Classic-v1.2.0-MPC-Gen2.zip`](dist/classic/ECHOSCAPE-Meltdown-Classic-v1.2.0-MPC-Gen2.zip)
- [`ECHOSCAPE-Meltdown-Classic-v1.2.0-Windows-CLAP.zip`](dist/classic/ECHOSCAPE-Meltdown-Classic-v1.2.0-Windows-CLAP.zip)
- [`ECHOSCAPE-Meltdown-Classic-v1.2.0-Windows-VST3.zip`](dist/classic/ECHOSCAPE-Meltdown-Classic-v1.2.0-Windows-VST3.zip)

## Install on the MPC

Needs MPC OS 3.10.1 or later with External Plugin Support turned on:
Preferences > Enhancements (Beta) > Enable Enhancements and External Plugin Support.

  1. Unzip.
  2. Copy the folder "ECHOSCAPE - VST - Meltdown" into a folder named "VST2 Plugins"
     at the top of your MPC's drive (internal drive, SD card or USB stick). Create the folder if needed.
  3. Restart the MPC, then load Meltdown as an insert effect.

Each zip also has an INSTALL.txt.

## Source

Full MPC Plugin SDK project: `src/` (engine and plugin), `skin/` (skin builder), `skins/` (built skin), `ui.json`, `plugin.json`, plus the original notes in `PLUGIN-NOTES.md`. Build with `python3 tools/build.py "plugins/Meltdown" --target all` from the SDK.

*Screens above are rendered with the MPC Plugin SDK previewer; XY pads and live meters are drawn by the MPC itself.*

---
ECHOSCAPE · [thumpermusic.us](https://www.thumpermusic.us) · [Bandcamp](https://thumper1.bandcamp.com/) · [Ko-fi](https://ko-fi.com/jamiestarrmusic)
