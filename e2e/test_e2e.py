# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
"""End-to-end scenarios (CLAUDE.md, "E2E via serial"). Run with the
m5stickc-plus-e2e build flashed:  FOTOMETRO_PORT=/dev/ttyUSB0 pytest e2e/
"""

import time

import pytest

import reference as ref

INDEX = {"iso": ref.iso_index, "aperture": ref.aperture_index, "shutter": ref.shutter_index}
FIELD = {"iso": "iso", "aperture": "n", "shutter": "t"}


def indices(st):
    return ref.iso_index(st["iso"]), ref.aperture_index(st["n"]), ref.shutter_index(st["t"])


def check_against_reference(st, lux, comp_ev=0.0):
    mode = st["mode"]
    ev = ref.ev100(lux, st["diffuser"], 0.0, comp_ev)
    if ev is None:
        assert st["ev"] is None
    else:
        assert st["ev"] == pytest.approx(ev, abs=0.01)
    iso_i, ap_i, sh_i = indices(st)
    expected_idx, expected_flag = ref.solve(mode, ev, iso_i, ap_i, sh_i)
    assert INDEX[mode](st[FIELD[mode]]) == expected_idx
    assert st["flag"] == expected_flag


# 1. Measure with injected lux in the three modes.
@pytest.mark.parametrize("mode", ["shutter", "aperture", "iso"])
@pytest.mark.parametrize("lux", [3.0, 180.0, 2500.0, 40000.0])
def test_measure_matches_reference(dev, mode, lux):
    dev.set_mode(mode)
    st = dev.measure(lux)
    assert st["measure"] == "valid"
    check_against_reference(st, lux)


def test_sunny_16(dev):
    # EV100 = 15 with the flat diffuser; defaults ISO 400, f/8 -> 1/2000 (exact 1/2048).
    st = dev.measure(32768 * 2.5)
    assert st["ev"] == pytest.approx(15.0, abs=0.01)
    assert st["t"] == pytest.approx(ref.shutter(48), rel=1e-4)


# 2. Mode switch keeps the fixed values; the newly fixed one takes the last result.
def test_mode_switch_keeps_fixed_values(dev):
    st = dev.measure(800.0)
    assert st["mode"] == "shutter"
    iso0, n0, t0 = st["iso"], st["n"], st["t"]

    dev.press("B")
    st = dev.state()
    assert st["mode"] == "aperture"
    assert st["iso"] == pytest.approx(iso0)
    assert st["t"] == pytest.approx(t0)  # the last calculated shutter is now fixed
    check_against_reference(st, 800.0)

    dev.press("B")
    st = dev.state()
    assert st["mode"] == "iso"
    assert st["t"] == pytest.approx(t0)
    check_against_reference(st, 800.0)


# 3. Menu edits persist across a reset.
def test_settings_persist_across_reset(dev):
    dev.edit("iso", +2)          # ISO 400 -> 640
    dev.edit("diffuser", +1)     # flat -> dome
    dev.edit("brightness", +1)   # 50 % -> 75 %
    dev.edit("timeout", +1)      # 10 s -> 20 s
    dev.edit("language", +1)     # English -> Portuguese
    before = dev.state()
    assert before["iso"] == pytest.approx(ref.iso(20), rel=1e-4)
    assert before["diffuser"] == "dome"
    assert before["brightness"] == 75
    assert before["timeout"] == 20
    assert before["lang"] == "pt"

    dev.reset()
    after = dev.state()
    for key in ("iso", "n", "diffuser", "brightness", "timeout", "mode", "lang"):
        assert after[key] == before[key], key


# 4. OVER / UNDER with extreme light.
def test_over_and_under(dev):
    st = dev.measure(1e6)
    assert st["flag"] == "over"
    assert st["t"] == pytest.approx(ref.shutter(51), rel=1e-4)  # 1/4000 limit

    st = dev.measure(0.01)
    assert st["flag"] == "under"
    assert st["t"] == pytest.approx(ref.shutter(0), rel=1e-4)  # 30 s limit

    st = dev.measure(0)
    assert st["flag"] == "under"
    assert st["ev"] is None


