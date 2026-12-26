#!/usr/bin/env python3
"""Estimate concentric circle measurements from an aligned opaque reference image."""

import argparse
import json
from pathlib import Path

import cv2
import numpy as np
from scipy.optimize import least_squares


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--center", type=float, nargs=2, required=True, metavar=("X", "Y"))
    parser.add_argument("--radii", type=float, nargs="+", required=True)
    parser.add_argument("--region", type=int, nargs=4, required=True, metavar=("X", "Y", "WIDTH", "HEIGHT"))
    parser.add_argument("--width", type=float, default=5)
    parser.add_argument("--background", type=float, default=245)
    parser.add_argument("--ink", type=float, default=23)
    args = parser.parse_args()
    image = cv2.imread(str(args.image), cv2.IMREAD_GRAYSCALE)
    if image is None:
        parser.error("cannot decode reference image")
    x0, y0, w, h = args.region
    if (x0 < 0 or y0 < 0 or w <= 0 or h <= 0 or x0+w > image.shape[1]
            or y0+h > image.shape[0] or args.width <= 0 or args.width >= 15
            or min(args.radii) <= 8 or args.background <= args.ink):
        parser.error("invalid region, radii, width, or grayscale levels")
    y, x = np.mgrid[y0:y0+h, x0:x0+w].astype(float)
    distance = np.hypot(x - args.center[0], y - args.center[1])
    selected = np.logical_or.reduce([abs(distance - radius) < 10 for radius in args.radii])
    if not np.any(selected):
        parser.error("region does not intersect the candidate circles")
    x, y = x[selected], y[selected]
    target = np.clip((args.background - image[y0:y0+h, x0:x0+w][selected].astype(float))
                     / (args.background - args.ink), 0, 1)
    count = len(args.radii)
    initial = [*args.center, *args.radii, *([args.width] * count)]
    lower = [args.center[0] - 8, args.center[1] - 8, *[r - 8 for r in args.radii], *([0.5] * count)]
    upper = [args.center[0] + 8, args.center[1] + 8, *[r + 8 for r in args.radii], *([15] * count)]

    def residual(values):
        distance = np.hypot(x-values[0], y-values[1])
        coverage = [np.clip(width/2 + 0.5 - np.abs(distance-radius), 0, 1)
                    for radius, width in zip(values[2:2+count], values[2+count:])]
        return np.maximum.reduce(coverage) - target

    result = least_squares(residual, initial, bounds=(lower, upper), max_nfev=80)
    print(json.dumps({"center": result.x[:2].tolist(), "radii": result.x[2:2+count].tolist(),
                      "stroke_widths": result.x[2+count:].tolist(),
                      "rmse": float(np.sqrt(np.mean(result.fun**2))),
                      "converged": bool(result.success)}, indent=2))


if __name__ == "__main__":
    main()
