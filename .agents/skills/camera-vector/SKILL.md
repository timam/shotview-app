---
name: camera-vector
description: Draw a real camera body as a smooth editable SVG for ShotView from a front-on photo, check it against the photo, and save accepted drawings in assets/cameras.
---

# Camera vector

Every camera gets its own body drawing, made from its own photo. Do not use a shared or generic icon as a camera's drawing, and do not infer one model's drawing from another. Drawings are front-on with a lens in front, on a transparent background, without logos or lettering.

Before starting, read `LEARNINGS.md` in this skill directory and apply relevant lessons. Entries up to the "real likeness" ones of 2026-12-31 describe the retired Flickr matching; its scripts and drawings are in git history before the cleanup of that date.

Take the model name and catalog ID from `work/camera-database/catalog.csv`. Batches are fine, but find the photo for, draw, check and accept each model separately.

## Tools

Run from the project root with NumPy and OpenCV installed in a virtual environment. Rendering also needs a C++20 compiler, `pkg-config` and Qt 6 GUI and SVG development libraries.

- `scripts/draw_kit.py`: helpers for the drawing script, including the approved lens and line widths.
- `scripts/render_svg.py draft.svg render.png 1616 1224`: render one drawing. For several, use `--batch manifest.json --size 1616 1224` with a JSON list of `{ "svg": ..., "output": ... }`; output paths must be new.
- `scripts/photo_closeups.py`: gridded, brightened close-ups of the photo, with the drawing on top if wanted.
- `scripts/score_likeness.py`: compare the outline with the photo.
- `scripts/test_tools.py`: check the tools.

## Draw a real camera from a photo

Measure before drawing. Black cameras hide their controls at normal brightness, and an outline that lines up can still carry invented dials, viewfinders and grips.

1. Find a front-on photo of the exact model before anything else: the camera database (`image_file` in `work/camera-database/camera-data.json`, resolved under the local clone `work/camera-database/CameraDatabase/`, which must be cloned again first; see `SOURCE.md` there), Wikimedia Commons, then the maker's launch articles and press pages. Compare the candidates on one contact sheet. Reject a photo that shows the top plate or a side of the body, has a lens cap or strap over the front, or carries an accessory grip. If none is left, skip the camera and say so; do not guess a front view from an angled one. Keep the photo in `work/`, out of git and the app, and add its page, author and licence to `assets/cameras/SOURCES.md`.
2. Make close-ups that cover the whole camera: each side of the top plate, the viewfinder, the grip, the lens and the front controls. View every one.

   ```sh
   python .agents/skills/camera-vector/scripts/photo_closeups.py photo.png work/camera-vector-studies/<manufacturer>/<model>-closeups --region top-left 40 85 300 165 --region grip 40 200 270 290
   ```

3. List the parts you can see in each close-up and read their edge positions from the grid; each number sits just above its horizontal line or just right of its vertical line. Draw what is there: the tiers of a dial, the slope of a top plate, the cut of a grip. If a part is unclear, raise `--zoom` or `--gamma`; if it stays unclear, leave it out and say so rather than filling in a typical camera part.
4. Write a small drawing script on `scripts/draw_kit.py`. It takes paths in photo pixels, converts them to the `0 0 202 153` canvas with one scale and offset, adds the approved lens and stops lines at the lens edge. Keep the script beside the photo in `work/` so a rejected part can be corrected. Draw the body as one smooth line. Draw buttons, dials and the hot shoe as their own shapes on top of it, never as bumps in the outline; set the body line up to one stroke-half inside the photo's edge under them so a clear gap remains. Leave out parts that would be under about 1.5 canvas units high or wide; they fill in.
   For a camera with interchangeable lenses, add the approved front-on lens (`lens()` in `draw_kit.py`) at about the size of the mount, so no control is hidden. With outer radius R: outer rim R and glass edge .68R at width 2; inner rim .89R, elements .36R and .18R, and reflection arcs at .555R and .47R at width 1.1; one ring at .27R and an arc at .105R at width 0.7. Draw a built-in lens from its own photo.
5. Use `#111827` lines with round caps and joins: width 2 for main shapes, 1.1 for details, 0.7 for dial ridges and teeth. Ridges may be evenly spaced; describe them as texture, not as counted from the photo.
6. Render the draft at 1616 x 1224, then run `photo_closeups.py` again on the same regions with `--draft render.png --place SCALE X Y`. `write()` in `draw_kit.py` prints the placement for that size. Fix every edge that is off the photo, open gap, overshoot and crowded pair of lines. Checking only the full outline is not enough: go round every edge and corner at `--zoom 8`. After each fix, check that spot again at the same zoom, since a fix can push two other lines together.
7. Render it at about 288 and 144 pixels wide and check that it still reads clearly. At the end of a batch, show the user one sheet of the saved drawings beside an approved one, with what was left out, such as logos, special-edition badges and surface shading, and any limit set by the photo's size.

