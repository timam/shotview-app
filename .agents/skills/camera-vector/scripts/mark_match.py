#!/usr/bin/env python3
"""Measure foreground-line intersection over union for two aligned renders."""

import argparse
from pathlib import Path

import cv2
import numpy as np

from compare_images import load


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("render", type=Path)
    parser.add_argument("--threshold", type=int, default=200,
                        help="grayscale values below this count as ink (default: 200)")
    args = parser.parse_args()
    if not 1 <= args.threshold <= 255:
        parser.error("threshold must be between 1 and 255")
    try:
        reference, render = load(args.reference), load(args.render)
    except ValueError as error:
        parser.error(str(error))
    if reference.shape != render.shape:
        parser.error("image dimensions differ; align the renders before marking")
    if np.any(reference[:, :, 3] != 255) or np.any(render[:, :, 3] != 255):
        parser.error("composite both images on the same opaque background before marking")
    ref_ink = cv2.cvtColor(reference, cv2.COLOR_BGRA2GRAY) < args.threshold
    out_ink = cv2.cvtColor(render, cv2.COLOR_BGRA2GRAY) < args.threshold
    union = int(np.count_nonzero(ref_ink | out_ink))
    if not union:
        parser.error("no ink found; check the threshold and images")
    intersection = int(np.count_nonzero(ref_ink & out_ink))
    print(f"Foreground overlap (IoU): {100 * intersection / union:.2f}%")
    print(f"Threshold: {args.threshold}; intersection: {intersection}; union: {union}")
    print("Diagnostic only: alignment, antialiasing and threshold affect this score.")


if __name__ == "__main__":
    main()
