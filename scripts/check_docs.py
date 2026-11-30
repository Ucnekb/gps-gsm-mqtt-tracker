#!/usr/bin/env python3
"""Check repository Markdown links and generated diagram formats."""
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]


def main():
    markdown = [ROOT / "README.md", ROOT / "SECURITY.md", *sorted((ROOT / "docs").glob("*.md"))]
    for path in markdown:
        content = path.read_text(encoding="utf-8")
        for target in re.findall(r"\]\(([^)]+)\)", content):
            if target.startswith(("https://", "http://", "#", "mailto:")):
                continue
            target = target.split("#", 1)[0]
            assert (path.parent / target).is_file(), f"Broken link in {path.name}: {target}"
    for name, expected in (("overview", (1400, 670)), ("wiring", (1500, 1050)),
                           ("lifecycle", (1500, 650))):
        image = ROOT / "docs" / "images" / name
        ET.parse(image.with_suffix(".svg"))
        png = image.with_suffix(".png").read_bytes()
        assert png[:8] == b"\x89PNG\r\n\x1a\n", f"Invalid PNG: {name}"
        assert struct.unpack(">II", png[16:24]) == expected, f"Unexpected size: {name}"
    print("PASS: local Markdown links, SVG XML and PNG signatures/dimensions")


if __name__ == "__main__":
    main()
