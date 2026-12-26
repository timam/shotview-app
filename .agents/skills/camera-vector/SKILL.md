---
name: camera-vector
description: Create or refine a camera SVG against the model's displayed Flickr illustration, using pixel-level comparison and smooth editable vector shapes.
---

# Camera vector

Create the requested camera illustration for ShotView. Use a transparent background and smooth, editable vector shapes. Follow the user's requested fidelity; an existing project icon is not proof of an exact match. Save each finished SVG under `assets/cameras/<manufacturer>/<model>.svg` (for example, `assets/cameras/canon/eos-1d-x-mark-ii.svg`), using lowercase names and hyphens. Create the manufacturer folder if needed. Keep all drafts, comparison studies and unapproved reconstructions outside `assets/cameras/`, for example under `work/camera-vector-studies/<manufacturer>/`. Place a file in the product directory only when it meets the requested acceptance criteria and applicable usage rights are resolved. Preserve existing files; do not overwrite an asset without an explicit request.

Aim for **100% foreground-line overlap** with the reference. Unless the user requests a different threshold, **80% or higher is acceptable** for visual matching using `scripts/mark_match.py` with its default threshold of 200 and consistently prepared, aligned images. Once the score reaches 80%, the result may be accepted after the remaining verification and asset-placement steps; continue improving it when practical. A user-requested exact match still requires pixel identity, not an 80% score or even a 100% thresholded overlap score. The overlap score is a diagnostic for the specified reference and preparation conditions, not a guarantee of perceptual or pixel-level identity. Inspect visible features and report any remaining differences and alignment uncertainty even when the numerical threshold is reached.

## Required workflow

Work on one model at a time and complete its verification before moving to the next model:

Before starting, read `LEARNINGS.md` in this skill directory and apply relevant lessons.

1. Select the exact model in the local camera database and locate its database photo. Record the record and revisions as described below.
2. Run the bundled `scripts/analyze_photo.py` on that model. Inspect its photo, edge map, circle candidates and measurements; use them to create an editable SVG draft from the database photo. The script supplies guides, not a finished SVG.
3. Find and verify the Flickr illustration for that same model as described below. Treat Flickr as the comparison reference and the database photo as the input for the draft.
4. Render the draft and prepare the reference at the same size, position, color, background and rendering conditions. Run the bundled `scripts/compare_images.py` on the aligned images. Inspect its pixel count, overlay and difference image, including magnified details; revise the SVG and repeat the comparison.
5. Verify SVG parsing and inspect at display and enlarged sizes. If exact matching is requested, only a zero-difference pixel comparison under documented conditions qualifies as exact. Record the result, evidence, remaining differences and usage-rights status. Keep an incomplete result in the study directory; move a finished SVG to the product directory only after it meets the user's acceptance criteria and usage rights are resolved.
6. Before handing off, add this run's lessons to `LEARNINGS.md` as described below, even if the run is incomplete.

Use the scripts in this skill's `scripts/` directory for analysis, rendering, reference preparation, fitting and comparison, not temporary copies or ad hoc substitutes. If a script cannot run or cannot perform a necessary step, report the limitation; do not claim the step was completed. The scripts do not create an SVG, identify the correct crop or automatically align reference images. Use the drawing tools needed for those steps, and do not describe those manual steps as automated.

## Start from the camera database

Select the exact manufacturer and model from `assets/cameras/database/camera-data.json` and its catalog; record the database ID and snapshot revision from `assets/cameras/database/SOURCE.md`. Read the selected record's `image_file` and resolve this upstream-relative path under the local clone at `assets/cameras/database/CameraDatabase/`. Use that model's local database image as the visual input for creating the vector. Verify that the image and its database record correspond to the selected model, and record the image path and clone revision. The clone and the catalog snapshot can be at different revisions; check for changes to the selected record and image and identify the revision actually used. If the image is missing or unusable, report that blocker and request the image or a replacement source; do not silently substitute another photograph.

Use Python image analysis on the selected database image to identify the camera silhouette, grip, viewfinder, controls and lens or mount. Use the measurements to construct the SVG with editable geometric paths, then render and inspect it. Metadata alone does not define the camera's appearance; do not claim the vector was generated from database imagery if that image was not used. Use an attached generic lens only when appropriate, and distinguish it from the body. Flickr is a separate comparison reference, not a substitute for the database image.

