#!/usr/bin/env python3
"""Install pinned Arduino dependencies and compile both supported boards."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def cli_path():
    configured = os.environ.get("ARDUINO_CLI") or shutil.which("arduino-cli")
    if configured:
        return configured
    candidate = Path(os.environ.get("LOCALAPPDATA", "")) / (
        "Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe"
    )
    if candidate.is_file():
        return str(candidate)
    raise SystemExit("Install arduino-cli or set the ARDUINO_CLI environment variable.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true", help="Install pinned core/libraries")
    args = parser.parse_args()
    build = ROOT / ".build"
    build.mkdir(exist_ok=True)
    config = build / "arduino-cli.yaml"
    # JSON is also valid YAML. All toolchain files stay inside the ignored .build.
    config.write_text(json.dumps({"directories": {
        "data": str(build / "arduino-data"),
        "downloads": str(build / "downloads"),
        "user": str(build / "sketchbook"),
    }}), encoding="utf-8")
    cli = [cli_path(), "--config-file", str(config)]

    def run(*command):
        subprocess.run([*cli, *command], cwd=ROOT, check=True)

    if args.install:
        run("core", "update-index")
        run("core", "install", "arduino:avr@1.8.6")
        run("lib", "update-index")
        run("lib", "install", "Adafruit FONA Library@1.3.13",
            "PubSubClient@2.8", "TinyGPSPlus@1.0.3")
    for name, fqbn in (("uno", "arduino:avr:uno"),
                       ("mega2560", "arduino:avr:mega:cpu=atmega2560")):
        run("compile", "--fqbn", fqbn, "--warnings", "all",
            "--build-path", str(build / name),
            "--export-binaries", "--output-dir", str(build / "bin" / name),
            str(ROOT / "firmware" / "GpsGsmTracker"))


if __name__ == "__main__":
    main()
