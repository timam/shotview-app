---
name: camera-vector
description: Use when creating, refining, matching or reusing a camera illustration SVG for ShotView, comparing one against Flickr's displayed camera icon, or mapping camera models to existing illustrations in assets/cameras.
---

# Camera vector

This skill shares its workflow, scripts and learnings with the Codex skill in `.agents/skills/camera-vector/`. Change them there; keep only Claude-specific notes here.

1. Read `.agents/skills/camera-vector/SKILL.md` in full and follow it. "This skill directory", `scripts/` and `LEARNINGS.md` in that file all mean `.agents/skills/camera-vector/`, not this folder.
2. Read `.agents/skills/camera-vector/LEARNINGS.md`. It exceeds one Read call: read its opening entries, then `grep -n '^## '` for the headings and read every entry on the requested manufacturer, the model and the tools you will use. Append this run's entry to that same file.

## Python

Run every command from the project root. If `build/camera-vector-venv` is missing, create it:

```sh
python3 -m venv build/camera-vector-venv
build/camera-vector-venv/bin/python -m pip install numpy scipy opencv-python-headless
```

Use `build/camera-vector-venv/bin/python` wherever the shared workflow says `python`.

## Claude tools

| Shared workflow step | In Claude Code |
|---|---|
| Inspect photos, crops, renders, overlays and differences | Read the image file |
| Open Flickr and check the camera field | Load the `claude-in-chrome` skill, then work in a new tab |
| Inspect the camera element, CSS and network assets | `javascript_tool`, `read_page` and `read_network_requests` in Claude in Chrome |
| Save a screenshot as a file for cropping | `capture_screen.py`, once the user has authorized screen capture |
| Browser connector unavailable | The `computer-use` skill, or ask for a screenshot if that is unavailable too |

An image shown only in a tool result is not a file the scripts can read. Confirm the PNG exists on disk before cropping it.
