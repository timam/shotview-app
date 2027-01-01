#!/usr/bin/env python3
"""Render an SVG on an opaque canvas using the project's Qt SVG renderer."""

import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("svg", type=Path, nargs="?")
    parser.add_argument("output", type=Path, nargs="?")
    parser.add_argument("width", type=int, nargs="?")
    parser.add_argument("height", type=int, nargs="?")
    parser.add_argument("--background", default="#f5f5f5")
    parser.add_argument("--batch", type=Path, help="JSON list of SVG/output path pairs")
    parser.add_argument("--size", type=int, nargs=2, metavar=("WIDTH", "HEIGHT"),
                        help="shared canvas size for --batch")
    args = parser.parse_args()
    if args.batch:
        if any(value is not None for value in (args.svg, args.output, args.width, args.height)) or not args.size:
            parser.error("--batch requires --size and no positional arguments")
        try:
            entries = json.loads(args.batch.read_text())
        except (OSError, ValueError) as error:
            parser.error(f"cannot read batch manifest: {error}")
        if (not isinstance(entries, list) or not entries
                or any(not isinstance(entry, dict) or not isinstance(entry.get("svg"), str)
                       or not entry["svg"] or not isinstance(entry.get("output"), str)
                       or not entry["output"] for entry in entries)):
            parser.error("batch must be a nonempty list of objects with svg and output strings")
        jobs = [(Path(entry["svg"]), Path(entry["output"])) for entry in entries]
        width, height = args.size
    else:
        if args.size or any(value is None for value in (args.svg, args.output, args.width, args.height)):
            parser.error("provide svg output width height, or use --batch with --size")
        jobs = [(args.svg, args.output)]
        width, height = args.width, args.height
    if width <= 0 or height <= 0 or any(not svg.is_file() for svg, _ in jobs):
        parser.error("each SVG must exist and canvas dimensions must be positive")
    destinations = [output.resolve() for _, output in jobs]
    if len(set(destinations)) != len(destinations) or any(output.exists() for _, output in jobs):
        parser.error("output paths must be unique and must not already exist")
    if any(not output.parent.is_dir() for _, output in jobs):
        parser.error("each output directory must already exist")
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
            for svg, output in jobs:
                subprocess.run([str(binary), str(svg), str(output), str(width),
                                str(height), args.background], check=True, env=env)
    except (OSError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"SVG rendering failed: {error}\n")


if __name__ == "__main__":
    main()
