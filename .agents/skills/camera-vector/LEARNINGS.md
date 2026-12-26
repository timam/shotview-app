# Camera vector learnings

## 2026-12-26 — Canon EOS R6

Outcome: 80.55% foreground-line overlap against the supplied screenshot at its native crop size; not pixel-identical.

- For a small screenshot, compare at its native resolution as well as inspecting an enlarged rendering. Upscaling the reference changes edge sampling and can change the score.
- Inspect and compare regions separately. The lens rings were closer than the top housing and body outline, which identified where refinement was needed.
- After matching, inspect joins at an enlarged scale: the overlap score did not reveal small gaps or protruding line ends.
- The database photo showed the body without a lens; the illustration uses a generic lens. Do not treat its lens as a feature established by the photo.
- The score depends on the crop, alignment, threshold and renderer. It measures foreground overlap, not pixel identity or overall visual quality.

## 2026-12-26 — Skill learning workflow

Outcome: added a per-run learning record. No new camera illustration was created in this run; there is no additional illustration lesson to record.

## 2026-12-26 — Canon EOS R5 Mark II

Outcome: created a database-photo draft; Flickr comparison blocked because the browser host was unavailable. A model name in a photo caption does not verify the camera field or displayed icon. The database image showed a body without a lens.

## 2026-12-26 — Canon EOS R6 Mark II

Outcome: created a database-photo draft; Flickr comparison blocked because the browser host was unavailable. Camera Finder listings and photo captions identify candidates but do not verify a photo's displayed camera field or icon.

## 2026-12-26 — Canon EOS R3

Outcome: created a database-photo draft; Flickr comparison blocked because the browser host was unavailable. The database photo showed the mount without a lens. A camera name in a photo title is insufficient to verify the rendered Flickr camera illustration.

## 2026-12-26 — Screenshot-first reference workflow

Outcome: the native computer browser displayed the verified EOS R6 Mark II camera field and icon when the browser host was unavailable; a screenshot crop provided a reference for comparison. Capture the visible page first, verify the model beside the icon, and inspect candidate crops before matching. Full screenshots can include unrelated photos and must stay out of product assets and version control.

- A dark page background was initially detected as an icon candidate; reject near-full-frame components and visually review remaining candidates. The heuristic may miss tightly cropped or different-style icons, so manual cropping remains available.

## 2026-12-26 — Canon EOS R6 Mark II reference comparison

Outcome: a reference-matched study reached 80.55% foreground overlap at 202 × 152 pixels but reused geometry from an earlier R6 illustration; it is not an independently database-photo-drawn final asset. Screenshot padding changed alignment substantially. Preserve the native crop and its margins, and describe the actual geometry provenance and unverified usage rights.

Using a newly detected 201 × 153 crop with a previously aligned render changed the overlap to 61.47%. The detector's padded crop is a candidate, not a pre-aligned canvas; re-establish alignment and compare under fixed conditions before interpreting or comparing scores.

## 2026-12-26 — Canon EOS R6 Mark II independent study

Outcome: a separate database-photo-based study with a generic lens reached 81.94% foreground overlap on the verified 201 × 153 screenshot crop; it is not pixel-identical and reference-derived distribution rights were not verified. Fit and inspect rings and body separately: a 0.3-pixel adjustment to the body paths changed this run's score from 76.64% to 81.94%. Native-resolution scores are sensitive to alignment.

## 2026-12-26 — Accepted asset placement

Outcome: the user clarified that vectors passing the 80% visual threshold belong under `assets/cameras/<manufacturer>/`. The EOS R6 Mark II vector was placed there after verification. A passing score is not pixel identity; reference-derived distribution rights remain unverified.

## 2026-12-26 — Verify the saved asset

Outcome: re-rendering the saved EOS R6 Mark II asset reproduced its 81.94% foreground overlap against the verified 201 × 153 crop. After placing an accepted vector, render and mark the asset itself under the same conditions; do not assume it still matches the study used for acceptance. Preserve the reference crop and renderer settings so that the score can be reproduced.