From the project root, run the skill's reusable tools with Python 3, NumPy, SciPy and OpenCV (`opencv-python` or `opencv-python-headless`) installed in a virtual environment. Rendering also needs a C++20 compiler, `pkg-config` and Qt 6 GUI and SVG development libraries:

```sh
python .agents/skills/camera-vector/scripts/analyze_photo.py 'Sony' 'FX2' work/camera-vector-studies/sony/fx2-analysis
python .agents/skills/camera-vector/scripts/prepare_reference.py screenshot.png reference.png --crop 43 269 581 436 --size 592 448
python .agents/skills/camera-vector/scripts/render_svg.py draft.svg rendered.png 592 448 --background '#f5f5f5'
python .agents/skills/camera-vector/scripts/fit_circles.py reference.png --center 363 277 --radii 170 150 124 --region 180 90 370 240
python .agents/skills/camera-vector/scripts/fit_ellipses.py reference.png --center 363 277 --radii-x 170 150 124 --radii-y 167 147 121 --region 180 90 370 240
python .agents/skills/camera-vector/scripts/compare_images.py reference.png rendered.png work/camera-vector-studies/sony/fx2-comparison
python .agents/skills/camera-vector/scripts/mark_match.py reference.png rendered.png
```

Use the exact database brand and model. Each output directory must be new. The analysis writes an edge map, a photo with candidate circles, and a JSON record of the image path, dimensions and candidate circle coordinates. These are guides, not an automatic segmentation or a finished SVG: inspect them and draw and refine the camera features by hand. The comparison accepts already rendered, aligned, equal-size 8-bit images; it does not render SVGs, crop, scale or align images. It reports the number of pixels with any different RGBA channel and produces an overlay and a difference image. Transparent pixels with different RGB values also count as different. Run `python .agents/skills/camera-vector/scripts/test_tools.py` to check the scripts.

Choose the screenshot crop from observed image bounds; the example coordinates are illustrative, not defaults for other images. The preparation script fits that crop uniformly on the requested canvas and the renderer preserves the SVG viewBox aspect ratio. Match the background and inspect the alignment; these scripts do not automatically register the images. The optional circle and ellipse fitters use approximate starting coordinates, a selected region and SciPy to estimate concentric rings and widths. Inspect their results: nearby controls or body lines can bias the fit, and they cannot fit other shapes. Render and compare after applying measurements to the SVG.

Use `scripts/mark_match.py` to report foreground-line intersection over union as a percentage for each iteration. It accepts aligned, equal-size 8-bit images composited onto the same opaque light background; its default grayscale ink threshold is 200 and can be changed with `--threshold`. Keep the threshold and preparation conditions fixed when comparing iterations. This diagnostic ignores the empty background; it depends on alignment, antialiasing and threshold and is not a perceptual score or proof of pixel identity. Use `compare_images.py` separately for exact RGBA differences.

## Find the reference

Always compare with Flickr's illustration for the requested model. Use the user's screenshot or inspect a public Flickr photo page that displays the camera model. A camera name in a caption or search snippet alone does not confirm the metadata displayed on the page. Flickr Camera Finder can help locate candidate photos; verify the displayed camera field on the chosen photo after its content loads.

Inspect the rendered camera element and its computed CSS and network-loaded assets, or the page's linked stylesheets when browser inspection is unavailable. Identify the displayed asset, its crop, displayed size, scaling and any model-specific overrides. A requested network asset alone does not establish that the camera element uses it. Record the photo page and asset URLs and the selector or other evidence. A camera database image or an API image may not be the image used on the photo page.

In one verified photo for the Canon EOS-1D X Mark II, `span.ui-illustration-camera` had a `title` naming the model and an inline `--camera-illustration` URL pointing to a model-specific SVG under `scrappy-camera-icons/`; the same page also requested the shared `scrappy` PNG. Inspect the element and its CSS custom property first when present, and verify the asset is actually used. The DOM, paths and filenames may change; do not infer from this example that every camera has a unique SVG.

