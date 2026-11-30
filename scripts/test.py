#!/usr/bin/env python3
"""Run portable firmware tests using g++, clang++ or Visual Studio MSVC."""
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    build = ROOT / ".build" / "tests"
    build.mkdir(parents=True, exist_ok=True)
    include = ROOT / "firmware" / "GpsGsmTracker"
    fakes = ROOT / "tests" / "fakes"
    gps_lib = ROOT / ".build" / "sketchbook" / "libraries" / "TinyGPSPlus" / "src"
    if not (gps_lib / "TinyGPS++.cpp").is_file():
        raise SystemExit("Run python scripts/build.py --install before the tests.")
    compiler = os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
    vcvars = None
    if not compiler and os.name == "nt":
        vswhere = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / (
            "Microsoft Visual Studio/Installer/vswhere.exe")
        if not vswhere.is_file():
            raise SystemExit("Install g++, clang++ or the Visual Studio C++ tools.")
        installation = subprocess.check_output([
            str(vswhere), "-latest", "-products", "*", "-requires",
            "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property",
            "installationPath"], text=True).strip()
        if not installation:
            raise SystemExit("Visual Studio C++ tools not found.")
        vcvars = Path(installation) / "VC/Auxiliary/Build/vcvars64.bat"
    elif not compiler:
        raise SystemExit("Install a C++ compiler or set CXX.")
    for name in ("core_test", "transport_test", "gps_test"):
        source = ROOT / "tests" / f"{name}.cpp"
        binary = build / (f"{name}.exe" if os.name == "nt" else name)
        if compiler:
            extra = [f"-I{gps_lib}", "-DARDUINO=10819", str(gps_lib / "TinyGPS++.cpp")] if name == "gps_test" else []
            strict = [] if name == "gps_test" else ["-Werror"]
            subprocess.run([compiler, "-std=c++11", "-Wall", "-Wextra", *strict,
                            "-pedantic", f"-I{fakes}", f"-I{include}", *extra, str(source),
                            "-o", str(binary)], check=True)
        else:
            batch = build / f"{name}.cmd"
            extra = f'/DARDUINO=10819 /D_CRT_SECURE_NO_WARNINGS /I"{gps_lib}" "{gps_lib / "TinyGPS++.cpp"}"' if name == "gps_test" else "/WX"
            batch.write_text(
                f'@echo off\ncall "{vcvars}" >nul 2>nul\nif errorlevel 1 exit /b 1\n'
                f'cl /nologo /std:c++14 /W4 /EHsc {extra} /I"{fakes}" /I"{include}" "{source}" '
                f'/Fe:"{binary}"\n', encoding="utf-8")
            subprocess.run(["cmd.exe", "/d", "/c", str(batch)], cwd=build, check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
