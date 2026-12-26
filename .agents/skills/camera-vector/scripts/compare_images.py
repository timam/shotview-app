#!/usr/bin/env python3
"""Compare two already aligned, equally sized rendered images pixel by pixel."""

import argparse
from pathlib import Path

import cv2
import numpy as np


def load(path):
    image = cv2.imread(str(path), cv2.IMREAD_UNCHANGED)
    if image is None:
        raise ValueError(f"cannot decode {path}")
    if image.dtype != np.uint8:
        raise ValueError(f"expected an 8-bit image: {path}")
    if image.ndim == 2:
        return cv2.cvtColor(image, cv2.COLOR_GRAY2BGRA)
    if image.shape[2] == 3:
        return cv2.cvtColor(image, cv2.COLOR_BGR2BGRA)
    if image.shape[2] == 4:
        return image
    raise ValueError(f"unsupported channel count: {path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("render", type=Path)
    parser.add_argument("output", type=Path, help="new directory for comparison images")
    args = parser.parse_args()
    try:
        reference, render = load(args.reference), load(args.render)
    except ValueError as error:
        parser.error(str(error))
    if reference.shape != render.shape:
        parser.error("image dimensions differ; align the renders before comparing")
    changed = np.any(reference != render, axis=2)
    count = int(np.count_nonzero(changed))
    diff = np.zeros((*changed.shape, 4), dtype=np.uint8)
    diff[changed] = (0, 0, 255, 255)
    args.output.mkdir(parents=True, exist_ok=False)
    cv2.imwrite(str(args.output / "overlay.png"), cv2.addWeighted(reference, 0.5, render, 0.5, 0))
    cv2.imwrite(str(args.output / "difference.png"), diff)
    print(f"Different pixels: {count} / {changed.size}; exact: {'yes' if count == 0 else 'no'}")


if __name__ == "__main__":
    main()