One previously inspected Flickr photo-page stylesheet used `i.ui-icon-camera` with a shared `scrappy` PNG sprite: its upper-left 72 × 54 CSS-pixel area, with a 2× sprite scaled to 201 × 186 CSS pixels. Asset URLs and CSS may change: rediscover and verify them for the page. The sprite is a bitmap, not a vector. Flickr may display the same generic icon for different models; do not describe it as model-specific without evidence.

Use the screenshot as the visual reference when it is the only supplied evidence, and identify any unverified model or asset details. If no suitable illustration can be obtained, ask for a relevant photo URL or screenshot and report the comparison as incomplete. When the user wants a camera's physical appearance rather than Flickr's representation, also consult a reliable front-view reference and distinguish body features from an interchangeable lens.

## Build and compare

Preserve the reference crop and coordinate system, including transparent margins and sprite clipping. With Python, compare the rendered SVG and reference pixel by pixel at the same dimensions, scale, position, background, color and rendering conditions. Do not stretch the two axes independently to improve a score. For screenshots, account for browser zoom, device-pixel ratio, compositing and antialiasing, and report unknowns. For an SVG reference, preserve its viewBox aspect ratio, resolve `currentColor` consistently, and use the same renderer, canvas dimensions and background for both images; an unrelated preview canvas can distort the reference. Generate an overlay and a color-coded difference image; inspect the full icon and magnified crops of the grip, viewfinder, lens rings, controls and joins.

### Correct a mismatch

A failed comparison is the start of the matching work, not its completion. First check the reference crop, uniform scale, position, background and rendering conditions; an unverified alignment can make the pixel count misleading. With the reference fixed, inspect the overlay and difference image and identify the largest specific shape differences. Correct the SVG itself, working from overall silhouette and proportions to viewfinder, grip, lens position and rings, controls, stroke widths and joins. Render the revised SVG and run `scripts/compare_images.py` again in a new comparison directory; inspect the result and repeat. Preserve the previous draft and comparison so progress and regressions can be checked. Use the database photo to establish the model and physical features, while adjusting the illustration toward the requested reference; note features that are absent from the photo, such as a separate lens.

Continue the correction loop until the requested acceptance criteria are met or a concrete blocker prevents meaningful progress. Do not stop simply because the first draft differs or the comparison script cannot perform the corrections automatically. If reference quality, alignment, rendering conditions, available tools or another constraint blocks further progress, describe the specific blocker and remaining differences, keep the SVG as an unapproved draft and do not proceed to another model as though it were finished. The bundled comparison script measures differences; the agent must make and evaluate the corrections.

Draw smooth geometric shapes: circles or ellipses for lens rings and buttons, Bézier curves for the body, and short paths for edges. Fit circles, stroke widths and curves to the reference using Python as useful; for a grip, sample its edge throughout its height rather than relying on the bounding box. Place connecting endpoints on their adjoining curves and inspect for gaps, protruding caps, unwanted overlaps and clipped strokes. Keep paths editable and simple; avoid embedding the bitmap or using jagged pixel contours. Omit logos and text unless requested.

After changes, render again and repeat the comparison under the same conditions. Verify that the SVG parses and inspect both the intended display size and an enlarged rendering. For an exact-match request, pixel-identical output under the stated rendering conditions is the acceptance criterion. Compare actual pixel values and count differences; thresholded masks and overlap scores are diagnostics, not proof of equality. Do not call a nonzero-difference result exact. If exact equality cannot be achieved, report the result as incomplete, the remaining differences and the specific blocker. A smooth scalable reconstruction and a low-resolution raster may not permit identical pixels under every renderer; do not silently relax either requirement.

Preserve unrelated files. Record reference URLs, comparison conditions and remaining differences in the handoff. A close reconstruction of Flickr artwork may be derivative: do not label it original or imply permission to redistribute it. Check applicable usage rights before packaging third-party-derived artwork for distribution.

## Capture learnings after every run

At the end of every use of this skill, append a dated entry to `LEARNINGS.md` in this skill directory. Record the model or task, the outcome, and concise, evidence-based lessons that can improve a later run, including relevant conditions and limitations. If there is no new reusable lesson, explicitly record that instead of inventing or repeating one. Include incomplete or blocked runs and state the blocker. Avoid secrets, personal paths, private images and unsupported claims. Keep existing entries; consolidate only when the user asks. When a lesson warrants a durable workflow change, also update the applicable instructions or scripts and verify the change.
