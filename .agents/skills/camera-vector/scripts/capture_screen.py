#!/usr/bin/env python3
"""Save a macOS primary-display screenshot for camera-reference analysis."""

import argparse
from pathlib import Path
import subprocess
import sys


def capture(output):
    if sys.platform != "darwin":
        raise ValueError("primary-display capture requires macOS")
    if output.suffix.lower() != ".png":
        raise ValueError("output must be a PNG file")
    try:
        with output.open("xb"):
            pass
    except FileExistsError as error:
        raise ValueError("output already exists; choose a new path") from error
    except OSError as error:
        raise ValueError(f"cannot create output: {error}") from error
    try:
        result = subprocess.run(
            ["/usr/sbin/screencapture", "-x", "-D", "1", str(output)],
            capture_output=True, text=True, timeout=30,
        )
        if result.returncode != 0:
            raise ValueError(result.stderr.strip() or "macOS screen capture failed")
        with output.open("rb") as image:
            if image.read(8) != b"\x89PNG\r\n\x1a\n":
                raise ValueError("screen capture did not produce a PNG")
    except (OSError, subprocess.TimeoutExpired, ValueError) as error:
        output.unlink(missing_ok=True)
        raise ValueError(f"capture failed: {error}") from error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new PNG path; may contain screen content")
    args = parser.parse_args()
    try:
        capture(args.output)
    except ValueError as error:
        parser.error(str(error))
    print(f"Saved primary-display screenshot: {args.output}")


if __name__ == "__main__":
    main()
