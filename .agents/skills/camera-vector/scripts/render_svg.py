#!/usr/bin/env python3
"""Render an SVG on an opaque canvas using the project's Qt SVG renderer."""

import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("svg", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("width", type=int)
    parser.add_argument("height", type=int)
    parser.add_argument("--background", default="#f5f5f5")
    args = parser.parse_args()
    if args.output.exists():
        parser.error("output already exists")
    if not args.svg.is_file() or args.width <= 0 or args.height <= 0:
        parser.error("SVG must exist and canvas dimensions must be positive")
    try:
        flags = subprocess.run(["pkg-config", "--cflags", "--libs", "Qt6Svg", "Qt6Gui"],
                               check=True, capture_output=True, text=True)
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "render-svg"
            source = Path(__file__).with_suffix(".cpp")
            subprocess.run(["c++", "-std=c++20", str(source), "-o", str(binary),
                            *shlex.split(flags.stdout)], check=True)
            env = os.environ.copy()
            env["QT_QPA_PLATFORM"] = "offscreen"
            subprocess.run([str(binary), str(args.svg), str(args.output), str(args.width),
                            str(args.height), args.background], check=True, env=env)
    except (OSError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"SVG rendering failed: {error}\n")


if __name__ == "__main__":
    main()
