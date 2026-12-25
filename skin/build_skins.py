#!/usr/bin/env python3
"""build_skins.py - Meltdown 2.0 touch UI ("MOLTEN GRID" theme) -> ../skins/

  F1 PERFORM  hand-made, everything live:
              * three stage cards: the drive type's real transfer curve, a heat bar showing how hard
                that stage is being pushed right now, type, heat and an on/off switch
              * output spectrum with each stage's band window marked in its colour
              * the XY mixer (X = Macro 1, Y = Macro 2), input/output meters, both envelopes moving,
                and the XY Strip (one control that steers the dot: touch strip / Q-Link 3)
  F2-F4       STAGE 1-3 (DRIVE / BAND / FX)      F5 FX SLOTS / MASTER / MOD

Usage (after a native build so build/params.json exists):
    python3 skin/build_skins.py --sdk /path/to/mpc-plugin-builder-sdk
"""
import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import neonkit as nk  # noqa: E402

STAGE_COL = [nk.ORANGE, nk.PINK, nk.YELLOW]
HOT = [nk.PURPLE, nk.PINK, nk.ORANGE, nk.YELLOW]


def stage_pages(n):
    s = "S%d " % n
    return [
        ("S%d DRIVE" % n, [s + x for x in ["On", "Type", "Heat", "Ctl 2", "Ctl 3", "Ctl 4", "Drive In", "Auto Gain", "Drive Out",
                                           "Time", "Time Sync", "Feedback", "FB Follow", "FB Release", "Level"]]),
        ("S%d BAND" % n, [s + x for x in ["Band", "Band Low", "Band High", "Solo Band", "Refilter", "Low Shelf", "High Shelf", "Side", "Spread", "Level"]]),
        ("S%d FX" % n, [s + "FX " + x for x in ["Type", "A", "B", "C", "D", "E", "Mix", "Level"]]),
    ]


PAGES = stage_pages(1) + stage_pages(2) + stage_pages(3) + [
    ("FX SLOTS", ["FX1 Type", "FX1 A", "FX1 B", "FX1 C", "FX1 D", "FX1 E", "FX1 Mix", "FX1 Level",
                  "FX2 Type", "FX2 A", "FX2 B", "FX2 C", "FX2 D", "FX2 E", "FX2 Mix", "FX2 Level"]),
    ("MASTER", ["Comp", "Comp Thresh", "Comp Ratio", "Comp Attack", "Comp Release", "Comp Makeup", "Comp Mix", "Input",
                "Low Cut", "High Cut", "Dry/Wet", "Level", "Output"]),
    ("MOD", ["Macro 1", "Macro 2", "XY Strip", "Strip Path", "Env 1 Rate", "Env 1 Sync", "Env 1 Human", "Env 2 Rate", "Env 2 Sync",
             "Env 2 Human", "Preset", "Folder", "Output"]),
]
FN = {"FX SLOTS": (4, 0), "MASTER": (4, 1), "MOD": (4, 2)}
for n in (1, 2, 3):
    for k, sub in enumerate(("DRIVE", "BAND", "FX")):
        FN["S%d %s" % (n, sub)] = (n, k)
DYNAMIC = {"Preset", "Folder"}
BIPOLAR = tuple("S%d %s" % (n, x) for n in (1, 2, 3) for x in ("Low Shelf", "High Shelf", "Drive In", "Drive Out", "Side"))
QLINKS = ["Macro 1", "Macro 2", "XY Strip", "Preset", "S1 Heat", "S2 Heat", "S3 Heat", "Dry/Wet",
          "S1 Type", "S2 Type", "S3 Type", "Strip Path", "S1 Band Low", "S1 Band High", "FX1 Mix", "Output"]
THEME = {"kit": "mpc-red", "accent": "ffff8c1e", "background": "ff06050c", "text": "fffff1e6", "muted": "ffe0a890"}

