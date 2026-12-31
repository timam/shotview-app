---
name: camera-vector
description: Use when drawing, refining or checking a camera body SVG for ShotView from a photo of the real camera, or adding cameras to assets/cameras-v2.
---

# Camera vector

This skill shares its workflow, scripts and learnings with the Codex skill in `.agents/skills/camera-vector/`. Change them there; keep only Claude-specific notes here.

1. Read `.agents/skills/camera-vector/SKILL.md` in full and follow it. "This skill directory", `scripts/` and `LEARNINGS.md` in that file all mean `.agents/skills/camera-vector/`, not this folder.
2. Read `.agents/skills/camera-vector/LEARNINGS.md`. It exceeds one Read call: run `grep -n '^## '` for the headings, then read the "real likeness" entries of 2026-12-31 and everything after them. Append this run's entry to that same file.

## Python

Run every command from the project root. If `build/camera-vector-venv` is missing, create it:

```sh
python3 -m venv build/camera-vector-venv
build/camera-vector-venv/bin/python -m pip install numpy opencv-python-headless
```

Use `build/camera-vector-venv/bin/python` wherever the shared workflow says `python`.

## Claude tools

Inspect photos, close-ups and renders by reading the image file. An image shown only in a tool result is not a file the scripts can read; confirm it exists on disk first.
