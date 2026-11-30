#!/usr/bin/env python3
"""Generate original SVG diagrams. Add --png to render with Chrome/Chromium."""
import argparse
from html import escape
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / "docs" / "images"
INK, PANEL, LINE = "#101e31", "#162940", "#31506a"
WHITE, MUTED, MINT, AMBER = "#f0f7fc", "#a7bfd2", "#67e8c4", "#ffcc83"


def text(x, y, value, size=20, color=WHITE, weight=400):
    return (f'<text x="{x}" y="{y}" font-family="Segoe UI,Arial,sans-serif" '
            f'font-size="{size}" font-weight="{weight}" fill="{color}">{escape(value)}</text>')


def rect(x, y, w, h, fill=PANEL, stroke=LINE, radius=20):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" '
            f'fill="{fill}" stroke="{stroke}"/>')


def line(x1, y1, x2, y2, color=MINT, arrow=False, dashed=False):
    marker = ' marker-end="url(#arrow)"' if arrow else ""
    dash = ' stroke-dasharray="8 7"' if dashed else ""
    return (f'<path d="M{x1} {y1} L{x2} {y2}" fill="none" stroke="{color}" '
            f'stroke-width="3"{marker}{dash}/>')


def svg(width, height, title, content):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
            f'viewBox="0 0 {width} {height}" role="img" aria-labelledby="title">'
            f'<title id="title">{escape(title)}</title>'
            '<defs><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" '
            'markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
            f'<path d="M0 0 L10 5 L0 10z" fill="{MINT}"/></marker></defs>'
            f'<rect width="{width}" height="{height}" fill="{INK}"/>'
            + "".join(content) + '</svg>')


def overview():
    c = [text(70, 65, "GPS / GSM / MQTT", 22, MINT, 700),
         text(70, 150, "From satellites to MQTT.", 58, WHITE, 700),
         text(70, 198, "Arduino firmware for cellular location telemetry and remote LED control.", 23, MUTED),
         rect(1080, 40, 250, 48, "#1d3d43", "#367a71", 24),
         text(1107, 71, "OPEN SOURCE / MIT", 17, MINT, 700)]
    cards = [("01 / GNSS", "Read the position", "NMEA RMC + GGA", "Fresh fixes only"),
             ("02 / ARDUINO", "Validate + encode", "Uno R3 / Mega 2560", "Bounded JSON payload"),
             ("03 / GSM + GPRS", "Send over cellular", "FONA-compatible modem", "Reconnect with backoff"),
             ("04 / MQTT", "Publish + control", "Per-device topics", "LED command + state")]
    for i, (tag, title, a, b) in enumerate(cards):
        x = 70 + i * 322
        c += [rect(x, 270, 285, 225), text(x + 23, 309, tag, 17, MINT, 700),
              text(x + 23, 363, title, 25, WHITE, 600),
              text(x + 23, 412, a, 17, MUTED), text(x + 23, 446, b, 17, MUTED)]
        if i < 3:
            c.append(line(x + 291, 380, x + 315, 380, arrow=True))
    c += [line(70, 550, 1320, 550, LINE),
          text(70, 593, "REAL FIRMWARE. CLEAR WIRING. REPRODUCIBLE BUILDS.", 18, WHITE, 600),
          text(70, 628, "Concept diagram / hardware field testing pending", 17, MUTED)]
    return svg(1400, 670, "GPS to Arduino to GSM to MQTT project architecture", c)


def wiring():
    c = [text(65, 62, "WIRING / SIGNAL DIRECTION", 21, MINT, 700),
         text(65, 120, "Two boards. Separate serial plans.", 43, WHITE, 700),
         text(65, 159, "Connect TX to RX. Power and voltage levels depend on your actual module.", 21, MUTED)]
    for top, board, gpsrx, modemrx, modemtx, note in (
            (200, "MEGA 2560", "D19 / RX1", "D17 / RX2", "D16 / TX2", "USB debug: 115200 baud / recommended target"),
            (580, "UNO R3", "D0 / RX0", "D10 / RX", "D11 / TX", "GPS uses UART0 / isolate USB-UART TX / no application logs")):
        c += [rect(45, top, 1410, 345, "#122338"),
              text(75, top + 42, board, 25, WHITE, 700),
              text(340, top + 41, note, 18, MUTED),
              rect(80, top + 100, 210, 160),
              text(104, top + 142, "NMEA GPS", 24, WHITE, 600),
              text(104, top + 180, "TX output", 19, MINT),
              text(104, top + 215, "RX not connected", 16, MUTED),
              rect(570, top + 80, 360, 200, "#17413e", "#3e8175"),
              text(598, top + 119, "ARDUINO", 24, WHITE, 700),
              text(598, top + 164, "GPS: " + gpsrx, 20, MINT),
              text(598, top + 202, "MODEM: " + modemrx, 20, MINT),
              text(598, top + 240, "MODEM: " + modemtx, 20, MINT),
              rect(1210, top + 100, 210, 160),
              text(1232, top + 142, "GSM MODEM", 22, WHITE, 600),
              text(1232, top + 185, "RX / TX / RST", 18, MUTED),
              text(1232, top + 221, "Own power supply", 16, AMBER),
              line(295, top + 175, 562, top + 175, arrow=True),
              text(326, top + 158, "GPS TX -> Arduino RX", 17, MINT),
              line(938, top + 135, 1202, top + 135, arrow=True),
              text(960, top + 118, modemtx + " -> RX", 17, MINT),
              line(1202, top + 197, 938, top + 197, arrow=True),
              text(960, top + 181, modemrx + " <- TX", 17, MINT),
              line(938, top + 252, 1202, top + 252, dashed=True),
              text(1006, top + 237, "D4 -> RST", 17, AMBER),
              line(185, top + 260, 185, top + 305, MUTED),
              line(185, top + 305, 1315, top + 305, MUTED),
              line(750, top + 280, 750, top + 305, MUTED),
              line(1315, top + 260, 1315, top + 305, MUTED),
              rect(626, top + 290, 248, 33, "#122338", "#122338", 0),
              text(652, top + 313, "COMMON GROUND", 18, MUTED, 600)]
    c += [text(65, 972, "Vio is a logic reference, not VBAT. Follow the modem/GPS vendor power guide.", 21, AMBER),
          text(65, 1012, "Uno: disconnect GPS TX from D0 while uploading. Signal diagram, not a breadboard photo.", 19, MUTED)]
    return svg(1500, 1050, "Mega and Uno signal wiring, reset and common ground", c)


