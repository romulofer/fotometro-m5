# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
"""Independent Python reference of the exposure math (docs/spec.md, section 3).

Scales are third-stop indices with exact power-of-two values:
  aperture  N   = 2^(i/6)            i = 0..30   (f/1 .. f/32)
  shutter   t   = 2^(-(i-15)/3) s    i = 0..51   (30 s .. 1/4000)
  ISO       ISO = 100 * 2^((i-12)/3) i = 0..30   (6 .. 6400)
APEX: Av + Tv = EV100 + Sv, with Av = i/3, Tv = (i-15)/3, Sv = (i-12)/3.
"""

import math

C = {"flat": 250.0, "dome": 330.0}
COUNT = {"aperture": 31, "shutter": 52, "iso": 31}


def aperture(i):
    return 2.0 ** (i / 6.0)


def shutter(i):
    return 2.0 ** (-(i - 15) / 3.0)


def iso(i):
    return 100.0 * 2.0 ** ((i - 12) / 3.0)


def aperture_index(n):
    return round(6.0 * math.log2(n))


def shutter_index(t):
    return round(-3.0 * math.log2(t)) + 15


def iso_index(v):
    return round(3.0 * math.log2(v / 100.0)) + 12


def ev100(lux, diffuser="flat", cal_ev=0.0, comp_ev=0.0):
    """EV100 corrected by calibration and compensation; None in the dark."""
    if lux <= 0:
        return None
    return math.log2(lux * 100.0 / C[diffuser]) + cal_ev - comp_ev


def solve(mode, ev, iso_i, ap_i, sh_i):
    """Returns (index, flag) for the calculated parameter of `mode`."""
    sv = (iso_i - 12) / 3.0
    av = ap_i / 3.0
    tv = (sh_i - 15) / 3.0
    last = COUNT[mode] - 1
    if ev is None:  # dark: UNDER at the limit of more exposure
        return {"shutter": (0, "under"), "aperture": (0, "under"), "iso": (last, "under")}[mode]
    if mode == "shutter":
        x, more = 3.0 * (ev + sv - av) + 15, -1  # lower index = slower = more exposure
    elif mode == "aperture":
        x, more = 3.0 * (ev + sv - tv), -1  # lower index = wider = more exposure
    else:
        x, more = 3.0 * (av + tv - ev) + 12, +1  # higher ISO = more exposure
    # Nearest index; a tie goes to the side with more exposure.
    r = math.floor(x + 0.5) if more > 0 else math.ceil(x - 0.5)
    if r < 0:
        return 0, ("over" if mode == "iso" else "under")
    if r > last:
        return last, ("under" if mode == "iso" else "over")
    return r, "none"