# layout
CARD_X, CARD_W, CARD_Y, CARD_H = 14, 240, 70, 286
SPEC_X, SPEC_Y, SPEC_W, SPEC_H = 14, 364, 744, 178
BARS_X, BARS_Y, BARS_W, BARS_H = 34, 396, 704, 124
XY_X, XY_Y, XY_S = 790, 70, 410
MET_X, MET_Y, MET_W, MET_H = 1214, 70, 26, 410
HEAT_STEPS, METER_STEPS, SPEC_STEPS, ENV_STEPS, BAND_POS = 12, 16, 12, 16, 24


def card_x(i):
    return CARD_X + i * (CARD_W + 10)


def marker_boxes():
    return [(int(BARS_X + (k / (BAND_POS - 1)) * BARS_W) - 8, BARS_Y - 14, 16, BARS_H + 14) for k in range(BAND_POS)]


def perform(P):
    c = []
    c.append(nk.value("preset", P("Preset"), 300, 8, 640, 30, 26, nk.WHITE, "left verticallyCentred"))
    c.append(nk.value("folder", P("Folder"), 300, 38, 640, 22, 17, nk.ORANGE, "left verticallyCentred"))
    for i in range(3):
        x, s, col = card_x(i), "S%d " % (i + 1), STAGE_COL[i]
        c.append(nk.toggle("on %d" % i, P(s + "On"), "st%d_on.png" % (i + 1), "st%d_off.png" % (i + 1), x + 132, CARD_Y + 4, 104, 42))
        c += nk.film_strip("curve %d" % i, "curve%d_" % (i + 1), P("Vis Type %d" % (i + 1)), 35, x + 12, CARD_Y + 50, 216, 118, first=1)
        c += nk.film_strip("heat %d" % i, "heat", P("Vis Heat %d" % (i + 1)), HEAT_STEPS, x + 10, CARD_Y + 172, 220, 26)
        c.append(nk.value("type %d" % i, P(s + "Type"), x + 12, CARD_Y + 204, 216, 32, 24, nk.WHITE, "left verticallyCentred"))
        c.append(nk.text("heat cap %d" % i, "HEAT", x + 12, CARD_Y + 240, 70, 36, 16, col))
        c.append(nk.value("heat %d" % i, P(s + "Heat"), x + 70, CARD_Y + 240, 158, 36, 28, nk.WHITE, "right verticallyCentred"))
    for b in range(12):
        bw = BARS_W / 12
        c += nk.film_strip("spec %d" % b, "spec", P("Vis Spec %d" % (b + 1)), SPEC_STEPS, int(BARS_X + b * bw + 3), BARS_Y, int(bw - 6), BARS_H)
    boxes = marker_boxes()
    for i in range(3):
        c += nk.marker_strip("lo %d" % i, "mk_lo%d.png" % (i + 1), P("Vis Lo %d" % (i + 1)), BAND_POS + 1, boxes)
        c += nk.marker_strip("hi %d" % i, "mk_hi%d.png" % (i + 1), P("Vis Hi %d" % (i + 1)), BAND_POS + 1, boxes)
    c += nk.xy_block(P, [nk.ORANGE, nk.PINK, nk.YELLOW, nk.PURPLE])
    c.append(nk.text("hint2", "Q5-7 STAGE HEAT   Q8 DRY/WET", 14, 584, 400, 30, 13, (255, 200, 170)))
    return c