def lifecycle():
    c = [text(65, 62, "CONNECTION LIFECYCLE", 21, MINT, 700),
         text(65, 121, "Recover, reconnect, wait for a fresh fix.", 42, WHITE, 700)]
    cards = [("01", "MODEM", "Reset + initialize"), ("02", "REGISTER", "Home or roaming"),
             ("03", "GPRS", "Apply APN + attach"), ("04", "MQTT", "Connect + subscribe"),
             ("05", "ONLINE", "Telemetry + LED")]
    for i, (n, name, desc) in enumerate(cards):
        x = 65 + i * 283
        c += [rect(x, 198, 245, 158), text(x + 22, 231, n, 16, MINT, 700),
              text(x + 22, 278, name, 27, WHITE, 700),
              text(x + 22, 322, desc, 17, MUTED)]
        if i < 4:
            c.append(line(x + 251, 277, x + 275, 277, arrow=True))
    c += [rect(470, 420, 550, 98, "#3b3030", "#705348"),
          text(500, 458, "ON FAILURE / CLOSE TCP + RETRY", 22, AMBER, 700),
          text(500, 492, "2 -> 4 -> 8 -> 16 -> 32 -> 60 seconds", 21, WHITE),
          line(1319, 365, 1319, 468, AMBER, dashed=True),
          line(1319, 468, 1032, 468, AMBER, dashed=True),
          line(457, 468, 187, 468, MINT),
          line(187, 468, 187, 366, arrow=True),
          text(65, 578, "State scheduling is cooperative. Library AT/TCP calls remain synchronous.", 21, MUTED),
          text(65, 614, "Registration timeout: 90 s / fresh fix age limit: 5 s / default publish interval: 10 s", 19, MUTED)]
    return svg(1500, 650, "Tracker state machine and exponential reconnection backoff", c)


def chrome_path():
    candidates = [os.environ.get("CHROME_BIN"), shutil.which("google-chrome"),
                  shutil.which("chromium"), shutil.which("chromium-browser")]
    for root in (os.environ.get("ProgramFiles"), os.environ.get("ProgramFiles(x86)"),
                 os.environ.get("LOCALAPPDATA")):
        if root:
            candidates.append(str(Path(root) / "Google/Chrome/Application/chrome.exe"))
    return next((p for p in candidates if p and Path(p).is_file()), None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--png", action="store_true")
    args = parser.parse_args()
    DEST.mkdir(parents=True, exist_ok=True)
    images = {"overview": (overview(), 1400, 670), "wiring": (wiring(), 1500, 1050),
              "lifecycle": (lifecycle(), 1500, 650)}
    for name, (content, _, _) in images.items():
        (DEST / f"{name}.svg").write_text(content, encoding="utf-8")
    if args.png:
        chrome = chrome_path()
        if not chrome:
            raise SystemExit("Set CHROME_BIN to a Chrome/Chromium executable for PNG rendering.")
        build = ROOT / ".build"
        build.mkdir(exist_ok=True)
        for name, (_, width, height) in images.items():
            with tempfile.TemporaryDirectory(prefix="diagram-", dir=build) as profile:
                result = subprocess.run([
                    chrome, "--headless=new", "--disable-gpu", "--no-first-run",
                    "--no-default-browser-check", "--hide-scrollbars",
                    "--force-device-scale-factor=1", f"--user-data-dir={profile}",
                    f"--window-size={width},{height}", "--virtual-time-budget=1000",
                    f"--screenshot={DEST / (name + '.png')}",
                    (DEST / f"{name}.svg").as_uri(),
                ], capture_output=True, timeout=45)
                if result.returncode or not (DEST / f"{name}.png").is_file():
                    raise SystemExit(result.stderr.decode(errors="replace"))
    print("Generated " + ", ".join(images) + (" (SVG + PNG)" if args.png else " (SVG)"))


if __name__ == "__main__":
    main()
