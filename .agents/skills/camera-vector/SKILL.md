---
name: camera-vector
description: Create or refine a camera SVG against the model's displayed Flickr illustration, using pixel-level comparison and smooth editable vector shapes.
---

# Camera vector

Create the requested camera illustration for ShotView. Use a transparent background and smooth, editable vector shapes. Follow the user's requested fidelity; an existing project icon is not proof of an exact match. Save each finished SVG under `assets/cameras/<manufacturer>/<model>.svg` (for example, `assets/cameras/canon/eos-1d-x-mark-ii.svg`), using lowercase names and hyphens. Create the manufacturer folder if needed. Preserve existing files; do not overwrite an asset without an explicit request.

## Find the reference

Always compare with Flickr's illustration for the requested model. Use the user's screenshot or inspect a public Flickr photo page that displays the camera model. A camera name in a caption or search snippet alone does not confirm the metadata displayed on the page. Flickr Camera Finder can help locate candidate photos; verify the displayed camera field on the chosen photo after its content loads.

Inspect the rendered camera element and its computed CSS and network-loaded assets, or the page's linked stylesheets when browser inspection is unavailable. Identify the displayed asset, its crop, displayed size, scaling and any model-specific overrides. A requested network asset alone does not establish that the camera element uses it. Record the photo page and asset URLs and the selector or other evidence. A camera database image or an API image may not be the image used on the photo page.

In one verified photo for the Canon EOS-1D X Mark II, `span.ui-illustration-camera` had a `title` naming the model and an inline `--camera-illustration` URL pointing to a model-specific SVG under `scrappy-camera-icons/`; the same page also requested the shared `scrappy` PNG. Inspect the element and its CSS custom property first when present, and verify the asset is actually used. The DOM, paths and filenames may change; do not infer from this example that every camera has a unique SVG.

One previously inspected Flickr photo-page stylesheet used `i.ui-icon-camera` with a shared `scrappy` PNG sprite: its upper-left 72 × 54 CSS-pixel area, with a 2× sprite scaled to 201 × 186 CSS pixels. Asset URLs and CSS may change: rediscover and verify them for the page. The sprite is a bitmap, not a vector. Flickr may display the same generic icon for different models; do not describe it as model-specific without evidence.

Use the screenshot as the visual reference when it is the only supplied evidence, and identify any unverified model or asset details. If no suitable illustration can be obtained, ask for a relevant photo URL or screenshot and report the comparison as incomplete. When the user wants a camera's physical appearance rather than Flickr's representation, also consult a reliable front-view reference and distinguish body features from an interchangeable lens.

## Build and compare

Preserve the reference crop and coordinate system, including transparent margins and sprite clipping. With Python, compare the rendered SVG and reference pixel by pixel at the same dimensions, scale, position, background, color and rendering conditions. Do not stretch the two axes independently to improve a score. For screenshots, account for browser zoom, device-pixel ratio, compositing and antialiasing, and report unknowns. For an SVG reference, preserve its viewBox aspect ratio, resolve `currentColor` consistently, and use the same renderer, canvas dimensions and background for both images; an unrelated preview canvas can distort the reference. Generate an overlay and a color-coded difference image; inspect the full icon and magnified crops of the grip, viewfinder, lens rings, controls and joins.

Draw smooth geometric shapes: circles or ellipses for lens rings and buttons, Bézier curves for the body, and short paths for edges. Fit circles, stroke widths and curves to the reference using Python as useful; for a grip, sample its edge throughout its height rather than relying on the bounding box. Place connecting endpoints on their adjoining curves and inspect for gaps, protruding caps, unwanted overlaps and clipped strokes. Keep paths editable and simple; avoid embedding the bitmap or using jagged pixel contours. Omit logos and text unless requested.

After changes, render again and repeat the comparison under the same conditions. Verify that the SVG parses and inspect both the intended display size and an enlarged rendering. For an exact-match request, pixel-identical output under the stated rendering conditions is the acceptance criterion. Compare actual pixel values and count differences; thresholded masks and overlap scores are diagnostics, not proof of equality. Do not call a nonzero-difference result exact. If exact equality cannot be achieved, report the result as incomplete, the remaining differences and the specific blocker. A smooth scalable reconstruction and a low-resolution raster may not permit identical pixels under every renderer; do not silently relax either requirement.

Preserve unrelated files. Record reference URLs, comparison conditions and remaining differences in the handoff. A close reconstruction of Flickr artwork may be derivative: do not label it original or imply permission to redistribute it. Check applicable usage rights before packaging third-party-derived artwork for distribution.