def make_images(out):
    from PIL import Image
    curves = json.load(open(os.path.join(HERE, "heat_curves.json")))

    def warp(x, y):                                   # the grid melts downward, faster in the middle
        cx = x / nk.W
        drip = 46 * math.sin(cx * math.pi * 3.0 + 0.6) ** 2 * (max(0.0, y) / nk.H) ** 1.6
        well = 60 * math.exp(-((x - 990) ** 2 + (y - 270) ** 2) / (2 * 190 ** 2))
        return (x + 0.04 * (x - 990) * well / 60, y + drip + well * 0.5)
    bg = nk.background(warp, HOT, seed=11, step=32)
    nk.logo(bg, (18, -4), "MELTDOWN", 54, (nk.PINK, nk.ORANGE))
    nk.split_text(bg, (1262, 14), "ECHOSCAPE  2.0", 16, nk.ORANGE, anchor="ra")
    for i in range(3):
        x = card_x(i)
        nk.panel(bg, (x, CARD_Y, x + CARD_W, CARD_Y + CARD_H), STAGE_COL[i], title="STAGE %d" % (i + 1), title_size=20)
        nk.panel(bg, (x + 10, CARD_Y + 48, x + CARD_W - 10, CARD_Y + 170), (70, 50, 90), fill_alpha=230, radius=8, width=1)
        nk.split_text(bg, (x + CARD_W // 2, CARD_Y + 110), "BYPASSED", 18, (90, 70, 110), anchor="mm", split=0)
    nk.panel(bg, (SPEC_X, SPEC_Y, SPEC_X + SPEC_W, SPEC_Y + SPEC_H), nk.PURPLE, title="OUTPUT SPECTRUM  +  STAGE BANDS", title_size=16)
    for hz, lab in [(40, "40"), (100, "100"), (300, "300"), (1000, "1k"), (3000, "3k"), (10000, "10k")]:
        t = math.log(hz / 40) / math.log(250)
        nk.split_text(bg, (int(BARS_X + t * BARS_W), SPEC_Y + SPEC_H - 8), lab, 12, (170, 150, 200), anchor="mb", split=0)
    nk.xy_block_images(out, bg, [nk.ORANGE, nk.PINK, nk.YELLOW, nk.PURPLE])
    nk.save(bg, out, "bg_perform.png")

    pages = nk.background(warp, [nk.PURPLE, nk.PINK, nk.ORANGE], seed=12, step=40, glitch=8, darken=190)
    nk.logo(pages, (1040, -6), "MELTDOWN", 36, (nk.PINK, nk.ORANGE))
    nk.save(pages, out, "bg_pages.png")

    for i in range(3):
        nk.pill(out, "st%d_on.png" % (i + 1), 104, 42, STAGE_COL[i], "ON", True, 18)
        nk.pill(out, "st%d_off.png" % (i + 1), 104, 42, STAGE_COL[i], "OFF", False, 18)
        for t in range(34):
            col = nk.mix(STAGE_COL[i], nk.WHITE, 0.25) if t >= 17 else STAGE_COL[i]
            nk.save(nk.curve_frame(216, 118, curves[t], col), out, "curve%d_%02d.png" % (i + 1, t + 1))
        nk.marker(out, "mk_lo%d.png" % (i + 1), 16, BARS_H + 14, STAGE_COL[i], "right")
        nk.marker(out, "mk_hi%d.png" % (i + 1), 16, BARS_H + 14, STAGE_COL[i], "left")
    nk.hbar_frames(out, "heat", HEAT_STEPS, 220, 26, [nk.PURPLE, nk.PINK, nk.ORANGE, nk.YELLOW, nk.WHITE], segs=22)
    nk.bar_frames(out, "spec", SPEC_STEPS, int(BARS_W / 12 - 6), BARS_H, [nk.PURPLE, nk.PINK, nk.ORANGE, nk.YELLOW], segs=11, gap=3)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sdk", required=True, help="path to the MPC plugin builder SDK")
    ap.add_argument("--basic", action="store_true", help="generated pages only (fallback if the MPC rejects PERFORM)")
    ap.add_argument("--out", default=None)
    ap.add_argument("--preview", default=None, help="also write a PNG preview of PERFORM here")
    a = ap.parse_args()
    custom = [dict(name="PERFORM", key=0, sub=0, build=perform, qlinks=QLINKS)]
    dest = nk.build(PROJECT, a.sdk, PAGES, FN, custom, THEME, make_images, DYNAMIC, BIPOLAR, out=a.out, basic=a.basic)
    if a.preview and not a.basic:
        nk.preview(dest, "PERFORM", a.preview)


if __name__ == "__main__":
    main()