### Choose the photo

The user rejected the Olympus FE-3010 because it was drawn from one small photo taken from above, and asked for care: go through all the pictures before choosing.

1. Look at every photo you can find of the model: the camera database, Commons, then a web image search for the exact name in quotes. Do not stop at the first match.
2. Confirm the model by its name on the page and by comparing it with at least one other photo. Results pages mix in other models.
3. Choose the straightest front view, with a built-in lens closed. Reject a photo if the top plate or a side shows, or if the lens rings are not concentric. A camera turned slightly to one side is easy to miss: look for one side wall showing, a grip that looks too wide, or a viewfinder off the lens centre. A small straight photo beats a large tilted one.
4. If every photo is taken from slightly above or below, straighten the front face before measuring: map its four corners to a rectangle with OpenCV `getPerspectiveTransform`. Take the rectangle's proportions from a second photo or the published size. This does not fix parts that stick out, such as the lens, so centre those rings on the lens base. Say in the learnings that the photo was straightened.
5. Compare the finished drawing with a second photo, not only with the one it was measured from. The score cannot notice a tilt that was copied from the photo. An odd shape, such as a body that narrows at one end, stays only if other photos show it too.
6. If an image search asks for a robot check, stop using it and say so. Do not try to get past it.

### Basic level, from a small database photo

On 2026-12-31 the user approved this level after a trial of 20. Use it only when no larger front-on photo can be found after the steps above. It was first used for compact cameras, and for DSLRs and mirrorless cameras only when no bigger front-on photo can be found. The drawing still needs its own measured outline, lens rings, flash, viewfinder, grip and main controls; only details too small to see in the photo are left out.

1. Enlarge the database photo 8 times and lay a grid labelled in photo pixels over it. Read the edges from that.
2. Shrink the traced silhouette by 0.7 photo pixel before scoring, because blur widens it by that much. Keep the pass marks unchanged. If a removable lens sticks out past the body, cut it from the silhouette.
3. Lay every drawing over its photo and correct each part that is off. The score does not notice a lens or flash in the wrong place.
4. Accept it against the list below, and add it to the basic table in `assets/cameras/SOURCES.md`.

### Accept a real-camera drawing

The minimum quality is `assets/cameras/canon/eos-1d-x.svg`. The user approved it and then the first batch: EOS 5D Mark III, D850, A7 IV, X-T5, E-M1 Mark III and Tough TG-6. Save accepted drawings as `assets/cameras/<manufacturer>/<model>.svg`, using the catalog ID for the path. A drawing is accepted only when all of these hold:

1. **Right camera.** A front-on photo is confirmed as the exact model, and its source is recorded. If it is under about 600 pixels wide, mark the drawing "basic" until a better photo is found.
2. **Right shape.** `scripts/score_likeness.py photo.png render.png --place SCALE X Y` passes: whole outline 96% or more, top third 94% or more, 95% of the edge within 1.25% of body width. The seven approved drawings score 97.9–99.0%, 95.2–98.1% and 0.45–0.97%. If the background, a shadow or a loose strap counts as camera, score against a black-on-white cut-out made from the photo, never from the drawing, and look at the cut-out first. A hand-traced cut-out is weaker evidence than one taken from a plain background; rely on the overlay then. The marks only reject: smudged, crowded and wrongly angled parts have all passed them.
3. **Right parts.** List the visible parts. Each is drawn in its place or named as left out, and nothing is invented. A generic lens is named as generic.
4. **Clean lines.** At 8x zoom on every edge and corner there are no kinks, blobs, touching lines or loose ends.
5. **Its own drawing.** The model has its own file, drawn from its own photo. If two drawings look nearly the same, check that the real cameras do too.
6. **Same style.** Front-on, lens in front, the line weights above, no logos or lettering, and readable at 144 pixels wide.

The user has handed over the judging: accept or reject each drawing against this list without waiting for them, as strictly as they would. Record in the learnings who accepted it. Redraw anything they later reject. Do not replace an accepted drawing without the user's go-ahead. When a rule here gets stricter, look at the older drawings again beside their photos and tell the user which ones no longer meet it.

## Capture learnings after every run

At the end of every use of this skill, append a dated entry to `LEARNINGS.md` in this skill directory. Record the model or task, the outcome, and concise, evidence-based lessons that can improve a later run, including relevant conditions and limitations. If there is no new reusable lesson, explicitly record that instead of inventing or repeating one. Include incomplete or blocked runs and state the blocker. Avoid secrets, personal paths, private images and unsupported claims. Keep existing entries; consolidate only when the user asks. When a lesson warrants a durable workflow change, also update the applicable instructions or scripts and verify the change.