# 5. Deep sleep after the configured timeout; never with "never".
def test_sleeps_after_default_timeout(dev):
    dev.events.clear()
    dev.press("B")  # a press restarts the inactivity timer
    start = time.monotonic()
    line, t = dev.wait_for("EVT sleep", 15.0)
    assert line, "no 'EVT sleep' within 15 s"
    assert t - start == pytest.approx(10.0, abs=1.0)


def test_never_timeout_does_not_sleep(dev):
    dev.edit("timeout", +10)  # clamps at the last option, "never"
    assert dev.state()["timeout"] == 0
    dev.events.clear()
    line, _ = dev.wait_for("EVT sleep", 15.0)
    assert line is None


# 6. Compensation of +/-1 EV moves the result the right way.
def test_compensation_direction(dev):
    lux = 640.0
    base = dev.measure(lux)
    t0 = base["t"]

    st = dev.edit("compensation", +3)  # +1 EV = more exposure = slower shutter
    assert st["comp"] == 3
    assert st["t"] == pytest.approx(2 * t0, rel=1e-3)
    check_against_reference(st, lux, comp_ev=1.0)

    st = dev.edit("compensation", -6)  # now -1 EV
    assert st["comp"] == -3
    assert st["t"] == pytest.approx(t0 / 2, rel=1e-3)
    check_against_reference(st, lux, comp_ev=-1.0)


# Regression: swapping the sensor during a measurement left the app stuck in
# "measuring" (A ignored, no deep sleep). Needs the real BH1750 connected.
def test_sensor_swap_during_measurement_restarts_it(dev):
    dev.cmd("lux real")
    dev.events.clear()
    dev.press("A")
    if dev.state()["measure"] != "measuring":
        pytest.skip("BH1750 not connected (SEM SENSOR)")
    dev.cmd("lux 1000")
    line, _ = dev.wait_for("EVT measure lux=1000", 3.0)
    assert line, "the measurement was not restarted on the new sensor"
    assert dev.state()["measure"] == "valid"


# Regression: the inactivity timeout during a menu edit dropped the edit.
def test_sleep_during_edit_keeps_the_edit(dev):
    dev.edit("timeout", -1)  # 10 s -> 5 s
    iso0 = dev.state()["iso"]
    dev.press("B", long=True)  # menu, first item (ISO in the default mode)
    dev.press("A")             # edit
    dev.press("A", times=3)    # +1 EV, left unconfirmed
    dev.events.clear()
    line, _ = dev.wait_for("EVT sleep", 8.0)
    assert line, "no 'EVT sleep' within 8 s"
    dev.reset()
    assert dev.state()["iso"] == pytest.approx(2 * iso0, rel=1e-3)


# Quick edit on the measurement screen: PWR selects, A/B step, it ends by
# itself after 4 s without buttons and the change is saved.
def test_quick_edit_without_menu(dev):
    st = dev.measure(640.0)
    iso0, t0 = st["iso"], st["t"]
    dev.press("PWR")
    assert dev.state()["focus"] == "iso"
    dev.press("A", times=3)  # +1 EV of ISO
    st = dev.state()
    assert st["iso"] == pytest.approx(2 * iso0, rel=1e-3)
    assert st["t"] == pytest.approx(t0 / 2, rel=1e-3)  # result updated at once
    assert st["measure"] == "valid"  # A did not start a measurement
    dev.press("PWR")
    assert dev.state()["focus"] == "aperture"
    dev.press("B")  # -1/3 aperture
    time.sleep(5.0)
    st = dev.state()
    assert st["focus"] is None
    dev.reset()
    after = dev.state()
    assert after["iso"] == pytest.approx(2 * iso0, rel=1e-3)
    assert after["n"] == pytest.approx(st["n"], rel=1e-3)
