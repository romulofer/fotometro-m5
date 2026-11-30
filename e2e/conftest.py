# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
"""E2E fixtures: talk to a Stick running the m5stickc-plus-e2e build.

Set FOTOMETRO_PORT (e.g. /dev/ttyUSB0). Without it, or if the port does not
exist, every test is skipped instead of failing.
"""

import json
import os
import time

import pytest

try:
    import serial
except ImportError:  # pragma: no cover
    serial = None

BAUD = 115200
BOOT_TIMEOUT_S = 8.0
REPLY_TIMEOUT_S = 3.0

# Menu items, in order (lib/app/app.h MenuItem).
MENU = {
    "iso": 0,
    "aperture": 1,
    "shutter": 2,
    "compensation": 3,
    "diffuser": 4,
    "calibration": 5,
    "timeout": 6,
    "brightness": 7,
    "language": 8,
}


class Device:
    def __init__(self, port):
        self.ser = serial.Serial()
        self.ser.port = port
        self.ser.baudrate = BAUD
        self.ser.timeout = 0.05
        # Keep EN (RTS) and GPIO0 (DTR) released when the port opens.
        self.ser.dtr = False
        self.ser.rts = False
        self.ser.open()
        self.events = []  # (monotonic time, line)

    def close(self):
        self.ser.close()

    # ---- low level ----

    def _readline(self, deadline):
        buf = b""
        while time.monotonic() < deadline:
            chunk = self.ser.readline()
            if chunk:
                buf += chunk
                if buf.endswith(b"\n"):
                    line = buf.decode(errors="replace").strip()
                    if line.startswith("EVT"):
                        self.events.append((time.monotonic(), line))
                    return line
        return None

    def wait_for(self, prefix, timeout):
        """Waits for a line starting with `prefix`; returns (line, time) or (None, None)."""
        for t, line in self.events:
            if line.startswith(prefix):
                self.events.remove((t, line))
                return line, t
        deadline = time.monotonic() + timeout
        while True:
            line = self._readline(deadline)
            if line is None:
                return None, None
            if line.startswith(prefix):
                if line.startswith("EVT"):
                    t, _ = self.events.pop()
                    return line, t
                return line, time.monotonic()

    def send(self, line):
        self.ser.write((line + "\n").encode())
        self.ser.flush()

    def cmd(self, line):
        self.send(line)
        deadline = time.monotonic() + REPLY_TIMEOUT_S
        while True:
            reply = self._readline(deadline)
            if reply is None:
                raise AssertionError(
                    f"no reply to {line!r}: is the m5stickc-plus-e2e build flashed?")
            if reply == "OK":
                return
            if reply.startswith("ERR"):
                raise AssertionError(f"{line!r} -> {reply}")

    # ---- high level ----

    def reset(self):
        """Hardware reset through RTS (EN); also wakes the chip from deep sleep."""
        self.ser.reset_input_buffer()
        self.events.clear()
        self.ser.rts = True
        time.sleep(0.1)
        self.ser.rts = False
        line, _ = self.wait_for("EVT boot", BOOT_TIMEOUT_S)
        assert line, "device did not boot (no 'EVT boot')"

    def state(self):
        self.send("state?")
        deadline = time.monotonic() + REPLY_TIMEOUT_S
        while True:
            line = self._readline(deadline)
            if line is None:
                raise AssertionError(
                    "no reply to 'state?': is the m5stickc-plus-e2e build flashed?")
            if line.startswith("{"):
                return json.loads(line)

    def press(self, button, long=False, times=1):
        for _ in range(times):
            self.cmd(f"{'long' if long else 'press'} {button}")

    def measure(self, lux):
        self.cmd(f"lux {lux}")
        self.events.clear()
        self.press("A")
        line, _ = self.wait_for("EVT measure", REPLY_TIMEOUT_S)
        assert line, "no 'EVT measure' after press A"
        return self.state()

    def set_mode(self, mode):
        for _ in range(3):
            if self.state()["mode"] == mode:
                return
            self.press("B")
        raise AssertionError(f"could not reach mode {mode}")

    def edit(self, item, steps):
        """Opens the menu, edits `item` by `steps` (+ = A, - = PWR), confirms and leaves."""
        self.press("B", long=True)
        self.press("B", times=MENU[item])
        self.press("A")
        if steps > 0:
            self.press("A", times=steps)
        elif steps < 0:
            self.press("PWR", times=-steps)
        self.press("B", long=True)  # confirm and leave the menu
        st = self.state()
        assert st["screen"] == "measure" and not st["editing"]
        return st


@pytest.fixture(scope="session")
def device_port():
    port = os.environ.get("FOTOMETRO_PORT")
    if serial is None:
        pytest.skip("pyserial not installed")
    if not port:
        pytest.skip("FOTOMETRO_PORT not set (no device connected)")
    if not os.path.exists(port):
        pytest.skip(f"{port} not found (no device connected)")
    return port


@pytest.fixture(scope="session")
def session_device(device_port):
    d = Device(device_port)
    yield d
    try:
        d.reset()
        d.cmd("reset-settings")
    finally:
        d.close()


@pytest.fixture
def dev(session_device):
    """Freshly reset device with default settings."""
    session_device.reset()
    session_device.cmd("reset-settings")
    return session_device
