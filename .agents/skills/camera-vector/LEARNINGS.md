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

## 2026-12-26 — Canon EOS R5 and R6 asset recovery

Outcome: existing database-photo studies were independently re-rendered and saved as manufacturer-folder assets. The saved R5 scored 85.68% foreground overlap and the R6 scored 80.55%; neither is pixel-identical. Reuse a model's existing verified screenshot and study when available, then render and mark the saved asset and inspect enlarged joins. Record reference provenance and unverified distribution rights.

## 2026-12-26 — Canon catalog batching and tall bodies

Outcome: batching eight renders with a single Qt compilation took 2.37 seconds versus 14.57 seconds separately, with byte-identical PNGs. Batch rendering accelerates rendering only; each model still requires its own photo, verified reference and acceptance score. The EOS R3 screenshot exposed a detector assumption that excluded nearly square camera bodies. Support tall bodies, suppress contained lens-only candidates, and visually review all candidates: the detector is not model identification.

## 2026-12-26 — Legacy Canon EOS-1D X Mark II provenance

Outcome: the legacy illustration and creation script describe reconstruction from Flickr; evidence of database-photo construction and a current verified screenshot comparison was missing. An older high overlap score alone does not establish the provenance or screenshot-first verification required for final placement.

## 2026-12-26 — Canon EOS R5 Mark II

Outcome: an independent database-photo study and the saved asset each scored 80.99% foreground overlap against a verified 201 × 153 EOS R5m2 screenshot crop; they are not pixel-identical, and distribution rights are unverified. The detector returned unrelated candidates as well as the camera: inspect the crop adjacent to the verified model label instead of accepting the first candidate. The independently verified R5m2 and R6m2 crops were byte-identical under these capture conditions, which establishes equivalence only for those checked pages, not other models.

## 2026-12-26 — Canon EOS R7

Outcome: the independent database-photo-based asset scored 83.20% foreground overlap against a verified 201 × 153 screenshot; it is not pixel-identical, and distribution rights are unverified. The database photo showed the mount without a lens; circle detection produced distractors requiring visual inspection. The independently verified R7 and R5 Mark II screenshot crops were byte-identical in these capture conditions, establishing equivalence for these pages only. Inspect the crop beside the verified model field rather than accepting an unrelated candidate.

## 2026-12-26 — Canon EOS R3

Outcome: the independent database-photo-based asset scored 80.40% foreground overlap against the verified 202 × 200 screenshot; it is not pixel-identical, and distribution rights are unverified. Fitting the lens, grip and viewfinder separately and inspecting actual joins improved the result without global stretching. The nearly square body exposed the crop detector's former aspect-ratio limitation; use the revised detector or a manually reviewed crop.

## 2026-12-26 — Canon EOS-1D X Mark II independent draft

Outcome: the new database-photo body and generic-lens study scored 49.30% foreground overlap against a verified 203 × 201 screenshot crop and remains below the 80% acceptance threshold. Use a high-resolution capture showing the exact camera field, fit the body, lens rings and serrated rim at native scale, and inspect stroke weight and joins. Increasing stroke thickness raised the numerical score but may reduce visual fidelity; a score increase alone is not a quality guarantee.

## 2026-12-26 — Canon EOS R8 and EOS R10 drafts

Outcome: prepared independent database-photo body drafts for EOS R8 and EOS R10. Both remain unscored because a screenshot showing the actual model field and displayed illustration was unavailable during the run. The lensless database photos produced multiple false circle candidates; visually inspect the photograph and edge map before fitting. Search results supply candidate pages, not model and illustration verification.

## 2026-12-26 — Canon EOS-1D X Mark II refinement

Outcome: independently redrawn body and ellipse-fitted lens improved foreground overlap from 49.30% to 63.95% against the verified 203 × 201 screenshot; the draft remains below the 80% acceptance threshold. Fit the body separately from concentric ellipses, and inspect stroke width as well as score. The serrated rim and body curves need further refinement.

## 2026-12-26 — Canon EOS-1D X Mark II user reference

Outcome: the saved independent database-photo-based SVG scored 80.33% foreground overlap against the user-supplied 610 × 586 reference with threshold 200; 38,235 of 357,460 pixels differed, so it is not pixel-identical. The database photo showed a lensless body; the illustration uses a generic lens. A larger supplied reference made it possible to fit lens ellipses and inspect body joins. A small translation of the lens group changed overlap by several percentage points, so preserve the comparison canvas and inspect joins after alignment. The serrated rim remains an approximation and reference-derived distribution rights are unverified.

- Match the screenshot background before counting pixel differences: using RGB 242 for a reference background of RGB 245 initially made every pixel differ. Re-render on the matching background and compare again.
- Fit the lens as a group, then check small translations independently of the body. In this run a 0.5-pixel shift in both axes materially improved overlap, but joins still required separate visual review.
- The reference rim showed a repeating 53-tooth pattern in radial analysis. A smooth, editable approximation was used; inspect tooth shape and joins rather than treating the periodic count as an exact trace.
- Do not compare the 80.33% result directly with the earlier 63.95% result: they used different reference images and canvas sizes. Re-render and score the saved asset against the same reference and settings used for acceptance.

## 2026-12-26 — Camera-icon area screenshots

Outcome: updated the workflow to prefer an unclipped camera-icon area screenshot like the user-supplied reference. A cropped icon without a model label cannot independently verify model identity; retain separate page evidence or attribute identification to the user. The existing detector can reject tightly cropped icons, so the preparation script can use an intact supplied crop directly. No new camera illustration was created in this run.

## 2026-12-26 — Canon EOS R8, R10 and R50 reference capture

Outcome: the existing R8 and R10 database-photo drafts remain unscored, and an independent R50 database-photo draft was prepared; none was added to final assets. The R8 Flickr page visibly identified the model and showed a compact-style illustration, but a saved crop was not obtained when the shared browser changed. A visually observed icon without a saved, reproducible comparison image does not establish a match. The R50 database image is lensless and its detected circle candidates included distractors. No new R10 lesson beyond the earlier blocked run.

## 2026-12-26 — Canon EOS R8 user-provided reference

Outcome: the saved SVG scored 89.73% foreground overlap at threshold 200 against the user-supplied 240 × 208 image; 5,453 of 49,920 pixels differed, so it is not pixel-identical. The model was identified by the user and the Flickr camera field previously observed. The displayed compact-style illustration differs substantially from the database photo of the physical R8, which shows a lensless interchangeable-lens body; do not present the resulting reference-matched icon as a physical likeness. Fitting ellipses on the native crop and translating the lens group by 0.5 pixels in each axis raised overlap from 76.11% to 89.73%; inspect alignment and joins and do not treat overlap as pixel identity. Distribution rights are unverified.

## 2026-12-26 — Screenshot capture fallback

Outcome: the R8 area capture was interrupted even though a model-labeled Flickr page had been visible. In earlier runs Chrome DevTools saved page screenshots successfully, after which the bundled detector found candidate icon crops. If direct area capture fails, refresh the browser state, reverify the model and use a saved page screenshot plus the crop tools when the browser is available. Do not use stale coordinates, interrupt an active user, or claim a reproducible comparison without the saved image.

## 2026-12-26 — Canon EOS R10 reference retry

Outcome: the database-photo draft and analysis were preserved, but matching remains incomplete. No R10-specific saved screenshot was found in the available studies, and the browser access host was unavailable while the shared browser displayed an unrelated sign-in. No new reusable illustration lesson was identified; a screenshot of another model cannot establish the R10 reference.

## 2026-12-26 — Model-labeled screenshot framing

Outcome: the user clarified that the screenshot sample should show the camera icon and adjacent model name together, as in their EOS R10 example. Preserve this labeled crop as primary evidence and create a separate icon-only crop for matching. An icon-only crop cannot show the user the model label or independently establish the displayed model. No new vector or comparison was produced in this run.

## 2026-12-26 — Canon EOS R50 model-labeled reference

Outcome: the database-photo-based asset scored 83.34% foreground overlap against a verified 201 × 153 screenshot crop; 6,614 of 30,753 pixels differed, so it is not pixel-identical. The labeled capture shows the camera and model together. The database photo shows a lensless body, so the lens was drawn separately. Low-resolution ring fits can merge neighboring rings; inspect binary cross-sections and adjust individual radii. A passing score did not reveal a visible body-to-lens gap, which was corrected after enlarged inspection. Reference-derived distribution rights remain unverified.

## 2026-12-26 — Canon EOS R100 interrupted capture

Outcome: database record 184 and its photo were analyzed and a draft was prepared, but matching remains incomplete because the computer-use interface repeatedly reported that the active browser window changed before a labeled reference could be captured. A search result naming the camera is not sufficient verification. Preserve the draft in study storage and capture a model-labeled screenshot before comparing or accepting an asset.

## 2026-12-26 — Parallel Canon R100, R1 and R6 Mark III drafts

Outcome: separate database-photo drafts were prepared for these three models, but none was scored or accepted: the browser access host was unavailable and the shared Chrome state kept changing before model-labeled screenshots could be captured. Search results and photo titles are candidate leads, not evidence of the actual displayed camera field. The R1 and R6 Mark III database images depict lensless bodies; several automatic circle detections were unrelated to the mount. Inspect the original and edge map before selecting features, and add a separately illustrated lens only after checking the reference. Preserve each unverified draft in study storage.

## 2026-12-26 — EOS R100 and right-hand camera panel

Outcome: the saved database-photo-based EOS R100 asset scored 82.86% foreground overlap at threshold 200 against the user-supplied 201 × 153 icon crop; 6,535 of 30,753 pixels differed, so it is not exact. The lens was drawn separately because the database photo shows an open mount. Inspect ring cross-sections and joins and preserve crop padding, since small coordinate shifts affect the score. The user clarified that the Flickr camera field is in a separately scrollable right-hand panel, and asked that the page or photo view not be changed by zooming. Scroll the panel to reveal the icon and name, and capture without changing zoom or opening docked developer tools. Distribution rights remain unverified.

## 2026-12-26 — Canon EOS R1 generic Flickr illustration

Outcome: the user-supplied R1 page shows a compact-camera illustration while the database photo shows a lensless integrated-grip R1 body. The independently database-photo-drawn draft reached only 6.89% foreground overlap against that screenshot. A separately drawn screenshot study reached 88.44% but replaced nearly all database-derived body geometry; it was retained as a study, not an accepted asset, because it does not meet the database-photo provenance requirement. The R1 and R8 screenshot crops were byte-identical under the checked crop conditions; this establishes only those two displayed references. When physical database geometry and Flickr representation diverge, report the conflict and obtain the user’s direction rather than claiming both requirements are met.

## 2026-12-26 — Canon EOS R1 physical-camera direction

Outcome: the user explicitly directed the R1 to be drawn as the real camera from the database photo because Flickr displays a generic fallback. A refined, editable lensless integrated-grip R1 illustration was saved as an asset; it depicts the exposed mount and sensor and uses simplified controls from a 160 × 152 source photo. The SVG was parsed and rendered at native and enlarged sizes for inspection. No Flickr overlap score applies to this explicitly changed acceptance criterion. When the user directs physical likeness for a specific model, apply that direction rather than fitting the unrelated fallback; do not generalize it to other models without evidence or direction. Confirm database image usage rights before distribution.

## 2026-12-26 — EOS R6 Mark III, R5 C and R50 V parallel studies

Outcome: database-photo drafts were prepared for these models, but no new final assets were accepted because model-labeled screenshot files could not be saved. The R6 Mark III field was visibly verified, but the macOS area-capture shortcut did not engage; a subsequent drag opened the Flickr photo, which was restored to the normal view. Do not assume a screenshot was saved based on the attempted shortcut or a visible field; confirm the capture file and inspect its content. The R5 C and R50 V source photos were lensless and produced circle-detector distractors; inspect the original and edge map before drawing. Keep these drafts in study storage until verification.

## 2026-12-26 — User-accepted newer Canon physical-camera illustrations

Outcome: following the user’s direction to deliver database-photo-based results for newer cameras, EOS R5 C, EOS R6 Mark III and EOS R50 V were refined and saved as physical-camera SVG assets without Flickr scores. Each source photo depicts a lensless body with a visible mount and sensor; the assets use simplified editable outlines and were parsed and rendered for inspection. The small source photos limit detail, and image distribution rights remain unverified. The R50 V has a flat-topped body: retain its model-specific silhouette rather than borrowing the R50 viewfinder shape. Record user-directed acceptance criteria and avoid representing these assets as verified Flickr matches.

## 2026-12-26 — Canon PowerShot V1, ELPH 360 HS A and V10

Outcome: the newer-camera database-photo criterion was used to create and save three physical-camera assets, with SVG parsing and native and enlarged renders inspected. No Flickr scores are claimed; small source photographs limit detail and source-image distribution rights remain unverified. Inspect each photo for an integrated fixed lens before drawing: the V1 and ELPH show built-in lenses, including a rectangular aperture within the ELPH lens. The V10 is portrait-oriented; retain its tall body and control proportions instead of assuming a horizontal interchangeable-lens body. Circle detectors include distractors.

## 2026-12-26 — PowerShot exception correction

Outcome: the user clarified that PowerShot models must be matched with Flickr; a recent date in the database does not by itself qualify a model for database-photo-only acceptance. The unverified V1, ELPH 360 HS A and V10 vectors were removed from final assets and retained as studies pending individual Flickr verification. Apply a no-Flickr exception only to a specific model identified by the user as new or explicitly exempted.

## 2026-12-26 — PowerShot reference verification

Outcome: the PowerShot V1 camera field and generic icon were visible on its Flickr photo page, but no screenshot file was saved by the available macOS shortcut through computer use, so no match was scored or accepted. The generic DSLR-style icon differs markedly from the V1 database-photo body; do not claim database likeness and reference matching without evidence for both. Search found an ELPH 360 HS reference without the database record’s A suffix, which does not establish the exact model. V10 candidate captions and album membership alone did not verify the model field. All three remain studies pending valid reference evidence and matching.

## 2026-12-26 — PowerShot V1 user reference

Outcome: the saved screenshot-derived illustration reached 84.07% foreground overlap at threshold 200 against the user-supplied 207 × 158 camera crop; 4,898 of 32,706 pixels differed, so it is not pixel-identical. The database photo shows a flat compact camera and was studied separately, but the final follows the screenshot’s generic raised-viewfinder shape and does not preserve physical V1 geometry. Inspect SVG subpath closures: Z closes only the current subpath, and a mistaken closure caused a missing left edge and diagonal bottom. Fit rings and body separately and inspect the resulting joins. Reference-derived distribution rights remain unverified.

## 2026-12-26 — Ten-model parallel Canon queue

Outcome: V10 Flickr metadata and icon were visibly identified, but no screenshot file could be saved by the available area or full-screen shortcuts; no match was scored. Nine other camera-specific database-photo drafts were prepared and inspected, with search or Camera Finder candidates, but no saved model-labeled Flickr references; they remain in study storage. The sources show different configurations: most have open mounts, the PowerShot G7 X Mark III and EOS M6 Mark II photos show attached or built-in lenses, and the 1D X Mark III has an integrated grip. Inspect each image instead of applying one camera template, and do not treat finder listings, album membership or caption text as proof of a displayed reference.

## 2026-12-26 — Python primary-display screenshot

Outcome: after the user enabled Terminal screen recording, Python running outside the sandbox successfully invoked macOS screencapture for display 1 and saved a 3456 × 2234 PNG. The browser was already at 50% zoom; no zoom change was made. The user-requested V10 field and model label were visible, and a native-size 105 × 82 icon crop was saved. The detector’s prior grayscale threshold fragmented thin anti-aliased circles and missed the camera; threshold 200 found the camera plus a false candidate, so review remains required. The initial sandboxed capture could not see a display; an unsandboxed attempt before permission failed and the resulting CoreGraphics image was solid-colored. Screen captures can contain unrelated content; keep them outside final assets and handle as temporary study evidence.

## 2026-12-26 — PowerShot V10 native-scale reference matching

Outcome: the user-authorized Python screenshot produced a verified 105 × 82 Flickr icon crop at the existing 50% browser zoom. A screenshot-derived V1-geometry study refined toward this V10 crop reached 65.57% foreground overlap; 2,032 of 8,610 pixels differed and it remains below the 80% acceptance threshold in study storage. Its geometry reflects Flickr’s generic wide illustration, not the physical tall V10 photo. At this native size, small changes in stroke position affect thresholded coverage substantially; inspect individual strokes and do not claim acceptance based on a similar higher-resolution reference from another model. Distribution rights are unverified.

## 2026-12-26 — PowerShot V10 larger reference

Outcome: a new primary-display screenshot at the user's existing zoom showed the V10 model name and icon together; the native 202 × 153 icon crop supported an 84.07% foreground IoU at threshold 200, and the saved SVG was checked at native and enlarged sizes. The SVG is not pixel-identical (4,898 of 30,906 pixels differ), depicts Flickr's generic camera rather than the physical V10, and distribution rights remain unverified. A larger native capture can make thin antialiased lines easier to measure; scores from different capture sizes are not directly comparable. Scroll the right-hand metadata panel when necessary, leaving the user's zoom unchanged.

## 2026-12-26 — EOS 90D, 850D and 250D reference queue

Outcome: database-photo analyses and draft studies are available for these three models. The 90D photo page's accessibility tree listed Canon EOS 90D in its camera metadata, but automatic review rejected the screen capture because the photograph title named its subject and the reviewer could not verify the model field visually. The 850D and 250D candidate pages still need visible camera-field verification. No new match scores or final assets were produced. All three database photographs depict lensless bodies; identify any lens in a Flickr reference separately. A photo's subject title can differ from its camera metadata, but the label and icon still need to be visible together in the evidence.

## 2026-12-26 — Additional Canon reference queue

Outcome: existing database-photo studies and Flickr candidate pages were identified for EOS M200, EOS M6 Mark II, EOS RP, and PowerShot G7 X Mark III. Reference captures and scores remain pending; no assets were published from these runs. The M200 and RP database photos show lensless bodies, whereas the M6 Mark II photo has an attached lens and the G7 X Mark III has a built-in lens. Treat candidate search results as leads until each visible camera field is verified.

## 2026-12-26 — EOS 90D, 850D, 250D and M200 matching

Outcome: primary-display screenshot capture succeeded after approval. The EOS 90D saved asset scored 81.40% foreground IoU against its labeled reference; the 850D and 250D each scored 80.61% against their separately verified references. None was pixel-identical; the Flickr illustrations show lenses absent from their lensless database photographs. The 250D and 850D references displayed the same illustration, so independently verified reusable geometry helped; never assume this without checking each field. For the 850D, translating OpenCV fit coordinates by half a pixel improved alignment, and refinement of the shoulder raised the score above 80%. M200 reached 68.35% and remains a study: its rings, line widths and alignment need further refinement. One 850D photo had a long description and a full-page scroll passed the field; a different photo with a short description exposed the camera field without changing zoom. Distribution rights remain unverified.

The subsequent M200 ellipse fit and 25-position subpixel sweep reached 68.46%, still below acceptance. Ring-only overlap remained about 65%, so stroke widening and whole-icon translation alone did not resolve the mismatch; retain the study for further geometry work.

## 2026-12-26 — Asset inventory and EOS M200

Outcome: the EOS M200 saved asset passed at 83.52% foreground IoU (threshold 200, 199 × 124); 5,740 pixels differed in the exact comparison. Moving the body bottom edge and shifting independently fitted lens ellipses by half a pixel resolved much of the earlier mismatch. The Flickr icon differs from the physical database photo. An inventory check found that previously accepted physical-camera illustrations for EOS R5 C, R6 Mark III and R50 V were missing from assets; each retained study SVG reproduced its saved final render pixel-for-pixel under the checked conditions, and the three files were restored without overwriting existing assets. These are physical-camera results, not Flickr match claims. Distribution rights remain unverified.

## 2026-12-26 — EOS M6 Mark II and EOS RP

Outcome: saved M6 Mark II scored 83.52% foreground IoU (199 × 124, threshold 200) against its own model-labeled Flickr capture, and saved EOS RP scored 81.40% (202 × 153, threshold 200) against its own capture; neither is pixel-identical. Their verified screenshots respectively matched the illustrations previously used for M200 and 90D, allowing reuse of editable geometry followed by independent rendering and scoring. Avoid assuming that cameras share an illustration before verifying the displayed field. Both generic reference illustrations differ from their database-photo bodies. Rights remain unverified.

## 2026-12-26 — PowerShot G7 X Mark III, EOS M50 II and EOS-1D X Mark III

Outcome: verified model-labeled captures supported accepted SVGs: G7 X Mark III scored 82.61% foreground IoU (200 × 129, threshold 200), M50 II scored 83.52% (199 × 124), and EOS-1D X Mark III scored 81.38% (204 × 201); none is pixel-identical. The G7 X III initially had a lens ring crossing the top controls; the reference shows the controls in front, so separating the ring into arcs both fixed the join and improved the score. Flickr identifies EOS M50 Mark II as EOS M50m2; verify aliases against independent evidence and the database. The 1D X Mark III benefited from uniform viewBox alignment of a separately verified related illustration. Each Flickr icon differs in some ways from the model's database photo; do not imply physical identity. Distribution rights remain unverified.

## 2026-12-26 — Canon reference queue and repeated icon verification

Outcome: EOS 2000D, EOS 77D and EOS 750D each passed at 80.61% foreground IoU; EOS 80D and EOS 70D each passed at 81.40%; PowerShot G5 X Mark II, SX740 HS and SX730 HS each passed at 82.61%. None is pixel-identical. The database identifies EOS 2000D as Rebel T7 and EOS 750D as Rebel T6i. Each model's Flickr field was independently captured and matched; four PowerShot references were byte-identical at their recorded native crop conditions, which supports reuse only for those checked references. A photo caption can name a camera while the metadata field is absent; choose a photo with a verified displayed field. Preserve controls occluding lens edges, as established in the corrected PowerShot geometry. Rights remain unverified.

## 2026-12-26 — EOS 6D Mark II and EOS 600D

Outcome: saved EOS 6D Mark II passed its verified Flickr screenshot at 81.40% foreground IoU; EOS 600D passed at 80.61%, both at threshold 200 and neither pixel-identical. Each model had its own database study and labeled reference; the checked generic illustrations permitted reuse of existing geometry and independent saved-asset scoring. The catalog lists EOS 600D as an alias of Rebel T3i. Rights remain unverified. Further browser captures paused when focus moved to a separate mail window; preserve the user's window and re-establish the dedicated Flickr window first.

## 2026-12-26 — Next Canon references pending

Outcome: database studies for EOS 700D, EOS 5D Mark IV and PowerShot SX720 HS are prepared. Their Flickr candidates still require displayed camera-field verification, capture and scoring; no final assets were produced for these runs. The catalog identifies the 700D as Rebel T5i. The 700D and 5D Mark IV source photos show lensless mounts, while the SX720 HS has a fixed lens. Browser focus changed to a separate user window, so capture was paused pending the dedicated window.

## 2026-12-26 — EOS and PowerShot reference matches

Outcome: individually verified Flickr fields supported EOS 700D, 550D, 650D and 100D at 80.61% foreground IoU; EOS 5D Mark IV, 5D Mark III and 5D Mark II at 81.40%; and PowerShot SX720 HS, SX710 HS and G7 X Mark II at 82.61%, all using threshold 200. None is pixel-identical. The catalog confirms EOS 550D, Rebel T2i and Kiss X4 are aliases; the labeled Kiss X4 crop was accepted for the 550D only after checking that record. Similarly, 650D is Rebel T4i/Kiss X6i and 100D is Rebel SL1/Kiss X7. Some separate camera fields displayed byte-identical generic icons, but each was verified and scored separately. Reference-derived distribution rights remain unverified.

## 2026-12-26 — Further Canon matches

Outcome: EOS 60D and EOS 6D passed their separately verified references at 81.40% foreground IoU (threshold 200); neither is pixel-identical. EOS 6D's database photo shows an attached lens while EOS 60D's shows an open mount, although both checked Flickr fields use the same generic illustration. Inspect each database photograph and reference separately before reusing geometry. Distribution rights are unverified.

## 2026-12-26 — EOS 1100D, 760D, 7D II and PowerShot G9 series

Outcome: EOS 1100D and 760D passed at 80.61% foreground IoU; EOS 7D Mark II passed at 81.40%; and PowerShot G9 X and G9 X Mark II passed at 81.09%, all against separately verified model fields at threshold 200. None is pixel-identical. Database aliases include 1100D/Rebel T3/Kiss X50 and 760D/Rebel T6s/EOS 8000D. The two G9 references showed equivalent geometry but their screenshot crops differed in RGB pixels, so each was independently scored rather than called byte-identical. The G9 icon differs from the previously checked SX-series icon. Rights remain unverified.

## 2026-12-26 — EOS 7D, 5D, 300D and 450D

Outcome: EOS 7D and original 5D each scored 81.40% foreground IoU; EOS 300D and 450D each scored 80.61%, at threshold 200 against separately verified Flickr camera fields. All were saved and none was pixel-identical. Flickr's EOS 300D Digital name was corroborated against the EOS 300D database record. The first 300D Flickr candidate was unavailable; a second photo provided a verified field. The 50D reference showed a different lens-ring arrangement from the 90D despite a similar body, so inspect internal geometry before reusing any generic shape. Distribution rights remain unverified.

## 2026-12-26 — EOS 50D, 400D and original PowerShot G5 X

Outcome: EOS 50D scored 80.77% foreground IoU, EOS 400D scored 80.61%, and G5 X scored 82.61%, threshold 200, against separately verified camera fields; none is pixel-identical. The 50D reference required a different number of lens rings and a rectangular side control, showing why similar silhouettes must be inspected before reuse. For the G5 X, a long description hid the metadata field; scrolling inside the right panel by a small amount revealed the model and complete icon without changing zoom. Its Flickr illustration is flat-topped although the database photo has a raised viewfinder. Rights remain unverified.

## 2026-12-26 — EOS 40D, 500D, SX70 HS

Outcome: EOS 40D passed at 80.77% foreground IoU and EOS 500D at 80.61%; PowerShot SX70 HS passed at 84.07%, each against its own verified Flickr field and threshold 200. None is pixel-identical. The EOS 40D reference shares the separately checked 50D's four-ring and rectangular-side-control illustration, whereas the SX70 uses a different generic icon despite its physical bridge-camera photograph. One displayed photo may have no camera field even when its caption names the model; verify the field before capturing. Rights remain unverified.

## 2026-12-26 — EOS 350D, 1000D, 200D, 10D and SX cameras

Outcome: EOS 350D, 1000D and 200D passed at 80.61% foreground IoU; EOS 10D passed at 80.77%; PowerShot SX60 HS, SX50 HS and SX540 HS passed at 82.61%, all at threshold 200 against separately verified camera fields. None is pixel-identical. The catalog associates 200D with Rebel SL2; the 350D field displayed the full name EOS 350D Digital. The physical 10D photo has a raised flash not shown in Flickr's generic icon, and the SX60/SX50/SX540 physical bridge bodies differ from the shared flat-top reference. Rights remain unverified.

## 2026-12-26 — EOS M3, M5, M6, M10 and SX530/SX620

Outcome: EOS M3, M5 and M6 each passed at 83.52% foreground IoU; EOS M10 passed at 84.07%; and PowerShot SX530 HS and SX620 HS each passed at 82.61%, threshold 200 against separate labeled Flickr fields. None is pixel-identical. The M3 field was exposed by scrolling the right information panel; M10 displayed a distinct icon from M3 despite both being M-series bodies. Captions for some M5 and SX620 candidates named the camera without a displayed field; alternate pages supplied verifiable fields. Flickr's generic icons differ from some database camera shapes; rights remain unverified.

## 2026-12-26 — EOS M, M50, M100, R and further Canon models

Outcome: EOS M, M50 and M100 each passed at 83.52% foreground IoU; EOS R and 5DS R at 81.40%; EOS 800D, 4000D and 1300D at 80.61%; PowerShot SX600 HS, SX610 HS and SX700 HS at 82.61%; and SX420 IS at 84.07%. Each score used threshold 200 against its own verified camera field; none is pixel-identical. A long EOS 5DS photo description hid its camera field until the right-hand panel was scrolled, so check the visible labeled crop before scoring. Similar generic Flickr illustrations can differ materially from database photographs; independently check each model and reference. Distribution rights remain unverified.

## 2026-12-26 — EOS 5DS, 1D variants and PowerShot SX400/SX410

Outcome: EOS 5DS scored 81.40% foreground IoU; EOS-1D X, EOS-1D C and EOS-1D Mark II N each scored 81.38%; SX410 IS scored 84.07% and SX400 IS 82.61%, each against its own labeled Flickr camera field at threshold 200. None is pixel-identical. Similar physical SX400 and SX410 database photos led to different Flickr icons, so inspect each reference before reusing geometry. A Mark II N page clipped the icon inside the metadata region even after scrolling; an alternate exact-model page showed the complete icon. Two photos captioned EOS 60Da actually displayed EOS 60D as the camera field; Canon's manual describes 60Da identifying as 60D to a computer, but that alone does not establish an exact 60Da Flickr reference. Keep the 60Da match unverified. Rights remain unverified.

## 2026-12-26 — SX520 HS and further EOS-1D variants

Outcome: PowerShot SX520 HS scored 82.61% foreground IoU; EOS-1D Mark IV and EOS-1Ds Mark II each scored 81.38%, threshold 200 against their own labeled Flickr camera fields. None is pixel-identical; rights remain unverified. One SX520 search result actually displayed an SX530 camera field, so an alternate verified SX520 page was used. Screen focus may change independently of the browser's accessibility state: if a capture shows a different app, discard it and restore the dedicated display before continuing.

## 2026-12-26 — EOS D-series and PowerShot SX references

Outcome: EOS-1D Mark II and Mark III each scored 81.38% foreground IoU; EOS D60 and D30 each scored 80.61%; and PowerShot SX510 HS, SX500 IS and SX280 HS each scored 82.61%, threshold 200 against separately verified model fields. None is pixel-identical; rights remain unverified. EOS D30 and D60 are distinct catalog models from EOS 30D and 60D. A long description hid the Mark III camera field within the page layout despite scrolling; an alternate exact-field photo gave a complete icon. A clean capture after restoring the dedicated display yielded the SX510 reference.

## 2026-12-26 — EOS-1D and PowerShot SX260/SX270

Outcome: EOS-1D, EOS-1Ds and EOS-1Ds Mark III each scored 81.38% foreground IoU; PowerShot SX270 HS scored 84.07% and SX260 HS 82.61%, threshold 200 against separately verified camera fields. None is pixel-identical; rights remain unverified. SX270 and SX280 show different Flickr illustrations despite similar database camera photos. If a photo page hides its camera field under long content, try an alternate photo with the exact model and complete visible icon.

## 2026-12-26 — EOS 1200D, Rebel T7 and further PowerShots

Outcome: EOS 1200D and EOS Rebel T7 each scored 80.61% foreground IoU; PowerShot SX240 HS and G1 X Mark III each scored 82.61%, threshold 200 against separate verified camera fields. None is pixel-identical; rights remain unverified. EOS Rebel T7 is a database alias of EOS 2000D, but its own field was verified. The G1 X Mark III physical camera has a raised viewfinder while Flickr displays a flat generic compact icon. An EOS 20Da caption did not provide a camera field, so that study remains unverified rather than accepted.

## 2026-12-26 — Rebel T6 variants and compact Canon references

Outcome: EOS Rebel T6i and T6s each scored 80.61% foreground IoU; PowerShot SX230 HS, SX220 HS, G1 X Mark II and original G1 X each scored 82.61%, threshold 200 against their own verified Flickr fields. None is pixel-identical; distribution rights remain unverified. Rebel T6i and T6s correspond to the separately cataloged 750D and 760D aliases, respectively. Similar generic compact illustrations may be reused only after checking and scoring each separate labeled camera field.

## 2026-12-26 — EOS Rebel T7i and PowerShot SX210

Outcome: EOS Rebel T7i scored 80.61% foreground IoU and PowerShot SX210 IS scored 82.61%, threshold 200 against separately verified camera fields. Neither is pixel-identical; rights remain unverified. The Rebel T7i is a catalog alias of EOS 800D, but its own labeled field was checked. When the browser window becomes unavailable, preserve prepared studies and pause screenshot-dependent matching until the dedicated window is restored.

## 2026-12-26 — PowerShot G3 X

Outcome: PowerShot G3 X scored 80.47% foreground IoU against its separately verified camera field at threshold 200; it is not pixel-identical, and distribution rights remain unverified. Even when a reference shows familiar generic geometry, crop offsets can reduce the score: align to the particular screenshot and rescore the saved SVG. The database photo has a distinct grip and flatter top than the Flickr icon.

## 2026-12-26 — Rebel SL1/SL2, SX200 IS and G7 X

Outcome: EOS Rebel SL1 and SL2 each scored 80.61% foreground IoU; PowerShot SX200 IS and original G7 X each scored 82.61%, threshold 200 against separately verified labeled camera fields. None is pixel-identical; distribution rights remain unverified. SL1 and SL2 are database aliases of EOS 100D and 200D respectively. An SX200 photo caption named the model but had no camera field; an alternate photo supplied an independently verified field.

## 2026-12-26 — PowerShot G16 and Rebel T5

Outcome: PowerShot G16 scored 82.61% foreground IoU and EOS Rebel T5 scored 80.61%, threshold 200 against their separate labeled Flickr fields. Neither is pixel-identical; distribution rights remain unverified. Rebel T5 is an EOS 1200D database alias. A Flickr camera field can appear after the initial page accessibility tree has loaded; recheck the fully loaded page before concluding that metadata is absent.

## 2026-12-26 — SX170, SX160, G15, G12 and Rebel T5i

Outcome: PowerShot SX170 IS, SX160 IS, G15 and G12 each scored 82.61% foreground IoU; EOS Rebel T5i scored 80.61%, threshold 200 against separate verified camera fields. None is pixel-identical; rights remain unverified. The first G12 page clipped its icon inside the metadata region, so an alternate photo supplied a complete labeled icon. Rebel T5i is a catalog alias of EOS 700D.

## 2026-12-26 — Rebel T4i/T3i, SX150 IS and G11

Outcome: EOS Rebel T4i and T3i each scored 80.61% foreground IoU; PowerShot SX150 IS and G11 each scored 82.61%, threshold 200 against separate verified Flickr fields. None is pixel-identical; rights remain unverified. Rebel T4i and T3i are catalog aliases of EOS 650D and 600D, respectively. The G11 database camera has a textured grip and viewfinder absent from its generic Flickr reference.

## 2026-12-26 — PowerShot SX130 IS

Outcome: PowerShot SX130 IS scored 82.61% foreground IoU against its verified labeled camera field at threshold 200; it is not pixel-identical and rights remain unverified. Its checked crop matched SX150's generic illustration; the saved asset was independently scored. Chrome focus subsequently changed to another window, so browser work was paused to preserve the user's other activity.

## 2026-12-26 — G10 and Rebel T3

Outcome: PowerShot G10 scored 82.61% foreground IoU and EOS Rebel T3 scored 80.61%, threshold 200 against individually verified camera fields. Neither is pixel-identical; distribution rights remain unverified. Rebel T3 is a catalog alias of EOS 1100D. The G10 field was revealed by scrolling the right panel; its generic illustration differs from the photographed grip and controls.

## 2026-12-26 — SX120 IS and Rebel T2i

Outcome: PowerShot SX120 IS scored 82.61% foreground IoU and EOS Rebel T2i scored 80.61%, threshold 200 against separately verified Flickr fields. Neither is pixel-identical; rights remain unverified. Rebel T2i is the EOS 550D alias. The initial T2i field clipped the icon inside the metadata area even after scrolling; another exact-field photo supplied an intact reference.

## 2026-12-26 — PowerShot SX110 IS

Outcome: PowerShot SX110 IS scored 82.61% foreground IoU against its separately verified camera field at threshold 200; it is not pixel-identical, and distribution rights remain unverified. Its checked generic illustration matched the SX120 crop, and the saved asset was independently scored.

## 2026-12-26 — Original G9 and SX100 IS

Outcome: PowerShot G9 scored 82.81% foreground IoU and SX100 IS scored 82.61%, threshold 200 against separate verified fields. Neither is pixel-identical; rights remain unverified. Original G9 has a distinct reference from the G9 X: fitting its shoulder and lens ellipses improved overlap from 68.80% to 82.81%. SX100 used a checked generic compact illustration.

## 2026-12-26 — ELPH 360 HS and SX40 HS

Outcome: PowerShot ELPH 360 HS and SX40 HS each scored 82.61% foreground IoU against separately verified fields at threshold 200. Neither is pixel-identical; rights remain unverified. The SX40 bridge-camera photo differs from its generic flat Flickr icon. The ELPH 360 HS record is distinct from the 360 HS A record.

## 2026-12-26 — Original G7, G6 and ELPH 190 IS

Outcome: PowerShot G7, G6 and ELPH 190 IS each scored 82.61% foreground IoU, threshold 200 against independently verified fields. None is pixel-identical; rights remain unverified. The original G7 shows a generic compact Flickr icon, unlike the distinct original G9 reference, despite the cameras' related form factors.

## 2026-12-26 — SX30 IS and original G5

Outcome: PowerShot SX30 IS and original G5 each scored 82.61% foreground IoU against their independently verified camera fields at threshold 200. Neither is pixel-identical; rights remain unverified. The physical SX30 bridge silhouette and G5 controls differ from their generic Flickr compact references.

## 2026-12-26 — SX20 IS, ELPH 180 and original G3

Outcome: PowerShot SX20 IS, ELPH 180 and original G3 each scored 82.61% foreground IoU against their separately verified camera fields at threshold 200. None is pixel-identical; rights remain unverified. The first ELPH 180 page clipped the model illustration, while a second exact-field page showed it intact. The SX20 physical bridge shape and G3 controls differ from Flickr's generic icon.

## 2026-12-26 — SX10 IS, ELPH 350 HS and original G2

Outcome: PowerShot SX10 IS and original G2 each scored 82.61% foreground IoU, and ELPH 350 HS scored 84.07%, threshold 200 against separately verified camera fields. None is pixel-identical; rights remain unverified. The ELPH 350 database photo is oblique, limiting front-profile measurements, and its verified Flickr icon differs from the photographed flat compact body.

## 2026-12-26 — SX1 IS

Outcome: PowerShot SX1 IS scored 82.61% foreground IoU against its separately verified field at threshold 200. It is not pixel-identical; rights remain unverified. Its screenshot shows the same generic icon as SX20 even though both database photos depict bridge cameras.

## 2026-12-26 — Original G1, S120 and S200

Outcome: PowerShot G1, S120 and S200 each scored 82.61% foreground IoU against their separately verified fields at threshold 200. None is pixel-identical; rights remain unverified. PowerShot S200 names two generations: the verified 2014 photograph's displayed 5.2–26 mm lens matches Canon's newer S200 specifications, while Canon lists 5.4–10.8 mm for the earlier Digital ELPH. Check lens ranges and generations when names collide.

## 2026-12-26 — S110, S95, S100 and ELPH 160

Outcome: PowerShot S110, S95 and S100 each scored 82.61% foreground IoU; ELPH 160 scored 84.07%, threshold 200 against separately verified Flickr fields. None is pixel-identical; rights remain unverified. The S100 reference shows a 5.2–26 mm lens and is from 2013, consistent with the 2011 catalog model rather than the older Digital ELPH. ELPH 160's database photograph is oblique, limiting front-view measurements. The ELPH 170 IS study remains pending: its checked fields were absent or clipped.

## 2026-12-26 — S90, S80 and ELPH 150 IS

Outcome: PowerShot S90 and S80 each scored 82.61% foreground IoU; ELPH 150 IS scored 84.07%, threshold 200 against separately verified fields. None is pixel-identical; rights remain unverified. The S80 physical sliding lens cover is not shown in Flickr's generic icon, and ELPH 150's flat compact photograph differs from its generic reference.

## 2026-12-26 — ELPH 340 HS, S5 IS, S70 and S3 IS

Outcome: ELPH 340 HS scored 84.07% foreground IoU; PowerShot S5 IS, S70 and S3 IS each scored 82.61%, threshold 200 against separately verified camera fields. None is pixel-identical; rights remain unverified. A short-description S3 IS photo supplied an intact reference when the first page hid it; S3 and S5 are bridge cameras while their Flickr reference is a generic compact.

## 2026-12-26 — ELPH 140 IS, S60 and S2 IS

Outcome: PowerShot ELPH 140 IS scored 84.07% foreground IoU; S60 and S2 IS scored 82.61%, threshold 200 against separately verified Flickr fields. None is pixel-identical; rights remain unverified. S60's physical sliding cover and S2's bridge body differ from the generic reference. Two S60 photo URLs were unavailable, but a direct indexed camera-field result supplied a visible reference.

## 2026-12-26 — S50 and ELPH 135

Outcome: PowerShot S50 scored 82.61% foreground IoU and ELPH 135 scored 84.07%, threshold 200 against individually verified fields. Neither is pixel-identical; rights remain unverified. S50's physical sliding cover is absent from Flickr's generic illustration; ELPH 135's physical flat compact body differs from its generic reference.

## 2026-12-26 — ELPH 130 IS, S45, S1 IS and S40

Outcome: ELPH 130 IS scored 84.07% foreground IoU; PowerShot S45, S1 IS and S40 each scored 82.61%, threshold 200 against independently verified camera fields. None is pixel-identical; rights remain unverified. The physical S1 IS bridge body and S45 sliding cover differ from generic Flickr illustrations. Similar generic screenshots can differ in antialiasing, so score every saved asset against its own crop.

## 2026-12-26 — S30, S20 and Pro1

Outcome: PowerShot S30, S20 and Pro1 each scored 82.61% foreground IoU against independently verified Flickr fields at threshold 200. None is pixel-identical; rights remain unverified. The S20's first EXIF-backed photo lacked a displayed camera field, but an alternate supplied one. The Pro1 physical bridge body differs from Flickr's flat generic icon.

## 2026-12-26 — S10 and ELPH 100 HS

Outcome: PowerShot S10 and ELPH 100 HS each scored 82.61% foreground IoU against separately verified camera fields at threshold 200. Neither is pixel-identical; rights remain unverified. ELPH 100 required multiple candidates: one page was unavailable, one lacked a field, and one clipped its illustration before an intact alternate was found.

## 2026-12-26 — S10 and ELPH 115 IS

Outcome: PowerShot S10 scored 82.61% foreground IoU and ELPH 115 IS scored 84.07%, threshold 200 against independently verified Flickr fields. Neither is pixel-identical; rights remain unverified. ELPH 115's physical flat compact differs from the raised generic reference. Pro90 IS remains pending: two candidate pages were unavailable or lacked a field, and a third hid its icon behind long metadata.

## 2026-12-26 — N2 and A1000 IS

Outcome: PowerShot N2 scored 82.37% foreground IoU and A1000 IS scored 82.61% against separately verified fields at threshold 200. Neither is pixel-identical; rights remain unverified. N2's distinct illustration required fitted ellipses, stroke tuning and a half-pixel center correction; these raised overlap from 63.85% to 82.37%. The A1000's physical grip and controls differ from its generic reference.

## 2026-12-26 — N100 and ELPH 330 HS

Outcome: PowerShot N100 scored 82.37% foreground IoU and ELPH 330 HS scored 82.61%, threshold 200 against independently verified camera fields. Neither is pixel-identical; rights remain unverified. The N100 reference was byte-identical to the separately verified N2 illustration, while ELPH 330 used a different generic compact reference.

## 2026-12-26 — A2000 IS and ELPH 300 HS

Outcome: PowerShot A2000 IS and ELPH 300 HS each scored 82.61% foreground IoU against independently verified camera fields at threshold 200. Neither is pixel-identical; rights remain unverified. Each physical camera has controls differing from the generic compact Flickr reference.

- PowerShot A1100 IS: independently verify each model's Flickr camera field even when an existing generic shape is reusable. The saved SVG reached 82.61% foreground IoU; the physical camera's grip and viewfinder differ from Flickr's generic illustration.
- PowerShot ELPH 310 HS: the database lists this regional name as an alias of IXUS 230 HS; analyze the canonical database entry when exact-name lookup fails, then verify the Flickr label for the requested name. Its saved SVG reached 84.07% foreground IoU; the real flat compact differs from Flickr's generic raised-viewfinder icon.

- PowerShot A1200 scored 82.61% foreground IoU; A1300 scored 80.47%. Despite similar names their independently verified Flickr icons differ, so do not assume a series shares an illustration.
- PowerShot D30 scored 84.07% against its independently verified generic Flickr illustration; the database photo shows a waterproof camera with an upper-corner lens, a substantial physical difference.
- ELPH 320 HS scored 84.07%. A photograph can have corroborated camera EXIF yet no visible Flickr camera field; locate another page before comparison rather than treating EXIF alone as the visual reference.
- PowerShot N scored 82.37% against its own verified field; its screenshot matched the previously verified N2 reference. Preserve its distinct compact geometry and report residual differences.

- PowerShot A1400 scored 80.47% against its independently verified Flickr crop; the physical compact lacks the generic icon's raised top.
- PowerShot D20 scored 84.07% against its independently verified Flickr crop; the generic icon does not depict the waterproof body's physical design.
- ELPH 500 HS scored 84.07%; an alternate photo was needed because the initial photo did not display a camera field despite corroborating EXIF.

- PowerShot A2500 scored 82.61%, while A2600 scored 80.47% against different independently verified Flickr icons; nearby model names are not evidence of shared geometry.
- PowerShot D10 scored 82.61% against a generic compact icon; its waterproof database photo has a substantially different silhouette.
- ELPH 510 HS scored 84.07%; database record IXUS 1100 HS explicitly identifies the ELPH 510 HS regional alias, so use the canonical photo and confirm the requested visible label separately.

- PowerShot A2400 IS scored 80.47% against its own verified reference; the real flat camera differs from the generic raised-top icon.
- PowerShot TX1 scored 81.96% after fitting elliptical rings and adjusting the shoulder, base, and top controls, improving on a 79.16% draft. Its horizontal Flickr illustration differs markedly from the upright database photo; inspect each model's reference before choosing geometry.
- ELPH 520 HS reference acquisition: the camera field can be cut off by a fixed metadata boundary even when detection reports padding; inspect the bottom lens arc and use another photo if scrolling does not expose it.

- PowerShot E1 scored 82.61% against its verified generic illustration; the physical controls differ from the reference.
- PowerShot A2300 scored 82.61%; a CameraLabs sample exposed an intact, labeled field when other candidates did not. Verify the visible field even when the page title identifies a camera.
- ELPH 520 HS scored 84.07% using an intact short-caption photo; reject earlier reference crops where the lower lens arc is clipped by the page.
- PowerShot A3500 IS scored 84.07% against its own verified generic reference; the actual compact body differs from the icon.

- PowerShot A3400 IS scored 80.47% against its independently verified generic reference; the database camera is physically flat.
- ELPH 530 HS scored 84.07% against its own intact labeled reference; database capitalization differs, so model lookup should tolerate case while keeping the exact model identity.
- PowerShot A810 scored 84.07% against its independently verified generic reference, whose raised top differs from the real compact camera.

- PowerShot A4000 IS and A3300 IS each scored 82.61% against separate verified fields. Their flat physical faces differ from the generic icon.
- PowerShot A3200 IS scored 84.07% against its independently verified generic reference.
- ELPH 170 IS scored 84.07% after rejecting earlier clipped references and locating a complete labeled field on another photo.
- PowerShot A2200 scored 82.61% against its own verified field; its physical controls differ from the generic reference.

- PowerShot A800 scored 84.07% against its own verified generic field. A3000 IS and A3100 IS each scored 82.61% against separate verified flat-compact fields; physical controls differ from those illustrations.

- PowerShot A490, A495, A480, A2100 IS and A590 IS each scored 82.61% against independently verified labeled references. Use an alternative short-caption photo when a long description hides the field or the original photo is unavailable. The physical models' controls and grips differ from the generic icons.

- PowerShot A470, A650 IS, A580, A570 IS, A460 and A550 each scored 82.61% against separate verified generic references. Their real bodies and controls vary; matching the displayed icon does not establish physical-camera fidelity.

- PowerShot A640, A720 IS, A450, A630 and A560 each scored 82.61% against independently verified fields. The A640 required an alternative photo to obtain a visible reference; physical bodies differ from the generic illustrations.

- PowerShot A620, A420, A700 and A540 each scored 82.61% against independently verified fields. The A540 needed an alternate short-caption photo because the first page hid its icon; physical controls differ from the generic drawings.

- PowerShot A610, A530 and A710 IS each scored 82.61% against separately verified generic illustrations; the physical cameras have different grips and controls.

- PowerShot A430 and A410 scored 82.61% against separate verified generic references. A410 required an alternative photo after the initial candidate was unavailable.

- PowerShot A510 uses a distinct illustration. Fit ellipses and account for a half-pixel shift between image coordinates and SVG pixel centers, then refine the shoulder, curved base and controls; these changes improved foreground IoU from 65.5% to 80.88%. Inspect the final native and 4x renders; the result is not pixel-identical.

- PowerShot A520, A95 and A85 each scored 82.61% against separate verified generic references; their physical controls and grips differ from the generic image.

- PowerShot A310, A400, A75, A70 and A300 each scored 82.61% against independently verified generic fields; the A80 scored 80.47% against a different generic icon and Flickr repeated the manufacturer name in its visible label. Physical cameras differ from these illustrations.

- PowerShot A60, A40, A200, A30 and A20 each scored 82.61% against independently verified generic references. Their physical bodies differ from these illustrations.

- PowerShot A100 and A10 each scored 82.61% against separately verified generic fields; the physical cameras differ from those drawings.

- PowerShot A50 scored 82.61% against its own verified generic field; its database image is angled, so it is not direct evidence of a matching front view. A5 Zoom remains pending: the available candidate lacked a visible camera field, and no verified replacement was found.

- IXUS 105 and 130 scored 82.61%, IXUS 1100 HS scored 80.47%, and IXUS 230 HS scored 84.07%, each against its own labeled reference. Regional aliases need independent reference checks: IXUS 1100 HS and ELPH 510 HS used different measured fitting results despite a shared database model. IXUS 165 and PowerShot Pro70 remain pending verified fields.

- IXUS 210 scored 84.07%; Digital IXUS 100 IS and Digital IXUS 95 IS each scored 82.61%, against separate verified fields. Their generic reference drawings differ from the compact database photos.

- PowerShot SD4000 IS and Digital IXUS 200 IS and 110 IS each scored 82.61%; Digital IXUS 990 IS scored 80.47%, against individually verified fields. An alternate photographer supplied the IXUS 990 reference after earlier pages were unavailable or lacked a field. The generic drawings differ from the real camera bodies.

- SD4500 IS scored 84.07% after finding a visible field on an alternative photo. SD940 IS, Digital IXUS 970 IS, 870 IS and 80 IS each scored 82.61% against separate verified fields. Their physical compact bodies differ from generic drawings.

- Digital IXUS 85 IS, 90 IS and 980 IS each scored 82.61% against independently verified generic fields. Reference icons differ from the physical compact cameras.

- Digital IXUS 960 IS, IXUS 860 IS and 950 IS each scored 82.61% against their own verified generic reference. IXUS 860 required an alternate photo because the first had no camera field, and its angled database image limits front-profile measurement.

- PowerShot SD1000 and Digital IXUS 850 IS each scored 82.61% against their separately verified fields. The SD750 reference has distinct geometry, so its candidate needs individual fitting rather than assuming the generic compact shape.

- Digital IXUS i7 scored 82.61% against the labeled i7 zoom field, which names the same database model. Use the explicit alias, and do not assume the reference reflects the physical body.

- PowerShot SD750 has distinctive geometry: fitting ellipses, systematically testing centers and strokes, refining curved body edges, and stopping the lens arc at the flash improved foreground IoU from 66.56% to 89.25%. The angled database photo limits front-profile measurement. Digital IXUS 800 IS and 60 separately scored 82.61% against generic references; physical cameras differ.

- Digital IXUS 900 Ti, 65, i Zoom, 50, 430 and PowerShot SD450 each scored 82.61% against separate verified references. The IXUS 50 database photo is oblique, limiting front-profile analysis; i Zoom’s generic reference differs in PNG encoding despite similar appearance, so independently score each capture.

- Digital IXUS 65 and IIs, PowerShot SD550 and SD500 each scored 82.61% against separately verified fields. For SD550 the successful reference came from an alternate photo after the first was unavailable; SD500 also needed an alternate, and its database photo is oblique.

- PowerShot SD430 Wireless, SD20, SD200 and Digital IXUS 500 and 40 each scored 82.61% against their own verified fields. SD20 and IXUS 40 database photos are oblique; use caution interpreting their front geometry. SD500 and IXUS 500 needed alternate reference photos after initial pages were unavailable.

- Digital IXUS II, i, v2, v3 and 330 each scored 82.61% against independently verified fields. IXUS 330's database photo is oblique and limits front-profile measurement; these generic illustrations do not convey all physical controls.

- Digital IXUS v and 300 scored 82.61% against separate verified generic fields; the IXUS 300 required an alternative photo. PowerShot 350, ELPH 120 IS and original Digital IXUS are pending usable, complete model-labeled references; do not substitute a similarly named camera or a photo title alone.

- PowerShot Pro90 IS scored 82.61% against its complete, labeled reference from https://www.flickr.com/photos/63457916@N00/3248775481/ after prior candidates were unavailable or clipped. Its generic drawing differs from the physical body. EOS 60Da and 20Da remain pending exact model references; do not infer them from 60D or 20D labels. Canon documents that 60Da may appear as 60D in Canon software, but that alone does not establish Flickr identification.

- The original Digital IXUS (without a model suffix) scored 82.61% against its own verified field at https://www.flickr.com/photos/jul/104834466/. Earlier references were clipped, unavailable or lacked a field; verify the full icon and exact model before delivery. The generic illustration omits physical body details.

- Sony Alpha A7 III: the database snapshot and clone both use revision 374a630bac7847f851b3746e82aa528262ef0b5c; its 150×104 photo shows a bare mount and sensor, not an attached lens. The bundled circle detector returns many false candidates on the small image, so inspect geometry manually. A database-based draft was rendered, but Flickr comparison remains pending because the active Chrome window is not the dedicated browser window; do not promote the draft or invent a score.

### Sony Alpha A7 III — external-display reference

- Flickr identifies the Alpha A7 III as Sony ILCE-7M3; verify the visible camera label before using its icon as a reference. The reference is a generic illustration and differs from the bare-body database photograph.
- When the user designates an external display, inspect Chrome there and capture that display explicitly. On this Mac, `screencapture -x -D 2` captured it; display numbering is machine-dependent, and the bundled capture script currently defaults to display 1. Locate the camera card in the full screenshot, preserving its original scale, then inspect the crop alongside the model label.
- For the 202 × 153 reference crop, fitting the lens circles alone was insufficient. Comparing individual scan lines exposed the viewfinder, grip and body-line differences; correcting those raised foreground IoU to 81.38% at threshold 200. This is an accepted approximate match, not a pixel-exact result.

### 2026-12-26 — Sony A7 IV

- The database photo for `sony/a7-iv` is a 150 × 102 bare-body image. Flickr's independently verified Sony ILCE-7M4 field at https://www.flickr.com/photos/zechenturm/54230313224/ displays the same generic illustration as the A7 III; this is a presentation match, not an accurate physical-body portrait.
- Capture from external display 2 and inspect the labeled field before choosing detector candidate 03. The 202 × 153 native crop matched the existing generic geometry at 81.38% foreground IoU and 5,676 differing pixels (threshold 200); the result is not exact. Inspect the enlarged vector: its vertical grip seam projected slightly beyond the lower edge, so align its endpoint to the body outline and verify the score again. Browser zoom and device scale were not independently established. Rights to redistribute a close reconstruction remain unverified.

### 2026-12-26 — Sony a7C

- The `sony/a7c` database image is a 150 × 81 bare-body view without the pronounced viewfinder hump shown by the generic illustration. The independently captured Flickr field at https://www.flickr.com/photos/87542992%40N02/51326507521/ identifies Sony ILCE-7C and displays the same generic illustration as the previously verified A7 IV. Its reference was candidate 04, demonstrating that candidate numbers can change between captures.
- After the photo-based draft, separately compare reusable generic geometry to the new 202 × 153 crop. The saved SVG scored 81.38% foreground IoU, with 5,676 differing pixels; this is not pixel exact. Browser zoom and device scale remain unverified, as do redistribution rights.

### 2026-12-26 — Sony a7R IV

- The 149 × 103 `sony/a7r-iv` database photograph shows a bare mount. A Flickr page with a camera name in its description lacked a camera field; the alternate https://www.flickr.com/photos/194823742%40N03/52767195329/ visibly labeled Sony ILCE-7RM4 and supplied an independently verified icon.
- Its 202 × 153 reference shows the same generic illustration as the A7 IV and a7C. The saved vector scored 81.38% foreground IoU with 5,676 differing pixels; it is not exact and does not reproduce all physical-body features. Zoom, device scale and redistribution rights remain unverified.

### 2026-12-26 — Sony a1 draft

- The `sony/a1` database snapshot and local clone both use revision `374a630bac7847f851b3746e82aa528262ef0b5c`. Its 150 × 105 database image depicts a body with exposed sensor and mount, not an attached lens; the analysis circle near (88.2, 59.4), radius 31.4, is a plausible mount guide while several other candidates are false positives.
- A photo-based SVG draft has been rendered and inspected, but its independently labeled Flickr reference, comparison and delivery remain pending. Search-result captions alone do not establish the visible camera field; verify the photo page and screenshot before scoring or promotion.

### 2026-12-26 — Sony a6600 database draft

- The `sony/a6600` database photo is a 149 × 82 front view with a bare mount, broad left grip, and flat top; the automated circle candidates include off-camera circles. Inspect the original and edge map before drawing. The snapshot and clone both use revision `374a630bac7847f851b3746e82aa528262ef0b5c`.
- An editable draft was rendered in study storage. Candidate photo https://www.flickr.com/photos/sebalehm/49682174672/ mentions ILCE-6600 in its description, but the labeled camera field and icon have not yet been verified. Do not publish or assign a match score until the shared Chrome reference is checked.

### 2026-12-26 — Sony Cyber-shot DSC-RX100 VII (draft pending reference)

- The database photo is a 141 × 81 front view with a compact rectangular body and protruding built-in lens; its small size makes automatic circle candidates unreliable. Inspect the original and edge map before using radii.
- A photo-based editable draft was rendered for review. Candidate Flickr page https://www.flickr.com/photos/stonebits/54832080124/ reports Sony DSC-RX100M7 in search output, but a live labeled icon screenshot and pixel comparison are still needed before acceptance; no match score is established.

### 2026-12-26 — Sony Alpha a9 II

- The database photo shows a bare mount; the separately captured Sony ILCE-9M2 field at https://www.flickr.com/photos/neko_kabachi/54665432325/ shows the same generic Flickr camera as the verified A7 series. The 202 × 153 crop scored 81.38% foreground IoU with 5,676 differing pixels against the saved vector. This is approximate, and the illustration does not reproduce every physical-body detail. Browser zoom, device scale and redistribution rights are unverified.

### 2026-12-26 — Sony a6600 verified reference

- The Sony ILCE-6600 camera field at https://www.flickr.com/photos/184517829%40N06/54203780108/ showed a compact generic drawing rather than the A7-series generic used on other Sony pages. A name in the photo description was insufficient; the independently visible camera field and icon were used.
- Candidate 03 from the 5120 × 2880 external-display capture was the complete 199 × 124 icon crop at (1913, 1226), with a separate labeled crop retained. The pre-existing Canon EOS M200 generic geometry was independently tested against that new crop and the saved a6600 asset scored 83.52% foreground IoU, with 5,740 RGBA-different pixels. The SVG is an approximate match to Flickr's generic drawing, not a physical-body portrait or a pixel-exact reproduction. Browser zoom and device scale and redistribution rights are unverified.

### 2026-12-26 — Canon reuse audit

- Audited all 323 SVGs in `assets/cameras/canon`. Normalizing XML structure while excluding title, description and metadata yielded 48 distinct structures: 284 model files belong to nine repeated-structure groups, so those groups contain 275 copies beyond one representative per group. Titles can differ even when shapes are identical.
- Rendering all assets using the skill's Qt renderer at 240 × 180 on `#f5f5f5` produced 30 distinct raster images and 293 repeated renders beyond their representatives. Equal pixels at one size do not prove SVGs are identical at every scale. The model-by-model grouping is in `work/camera-vector-studies/canon/reuse-audit/canon-reuse-groups.csv`.
- Reuse a verified existing drawing when the new model's own labeled reference has been checked and independently meets the acceptance threshold; the same shape does not establish model identity or permission to redistribute. Preserve model-specific names and accessible titles through an explicit mapping or equivalent mechanism rather than deleting files without checking consumers.

### 2026-12-26 — Sony Alpha a6400 reuse trial

- The independently verified Sony ILCE-6400 camera card at https://www.flickr.com/photos/201150203%40N04/54884238228/ uses the same generic illustration as the existing a6600 asset. The 199 × 124 native screenshot crop and Qt render of `a6600.svg` scored 83.52% foreground IoU at threshold 200, with 5,740 RGBA-different pixels; the result is approximate, not pixel-identical. Browser zoom, device scale and redistribution rights remain unverified.
- Record `sony/alpha-a6400` as a mapping to `a6600.svg`, instead of drawing or duplicating an SVG. A standalone manifest does not itself make the app resolve that mapping; integration requires separate verification.

### 2026-12-26 — Reuse matching tool

- Batch-rendering the existing Sony assets against the previously verified a6400 crop ranked `a6600.svg` first at 83.52% foreground IoU and 5,740 differing pixels, consistent with the earlier comparison. The score is approximate and depends on alignment and rendering conditions.
- Rank candidates automatically, but inspect the labeled reference and saved overlay before recording a mapping; a score alone cannot verify camera identity or perceptual fidelity. The mapping manifest is not yet integrated into the app.

### 2026-12-26 — Sony Cyber-shot DSC-RX100 VII (verified)

- The visible Sony DSC-RX100M7 field at https://www.flickr.com/photos/stonebits/54832080124/ shows a specific compact-camera illustration with a serrated outer lens ring, unlike the generic mirrorless icon. Capture was 5120 × 2880; detector candidate 03 yielded a 200 × 121 crop, with browser zoom and device scale unverified.
- The independent database-photo draft scored 21.34% foreground IoU. Adjusting the housing, individually refining lens radii, and adding a smooth dashed overlay for the serrations improved the saved vector to 81.01% at threshold 200. Exact RGBA comparison still differs in 4,727 / 24,200 pixels; enlarged inspection shows the stylized teeth and shutter/button joins remain approximate. Redistribution rights remain unverified.

### 2026-12-26 — Sony a6700 reuse and display capture

- The Sony ILCE-6700 camera card at https://www.flickr.com/photos/201268745@N06/53931754336/ was independently checked against `sony/a6700` in the catalog. Its 199 × 124 native icon crop matched `a6600.svg` at 83.52% foreground IoU with 5,740 RGBA-different pixels; the match is approximate. The model label, icon and overlay were inspected; zoom, device scale and redistribution rights remain unverified.
- The database image `data/images/sony_a6700.jpg` was analyzed from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`. Candidate circles include other body edges and require review.
- The dedicated Chrome window was on display 2 while display 1 showed unrelated content. Select the display explicitly and inspect the capture before choosing a candidate; the detector also proposed unrelated images. Record a reuse mapping only after checking the labeled card and comparison.

### 2026-12-26 — Sony a6100 reuse

- The independently checked Sony ILCE-6100 camera field at https://www.flickr.com/photos/203982573@N03/55218019211/ produced a 199 × 124 icon crop pixel-identical to the separately captured a6700 crop. The existing `a6600.svg` scored 83.52% foreground IoU with 5,740 RGBA-different pixels, so `sony/a6100` was mapped to it; this is not an exact SVG match.
- The database image `data/images/sony_a6100.jpg` was analyzed from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`; its 149 × 78 image and automatic circle candidates are guides. Capture zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony catalog audit and a7R V

- An audit of all 342 Sony database IDs found 11 earlier models with both recorded comparison evidence and labeled references; 331 had no established comparison at the start of the audit. Existing filenames, mappings and Flickr catalog status alone do not prove that every model was compared.
- A previously recorded `sony/a1` card and saved asset were checked again: the 202 × 153 crop scored 81.38% against `a1.svg`; six existing Sony SVGs tied under those rendering conditions. This is not proof of a match for other models without their own reference.
- The independently visible Sony ILCE-7RM5 camera card at https://www.flickr.com/photos/145167389@N06/52578526895/ was compared against existing assets; `a1.svg` scored 81.38% IoU with 5,676 different pixels. The label and overlay were inspected and `sony/a7r-v` was mapped to it. The 155 × 106 database photo is `data/images/sony_a7r-v.jpg`, from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`. The result is approximate; browser zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony Alpha a7R III

- The Sony ILCE-7RM3 camera card at https://www.flickr.com/photos/29949005@N02/54326805473/ showed the model and illustration together. Its 202 × 153 crop scored 81.38% foreground IoU against `a1.svg`, with 5,676 different RGBA pixels; the inspected overlay is approximate, not exact. The earlier photo https://www.flickr.com/photos/foxmg/49409337058/ mentioned the model only in its description and had no camera field.
- The database photo `data/images/sony_alpha-a7r-iii.png` is 145 × 102 and the circle detector proposes multiple non-mount candidates; the clone revision is `374a630bac7847f851b3746e82aa528262ef0b5c`. Browser zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony a7S III

- The Sony ILCE-7SM3 camera card at https://www.flickr.com/photos/199007189@N05/55128801183/ was independently captured and compared. Its 202 × 153 crop scored 81.38% foreground IoU with `a1.svg`, with 5,676 RGBA-different pixels. The label and overlay were inspected; this is an approximate match. A photo that mentioned the model in its description did not expose a usable camera card, while a photo selected through Camera Finder did.
- The 150 × 105 database image `data/images/sony_a7s-iii.jpg` was analyzed from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`; circle suggestions include non-mount edges. Browser zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony a7C II

- The Sony ILCE-7CM2 camera card at https://www.flickr.com/photos/196973187@N02/55101905332/ was independently captured and compared. Its 202 × 153 crop scored 81.38% foreground IoU with `a1.svg`, with 5,676 RGBA-different pixels; the label and overlay were inspected. This is an approximate generic illustration and does not depict every physical-body feature.
- The 160 × 88 database image `data/images/sony_a7c-ii.jpg` was analyzed from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`. Browser zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony a7CR

- The Sony ILCE-7CR camera card at https://www.flickr.com/photos/192962292@N05/55706897540/ was independently captured and compared. Its 202 × 153 crop scored 81.38% foreground IoU with `a1.svg`, with 5,676 RGBA-different pixels; the label and overlay were inspected. Two other candidate pages initially appeared without a camera field, but one later populated it after loading, so allow the page to finish before rejecting a candidate.
- The 160 × 88 database image `data/images/sony_a7cr.jpg` was analyzed from clone revision `374a630bac7847f851b3746e82aa528262ef0b5c`. Browser zoom, device scale and redistribution rights remain unverified.

### 2026-12-27 — Sony Alpha a6500

- Flickr labels the Alpha a6500 as Sony ILCE-6500. The card at https://www.flickr.com/photos/77363333@N08/44157812962/ showed both icon and label. The 199 × 124 crop scored 83.52% foreground IoU against `a6600.svg`, with 5,740 RGBA-different pixels; the label and overlay were inspected. This is an approximate match, not pixel-identical.
- The database photograph `data/images/sony_alpha-a6500.jpg` is 144 × 77; circle candidates need visual review. Preserve the model label in the screenshot and check the alias before accepting reuse.

### 2026-12-27 — Sony Alpha a6300

- Flickr's Sony ILCE-6300 card at https://www.flickr.com/photos/195880761@N02/54584885756/ showed the icon and model together. Its 199 × 124 crop scored 83.52% foreground IoU against `a6600.svg`, with 5,740 RGBA-different pixels; the label and overlay were reviewed. The match is approximate.
- The icon detector also selected the photographer's avatar, so verify the numbered candidate visually rather than assuming the first candidate is the camera. The camera field appeared only after the page finished loading; the database photo was analyzed separately.

### 2026-12-27 — Sony Cyber-shot DSC-H10 and DSC-H50

- Independently captured Flickr cards https://www.flickr.com/photos/tautaudu02/5574605974/ and https://www.flickr.com/photos/188186071@N04/50359508203/ show the respective exact model labels. Their 200 × 129 icon crops are byte-identical. The H10 crop scored 82.61% foreground IoU against Canon `digital-ixus-100-is.svg` (5,844 differing RGBA pixels); the overlay was inspected. This is approximate, not exact.
- Scan existing illustrations across manufacturers: scanning only Sony assets returned at most 14.07% and would have missed this reuse. Cross-brand acceptance now uses --model-assets to record the source path in the Sony manifest; serialize writes and do not record a Sony mapping through the Canon manifest. The H10 database photo `data/images/sony_cybershot-dsc-h10.png` is 146 × 96; Flickr's generic reference omits physical Sony controls. Preserve exact model suffixes in all references.

### 2026-12-27 — Sony Alpha A99 II

- Flickr identifies this model as Sony ILCA-99M2 on https://www.flickr.com/photos/11621953@N04/55322997871/. The independently captured 202 × 163 icon crop scored 80.61% foreground IoU against Canon `eos-1000d.svg`, with 5,801 RGBA-different pixels; the labeled card and overlay were reviewed. This approximate cross-brand match was found only after a Sony-only scan topped out at 16.83%.

### 2026-12-27 — Sony Cyber-shot DSC-RX100 VI

- The labeled Sony DSC-RX100M6 card at https://www.flickr.com/photos/jp1958/44609300901/ was captured independently. Its 200 × 121 crop scored 81.01% foreground IoU against `cyber-shot-dsc-rx100-vii.svg`, with 4,727 RGBA-different pixels. The inspected match is approximate, not exact; the best Canon candidate scored 14.25%.
- The 135 × 78 database image yields overlapping circle candidates; visual verification remains necessary. Independent browser hosts were unavailable for parallel agents, so one agent captured the card and another processed the saved evidence.

### 2026-12-27 — Sony Alpha 7R II

- The Flickr card at https://www.flickr.com/photos/dalbera/52614727443/ labels this camera Sony ILCE-7RM2. Its 202 × 153 reference scored 81.38% foreground IoU against `a1.svg`, with 5,702 RGBA-different pixels; the inspected match is approximate. The best Canon candidate scored 16.93%.
- A long description can place the card below the initial viewport; scroll the information panel and verify the name and icon before capture. Database image analysis was saved separately.

### 2026-12-27 — Sony manufacturer correction

- The user explicitly rejected mapping Sony models to Canon illustrations even when Flickr image overlap passes. Use Sony illustrations only for Sony models; create them from the corresponding Sony database images when needed. Removed the cross-brand DSC-H10, DSC-H50 and Alpha A99 II mappings; earlier cross-brand scores remain historical comparison evidence, not acceptance.

### 2026-12-27 — Sony Alpha a9

- The Sony ILCE-9 card at https://www.flickr.com/photos/andreaguagni72/52568896005/ yielded a 202 × 153 crop. The reviewed overlay scored 81.38% foreground IoU against Sony `a1.svg`, with 5,676 differing RGBA pixels; the match is approximate. Database photo analysis was saved separately.

### 2026-12-27 — Sony-only A99 II and DSC-H reuse

- Replaced the cross-brand A99 II mapping with a new Sony database-photo-derived `alpha-a99-ii.svg`, refined against the ILCA-99M2 card. Its saved render scored 80.87% foreground IoU, with 4,019 of 32,926 RGBA pixels different. It is an approximate match.
- Created `cyber-shot-dsc-h9.svg` from the Sony DSC-H9 database photo and refined it against https://www.flickr.com/photos/guilhermesecatto/2693473416/. Its saved render scored 83.64% foreground IoU and 4,640 of 25,800 RGBA pixels different. Independently labeled DSC-H10, H50 and H5 cards were verified to show the same reference pixels, and each comparison scored 83.64%; their mappings reuse this Sony SVG. The DSC-H5 card is at https://www.flickr.com/photos/valedaneblina/4192905335/.
- Flickr's generic illustration differs from physical DSC-H body details; the scores compare the displayed references, not physical-camera fidelity. Avoid assuming that visual reuse proves identical camera bodies.

### 2026-12-27 — Sony Cyber-shot DSC-W830

- The DSC-W830 card at https://www.flickr.com/photos/189539450@N04/50172637456/ was captured with its label. Its 200 × 129 icon scored 83.64% foreground IoU against Sony `cyber-shot-dsc-h9.svg`; 4,640 of 25,800 RGBA pixels differed. The inspected reuse is approximate and Flickr's generic icon does not establish physical similarity.
- The database photograph is 134 × 78; circle suggestions require review. Indexed photo descriptions and EXIF are candidate leads, not evidence of the visible camera card.

### 2026-12-27 — Sony Alpha a6000

- The Sony ILCE-6000 card at https://www.flickr.com/photos/f7sound/17050989069/ scored 83.52% foreground IoU against Sony `a6600.svg`; 5,740 of 24,676 RGBA pixels differed. The inspected reuse is approximate. The separate database photograph was analyzed.

### 2026-12-27 — Sony Cyber-shot DSC-H2

- The labeled DSC-H2 card at https://www.flickr.com/photos/32322040@N06/52666971156/ scored 83.64% foreground IoU against Sony `cyber-shot-dsc-h9.svg`; 4,640 of 25,800 RGBA pixels differed. The inspected reuse is approximate; Flickr's generic icon is not proof of physical model similarity. The Sony database image was analyzed separately.

### 2026-12-27 — Sony Cyber-shot DSC-H70

- The labeled DSC-H70 card at https://www.flickr.com/photos/travelourplanet/20594270073/ scored 83.64% foreground IoU against Sony `cyber-shot-dsc-h9.svg`, with 4,640 of 25,800 RGBA pixels differing. The reviewed reuse is approximate; the generic Flickr icon does not establish physical similarity. Database-photo analysis was saved separately.

### 2026-12-27 — Sony Cyber-shot DSC-W800

- The DSC-W800 card at https://www.flickr.com/photos/181741665@N08/48227137837/ showed a generic illustration distinct from all earlier Sony assets. A new editable SVG based on the 130 × 77 Sony database photo and refined against the labeled card scored 84.52% foreground IoU; 4,941 of 30,906 RGBA pixels differ. The saved asset, native overlay and enlarged render were reviewed; the result is approximate and the generic icon differs from physical details.
- A DSC-W810 search candidate mentioned that model in its description but the actual camera field identified an LG device; an alternate lacked a camera field. Do not use either as a W810 reference.

### 2026-12-27 — Sony Alpha NEX-6

- The NEX-6 card at https://www.flickr.com/photos/illandril/23732353515/ showed an illustration distinct from existing Sony assets (best earlier score 15.07%). A new SVG based on the Sony database photo `data/images/sony_alpha-nex6.png` (145 × 82) was refined against the card. The saved render scored 81.34% foreground IoU with 5,812 of 24,200 RGBA pixels different; native and enlarged renders were reviewed. The match is approximate.

### 2026-12-27 — Sony Alpha NEX-7

- The labeled Sony NEX-7 card at https://www.flickr.com/photos/rdbrwanda/19271140085/ scored 83.52% foreground IoU against Sony `a6600.svg`; 5,740 of 24,676 RGBA pixels differ. The reviewed match is approximate. Flickr shows a different generic illustration for the NEX-7 and NEX-6 despite their related names; verify each model independently. Its database photo was analyzed separately.

### 2026-12-27 — Sony Alpha NEX-3N

- The labeled Sony NEX-3N card at https://www.flickr.com/photos/theadventurouseye/9297662437/ scored 83.52% foreground IoU against Sony `a6600.svg`; 5,740 of 24,676 RGBA pixels differ. The reviewed match is approximate. The Sony database photo was analyzed separately.

### 2026-12-27 — Sony Alpha NEX-5R

- The independently labeled Sony NEX-5R card at https://www.flickr.com/photos/26223114@N02/9476136752/ scored 81.34% foreground IoU against Sony `alpha-nex-6.svg`, with 5,812 of 24,200 RGBA pixels different. The inspected match is approximate; this comparison describes the Flickr illustration, not model-specific body fidelity. The Sony database photo was analyzed separately.

- 2026-12-27: Sony NEX-5N: the independently captured Flickr card at https://www.flickr.com/photos/72764087@N00/28130672030/ shows the same icon family as the Sony NEX-6. Sony-only reuse scored 81.34% foreground IoU; retain the labeled card and overlay for review. This is an approximate displayed-icon match, not pixel identity or proof that the physical bodies are identical.
- 2026-12-27: Sony a5100 / ILCE-5100: Flickr card https://www.flickr.com/photos/24879135@N04/46403797144/ uses an icon that matched the existing Sony NEX-6 asset at 81.34% foreground IoU. Verify the labeled card for each model independently; generic displayed art is not proof of identical physical cameras.
- 2026-12-27: Sony SLT-A57: the Flickr card at https://www.flickr.com/photos/79026749@N03/52769990365/ passed the Sony A99 II illustration at 80.87% foreground IoU, with visible contour differences. Record this as an approximate match to the displayed graphic, not a physical-camera identity claim.
- 2026-12-27: Sony DSLR-A700: the labeled Flickr card at https://www.flickr.com/photos/pahudson/3875295395/ passed Sony A99 II reuse at 80.87% foreground IoU. The overlay still has contour differences; document approximate graphic reuse separately from the actual model's appearance.
- 2026-12-27: Sony DSC-W650: its independently labeled Flickr card https://www.flickr.com/photos/43980908@N03/15087897716/ passed Sony DSC-W800 reuse at 84.52% foreground IoU. The generic displayed icon differs from the database photo and should not be treated as a physical-camera match.
- 2026-12-27: Sony DSC-WX350: the labeled Flickr card at https://www.flickr.com/photos/81821776@N06/52507363178/ passed reuse of the Sony DSC-H9 SVG at 83.64% foreground IoU. This is an approximate match to generic displayed artwork, not physical model equivalence.
- 2026-12-27: Sony DSC-WX200: its labeled Flickr card at https://www.flickr.com/photos/39959787@N06/12405398395/ required scrolling the right details panel past a long description; Sony DSC-W800 reuse passed at 84.52% foreground IoU. The generic graphic does not prove physical similarity.
- 2026-12-27: Sony DSC-WX80: Flickr card https://www.flickr.com/photos/54359823@N03/24999690207/ passed the Sony DSC-W800 asset at 84.52% foreground IoU. The comparison reflects generic Flickr artwork, not the camera's physical body.
- 2026-12-27: Sony DSC-WX300: its independently labeled Flickr card at https://www.flickr.com/photos/26460198@N02/30091511301/ passed Sony DSC-H9 reuse at 83.64% foreground IoU. Generic Flickr artwork does not establish identical physical bodies.
- 2026-12-27: Sony RX100 V / DSC-RX100M5: Flickr card https://www.flickr.com/photos/34184684@N08/52124956201/ passed Sony RX100 VII reuse at 81.01% foreground IoU. The saved comparison is approximate, including visible differences around the toothed lens edge.
- 2026-12-27: Sony RX100 IV / DSC-RX100M4: Flickr card https://www.flickr.com/photos/41671323@N07/22338520248/ passed Sony RX100 VII reuse at 81.01% foreground IoU. Detection also found strong photo edges, so select the camera beside the label rather than relying on candidate order.
- 2026-12-27: Sony DSC-HX90V: the independently labeled Flickr card https://www.flickr.com/photos/82134796@N03/52170760561/ passed Sony DSC-H9 reuse at 83.64% foreground IoU. Scroll the right metadata panel through long descriptions until the full card appears; do not zoom the photograph.
- 2026-12-27: Sony DSC-HX99: the independently labeled Flickr card https://www.flickr.com/photos/16498755@N07/51987562782/ passed Sony DSC-W800 reuse at 84.52% foreground IoU. Sony HX90V and HX99 displayed different icon families despite their related names, so do not infer artwork from model naming.
- 2026-12-27: Sony DSC-HX20V: the labeled Flickr card https://www.flickr.com/photos/abdulhakeem/9016981287/ passed Sony DSC-H9 reuse at 83.64% foreground IoU. Move the pointer off the icon before capture when scrolling leaves it over the artwork.
- 2026-12-27: Sony SLT-A58: Flickr card https://www.flickr.com/photos/64618316@N07/40666805481/ passed Sony A99 II reuse at 80.87% foreground IoU. Its labeled card must be checked independently even when a related SLT model used the same displayed icon.
- 2026-12-27: Sony a5000 / ILCE-5000: its labeled Flickr card https://www.flickr.com/photos/73449134@N04/21476980554/ passed Sony NEX-6 reuse at 81.34% foreground IoU; retain its own reference and compare it independently.
- 2026-12-27: Sony NEX-F3: Flickr card https://www.flickr.com/photos/mliu92/28087921531/ displays a generic compact graphic that passed Sony a6600 reuse at 83.52% foreground IoU. The score describes Flickr's displayed icon, not the NEX-F3's physical shape; the generic appearance alone does not establish fallback provenance.

- 2026-12-27: Sony SLT-A37: the labeled Flickr card at https://www.flickr.com/photos/82245396@N07/8973142412/ matched Sony A99 II reuse at 80.87% foreground IoU, with 4,019 of 32,926 RGBA pixels different. This is an approximate match to the displayed illustration; the model's own database photo was analyzed separately.
- 2026-12-27: Sony reference discovery: indexed Flickr metadata narrows photo candidates but does not verify the visible illustration; check the displayed model and scroll the right-hand panel when long descriptions hide it.
- 2026-12-27: Sony NEX-5T: the labeled Flickr card at https://www.flickr.com/photos/130561288@N04/51745295628/ passed Sony NEX-6 reuse at 81.34% foreground IoU (5,812 of 24,200 RGBA pixels differ); it is an approximate displayed-icon match, not evidence of identical physical bodies.
- 2026-12-27: Sony a6600 provenance audit: the prior Sony a6600 asset was byte-identical to the Canon EOS M200 asset and the earlier notes confirmed that Canon geometry was used. Withdrawn from product assets and its ten Sony manifest entries pending an independently drawn Sony replacement and individual rechecks. Inspect provenance, not just folder names or numeric scores. A database-photo study and generic-reference study remain unapproved; the latter scored 81.97% but its independence from the earlier inspected asset was not established.
- 2026-12-27: Sony NEX-C3: the labeled Flickr card at https://www.flickr.com/photos/49073670@N04/18115001619/ displays a generic compact icon; the only high-scoring candidate was the withdrawn cross-brand asset, while the best other Sony candidate scored 17.26%. The model remains pending until an eligible Sony drawing passes.
- 2026-12-27: Sony DSLR-A900: the independently labeled card at https://www.flickr.com/photos/seagr112/4147929013/ passed the Sony A99 II illustration at 80.87% foreground IoU, with 4,019 of 32,926 RGBA pixels different. This is approximate and describes the displayed icon; the Sony database image was analyzed separately.
- 2026-12-27: Sony a6600: an independent agent drew a fresh Sony study from the 149×82 database photo and the independently labeled card https://www.flickr.com/photos/184517829@N06/54203780108/, without viewing any existing SVG. The saved Sony replacement scored 89.23% foreground IoU (4,462/24,676 RGBA pixels differ). It reflects Flickr's generic icon and differs substantially from the physical a6600, particularly the lensless mount and grip; the remaining affected mappings need individual checks against the replacement.
- 2026-12-27: Sony DSLR-A580: the labeled Flickr card at https://www.flickr.com/photos/volvob12b/9658329469/ passed Sony A99 II reuse at 80.87% foreground IoU (4,019/32,926 RGBA pixels differ). The model's Sony database photo was analyzed separately; the graphic match is approximate.
- 2026-12-27: Sony DSLR-A550: the labeled Flickr card at https://www.flickr.com/photos/mahbobyusof/4824190551/ passed Sony A99 II reuse at 80.87% foreground IoU (4,019/32,926 RGBA pixels differ). The Sony database photo was analyzed; the displayed-graphic match is approximate.
- 2026-12-27: Rechecked the independently drawn Sony a6600 replacement against the individual labeled cards for a6100, a6700, a6000, a6300, a6400, a6500, NEX-3N, NEX-7, NEX-F3 and NEX-C3. Each separate crop yielded 89.23% foreground IoU and 4,462/24,676 RGBA pixel differences; their icon-only crops were identical, but each label was reviewed separately. These are approximate matches to generic displayed icons, not proof of physical-camera equivalence.
- 2026-12-27: Sony DSLR-A200: the labeled Flickr card at https://www.flickr.com/photos/bpolden/5965938067/ passed Sony A99 II reuse at 80.87% foreground IoU (4,019/32,926 RGBA pixels differ). The database photo was analyzed separately; the graphic match is approximate.

- 2026-12-27: Independently labeled Sony DSLR-A350, DSLR-A330, and DSLR-A850 Flickr cards all passed Sony-only reuse of `alpha-a99-ii.svg` at approximately 80.87% foreground IoU. Each was captured and reviewed separately; the shared generic illustration is not proof that the physical camera bodies are identical. Database photos and per-model overlays are retained in their respective `work/camera-vector-studies/sony/alpha-dslr-*-reuse` studies.
- 2026-12-27: Sony DSLR-A100 independently showed the same generic DSLR card and scored approximately 80.87% foreground IoU against Sony `alpha-a99-ii.svg`; retain its own labeled screenshot and overlay before mapping.
- 2026-12-27: Sony Alpha 7S and Alpha 7S II independently labeled Flickr cards at https://www.flickr.com/photos/55426027@N03/15194383706/ and https://www.flickr.com/photos/75182224@N04/50325074011/ each passed reuse of Sony `a1.svg` at 81.38% foreground IoU (5,676 of 30,906 RGBA pixels differ). Both database photos were analyzed and both overlays inspected. This is an approximate match to the displayed graphic, not physical-camera equivalence. A NEX-3 candidate at https://www.flickr.com/photos/11121785@N00/16273135111/ loaded without a visible camera card and is not verified evidence.
- 2026-12-27: Sony DSC-H1 and DSC-T9 independently labeled Flickr cards https://www.flickr.com/photos/nannanz/4609460140/ and https://www.flickr.com/photos/arctickingdom/3951550031/ each passed Sony DSC-H9 reuse at 83.64% foreground IoU (4,640 of 25,800 RGBA pixels differ). The physical camera database images and the overlays were reviewed separately. Identical generic displayed artwork does not establish physical-camera similarity.
- 2026-12-27: Sony DSC-HX350 Flickr card https://www.flickr.com/photos/148630969@N03/41600339444/ passed Sony DSC-W800 reuse at 84.52% foreground IoU (4,941 of 30,906 RGBA pixels differ). The separate database image and overlay were reviewed. The card uses generic artwork, so the score is an approximate display match rather than physical-camera accuracy.
- 2026-12-27: Sony DSC-HX200V labeled card https://www.flickr.com/photos/13973564@N07/50878733117/ passed Sony DSC-H9 reuse at 83.64% foreground IoU (4,640 of 25,800 RGBA pixels differ). Its Sony database photo was analyzed, and the overlay reviewed. This measures the generic displayed illustration, not physical body fidelity.
- 2026-12-27: Sony DSC-TX20 labeled card https://www.flickr.com/photos/158018473@N06/28870372887/ passed Sony DSC-W800 reuse at 84.52% foreground IoU (4,941 of 30,906 RGBA pixels differ). The database image and overlay were examined separately. The generic displayed illustration does not establish physical-body similarity.
- 2026-12-27: Sony DSC-TX30 labeled Flickr card https://www.flickr.com/photos/12519225@N03/12256010656/ passed Sony DSC-W800 reuse at 84.52% foreground IoU (4,941 of 30,906 RGBA pixels differ). Its own Sony database photo and overlay were inspected; the generic card is an approximate displayed-icon match.
- 2026-12-27: Sony Alpha 7 II / ILCE-7M2 labeled card https://www.flickr.com/photos/je2a3/55661106402/ passed Sony a1 reuse at 81.38% foreground IoU (5,676 of 30,906 RGBA pixels differ). The exact model's database image and comparison overlay were inspected; the displayed-illustration match is approximate.
- 2026-12-27: Sony Alpha 7R / ILCE-7R card https://www.flickr.com/photos/51285784@N03/31718982556/ passed Sony a1 reuse at 81.38% foreground IoU (5,676/30,906 differing RGBA pixels); Sony Alpha SLT-A68 / ILCA-68 card https://www.flickr.com/photos/marcinek55/47598056461/ passed Sony alpha-a99-ii reuse at 80.87% (4,019/32,926 differing pixels). Both exact Sony database images and overlays were reviewed. These results are approximate matches to generic displayed artwork.
- 2026-12-27: Sony Alpha SLT-A77 II / ILCA-77M2 labeled card https://www.flickr.com/photos/23980543@N04/32367280094/ passed Sony alpha-a99-ii reuse at 80.87% foreground IoU (4,032/32,926 differing RGBA pixels). Scrolling the right panel past a long description revealed the actual card; a camera name in the description alone was insufficient. The exact database image and overlay were inspected.
- 2026-12-27: Sony ZV-1 Mark II / ZV-1M2 card https://www.flickr.com/photos/g4gti/54550685695/ passed Sony DSC-H9 reuse at 83.64% foreground IoU (4,640/25,800 differing RGBA pixels). The exact database name is ZV-1 Mark II, not ZV-1 II; confirm catalog IDs rather than guessing. Database photo and overlay were inspected. The match describes generic displayed artwork.
- 2026-12-27: Sony ZV-E10 II / ZV-E10M2 Flickr card https://www.flickr.com/photos/g4gti/55327940956/ passed Sony DSC-W800 reuse at 84.52% foreground IoU (4,941/30,906 differing RGBA pixels). Its exact Sony database photo and overlay were reviewed. The reference is generic displayed artwork and does not establish physical-body similarity.
- 2026-12-27: Sony ZV-E1 Flickr card https://www.flickr.com/photos/oistedu/54266155947/ passed Sony DSC-H9 reuse at 83.64% foreground IoU (4,640/25,800 differing RGBA pixels). The Sony database photo and overlay were reviewed; the generic displayed image does not establish physical-body similarity. A potential DSC-F717 reference https://www.flickr.com/photos/fhkwas/53652208477/ names F717 only in the caption while the camera card says Sony Cybershot, so it cannot independently verify that exact model.
- 2026-12-27: Independently labeled Sony DSC-RX100 III (https://www.flickr.com/photos/22539273@N00/30566406545/) passed Sony RX100 VII reuse at 81.01% foreground IoU, with 4,727/24,200 RGBA pixels differing; lens teeth remain visibly different. Sony ZV-E10 (https://www.flickr.com/photos/202222289@N06/55525385217/) passed the independently redrawn Sony a6600 at 89.23%, with 4,462/24,676 differing pixels. Both model photos and overlays were inspected; these scores are approximate displayed-illustration comparisons.
- 2026-12-27: The DSC-F828 card at https://www.flickr.com/photos/36315375@N00/111357666/ was below a long description; scrolling the right panel revealed an exact model label and a distinctive illustration. Earlier failure to see the card did not establish its absence. No existing Sony illustration passed, so a fresh Sony-based draft is being evaluated.
- 2026-12-27: Sony DSC-F828 independently drawn from its Sony database photo and the labeled Flickr card https://www.flickr.com/photos/36315375@N00/111357666/ achieved 81.01% foreground IoU on the saved asset (6,225/32,320 RGBA pixels differ). A Sony-only reuse scan had reached 12.91%; ellipse fitting and translation/stroke refinement improved the new draft from 64.58% to 81.01%. Native overlay and enlarged joins were inspected. This is an approximate match, and distribution rights remain unverified.
- 2026-12-27: Sony RX10 III / DSC-RX10M3 card https://www.flickr.com/photos/55366415@N08/51245212874/ passed Sony A99 II reuse at 80.87% foreground IoU (4,019/32,926 RGBA pixels differ). The Sony database photo and overlay were reviewed; Flickr displays generic artwork, not a physical-body match.

### Sony RX100, RX100 II and FX30

- Independently captured Flickr cards for RX100 and RX100 II both show the toothed compact icon. Their Sony-only scans selected `cyber-shot-dsc-rx100-vii.svg` at 81.01% foreground IoU (4,727 of 24,200 RGBA pixels differ in each); teeth still differ visibly, so this is approximate rather than pixel-exact. References: https://www.flickr.com/photos/104117049@N03/10117897175/ and https://www.flickr.com/photos/197718856@N08/53940125531/; studies are under `work/camera-vector-studies/sony/cyber-shot-dsc-rx100-reuse/` and `.../cyber-shot-dsc-rx100-ii-reuse/`.
- The FX30 card at https://www.flickr.com/photos/199654393@N06/55678419999/ uses a generic compact illustration unlike the actual body. For a recent model with generic Flickr art, the user authorized a database-based original: `assets/cameras/sony/fx30.svg` follows the 140 × 87 database photograph and its details are approximate. Do not report the generic-card reuse score as the score of this illustration or imply a verified Flickr match. The manifest is not yet integrated into the app.
- The older Sony DSC-T100 card at https://www.flickr.com/photos/11613208@N04/8370041163/ shows generic compact artwork. Reusing `cyber-shot-dsc-h9.svg` scored 83.64% foreground IoU (4,640/25,800 RGBA pixels differ); this is visual similarity to the displayed graphic, not physical accuracy. Evidence is under `work/camera-vector-studies/sony/cyber-shot-dsc-t100-reuse/`.

### 2026-12-27 — Sony reuse and reference checks

- The independently labeled S950, H300 and RX10 IV cards use a generic compact graphic. Sony `cyber-shot-dsc-h9.svg` scored 83.64% foreground IoU on each (4,640 of 25,800 RGBA pixels differ); this compares the graphic, not the physical body. Sources: https://www.flickr.com/photos/146880973@N05/31548563294/ , https://www.flickr.com/photos/co-operativestores/53055997730/ and https://www.flickr.com/photos/23980543@N04/55683779922/ . RX10 III had a different displayed icon, so do not extrapolate between related models.
- The H400 card at https://www.flickr.com/photos/161800217@N06/46591127911/ uses a different generic outline. `cyber-shot-dsc-w800.svg` scored 84.52% IoU, with 4,941 of 30,906 RGBA pixels different. All scores are approximate and do not establish exact identity or physical-camera accuracy; retain the labeled cards and scans in their model study directories.
- Searches found no unused exact-model labeled captures among the earlier pending Sony study directories. Photo captions and similarly named study folders cannot establish camera identity: the F717 and F707 candidate pages named the models in descriptions but their camera fields only said Sony Cybershot. Indexed model-plus-settings snippets are useful leads but still need a loaded, visibly labeled card.
- WX500, V3 and RX10 II each show the generic compact graphic on their separately verified cards and reuse Sony `cyber-shot-dsc-h9.svg` at 83.64% IoU (4,640/25,800 RGBA pixels differ): https://www.flickr.com/photos/154522583@N02/33614409883/ , https://www.flickr.com/photos/195632161@N05/52190490934/ and https://www.flickr.com/photos/royprasad/20543194232/ . ZV-1F and H200 show the generic raised-top outline and use Sony `cyber-shot-dsc-w800.svg` at 84.52% IoU (4,941/30,906 differences): https://www.flickr.com/photos/redcathedral/52425494203/ and https://www.flickr.com/photos/raver_mikey/12946263623/ . Each score describes the displayed graphic rather than the physical camera.
- Sony Alpha 7 uses `a1.svg` at 81.38% IoU (5,676/30,906 RGBA pixels differ); https://www.flickr.com/photos/184517829@N06/51789055817/ labels the card ILCE-7. The Alpha SLT-A77 comparison uses the A77V reference https://www.flickr.com/photos/freddan_6/12934052763/ and `alpha-a99-ii.svg` at 80.87% IoU (4,019/32,926 differences). Sony's shared A77/A77V manual https://www.sony.jp/ichigan/manual_english/A77_manual.pdf identifies A77V as the GPS variant. Results are approximate, not pixel identity.
- W810's separately labeled card https://www.flickr.com/photos/122250135@N06/16018936681/ matches Sony `cyber-shot-dsc-w800.svg` at 84.52% foreground IoU; W190, W210, W270 and P150's separately labeled cards https://www.flickr.com/photos/maryjphotos/4953169410/ , https://www.flickr.com/photos/42833482@N04/4100427829/ , https://www.flickr.com/photos/damongray/5475682093/ and https://www.flickr.com/photos/nepenthes/12875661/ match Sony `cyber-shot-dsc-h9.svg` at 83.64%. These are generic Flickr graphics with nonzero differences, not exact matches or measurements of physical fidelity. H200 detection demonstrates that photo edges can appear before the true icon in proposed crops; visually select the actual card, not the candidate number.

- 2026-12-27: Sony DSC-HX60 and DSC-HX60V have different Flickr camera-card illustrations; verify the exact model instead of assuming GPS variants share artwork. The HX60 card at https://www.flickr.com/photos/ethereal_omega/16397707739/ matched the Sony DSC-W800 vector at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ).

- 2026-12-27: The Sony DSC-HX50 card at https://www.flickr.com/photos/jmenj/31663220587/ uses a generic graphic; Sony DSC-H9 vector reuse reached 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Its actual catalog photo looks different; the percentage measures the displayed graphic, not physical camera fidelity.

- 2026-12-27: The Sony DSC-HX300 Flickr card https://www.flickr.com/photos/112593826@N08/12261447043/ shows a generic compact illustration rather than the physical bridge body; the Sony DSC-H9 vector matches that displayed artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ).

- 2026-12-27: The Sony DSC-P93 card https://www.flickr.com/photos/8494292@N06/512164866/ displays a generic compact graphic; reuse of the Sony DSC-H9 vector yielded 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The database photo shows a different physical body.

- 2026-12-27: Sony DSC-P73 https://www.flickr.com/photos/green_cat/4291098953/ uses a generic Flickr compact graphic; Sony DSC-H9 reuse scores 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Its rounded physical camera body differs from that graphic.

- 2026-12-27: Sony DSC-P41 https://www.flickr.com/photos/11708625@N03/53654949250/ shows the generic compact graphic; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ), with physical body differences from the catalog photo.

- 2026-12-27: Sony DSC-P92 https://www.flickr.com/photos/49368546@N04/4953267673/ shows a generic compact card, matched by Sony DSC-H9 reuse at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the physical body differs.

- 2026-12-27: Sony DSC-P43 https://www.flickr.com/photos/carol_vanzella/4155462555/ shows a generic compact card, matched by Sony DSC-H9 reuse at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the physical body differs.

- 2026-12-27: Sony DSC-P52 https://www.flickr.com/photos/42505993@N00/402932635/ shows a generic compact card; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The actual physical camera differs from that graphic.

- 2026-12-27: Sony DSC-WX7 https://www.flickr.com/photos/91304671@N00/8839210428/ displays the generic raised-viewfinder graphic; Sony DSC-W800 reuse measured 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The database photo shows a different physical body.

- 2026-12-27: Sony DSC-HX30V https://www.flickr.com/photos/82134796@N03/12181349855/ shows the generic compact card; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The physical camera differs from that graphic.

- 2026-12-27: Sony DSC-HX9V https://www.flickr.com/photos/33938770@N05/27862100684/ displays the generic compact graphic; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). This compares displayed artwork, not physical camera fidelity.

- 2026-12-27: Sony DSC-HX7V https://www.flickr.com/photos/jpajares3/5742609267/ displays a generic raised-viewfinder graphic; Sony DSC-W800 reuse measured 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The database photo shows a different physical body.

- 2026-12-27: Sony DSC-W510 https://www.flickr.com/photos/cdeimages/6207579066/ displays the generic compact graphic; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The physical camera differs from the graphic.

- 2026-12-27: Sony DSC-W560 https://www.flickr.com/photos/60393599@N03/7433277060/ displays a generic raised-viewfinder graphic; Sony DSC-W800 reuse measured 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The actual camera body differs.

- 2026-12-27: Sony DSC-W520 https://www.flickr.com/photos/35789106@N08/6795012750/ displays a generic raised-viewfinder graphic; Sony DSC-W800 reuse measured 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The actual camera body differs.

- 2026-12-27: sony/cyber-shot-dsc-w530 card https://www.flickr.com/photos/90479905@N06/9095390444/ displays a generic compact graphic; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The actual camera body differs.

- 2026-12-27: sony/cyber-shot-dsc-w570 card https://www.flickr.com/photos/71836099@N07/6827918048/ displays a generic compact graphic; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The actual camera body differs.

- 2026-12-27: Sony DSC-W620 https://www.flickr.com/photos/dotun55/8020627013/ displays generic raised-viewfinder art; Sony DSC-W800 reuse measured 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ), with physical differences from the database photo.

- 2026-12-27: Sony DSC-W610 https://www.flickr.com/photos/shankaronline/12255805793/ displays generic compact art; Sony DSC-H9 reuse measured 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ), with physical differences from the database photo.

- 2026-12-27: sony/cyber-shot-dsc-wx100 Flickr card https://www.flickr.com/photos/127001696@N02/21583927664/ matched Sony cyber-shot-dsc-w800.svg at 84.52% foreground IoU (4941/30906 different RGBA pixels). The Flickr graphic is generic and differs from the database camera photo.

- 2026-12-27: sony/cyber-shot-dsc-wx9 Flickr card https://www.flickr.com/photos/jayphagan/21331952638/ matched Sony cyber-shot-dsc-h9.svg at 83.64% foreground IoU (4640/25800 different RGBA pixels). The Flickr graphic is generic and differs from the database camera photo.

- 2026-12-27: Auditing the remaining 218 unmapped Sony catalog IDs found no saved exact-model labeled screenshot with a completed Sony-only comparison. Do not treat prefix matches, such as HX400V for HX400 or RX10 variants, as model-specific evidence.

- 2026-12-27: Flickr-indexed metadata camera fields can identify stronger research leads than photo captions, but the live, exact-model camera card and illustration must still be verified before matching.

- 2026-12-27: Sony DSC-WX10 (https://www.flickr.com/photos/pasa/6075264351/) uses a generic raised-top Flickr card; Sony DSC-W800 reuse scored 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The database body differs physically.
- 2026-12-27: Sony DSC-W310, DSC-W330, DSC-W350 and DSC-W380 Flickr cards (https://www.flickr.com/photos/137500046@N03/25461630768/, https://www.flickr.com/photos/dezeneandjoyel/7367528704/, https://www.flickr.com/photos/149006437@N06/35738630242/, https://www.flickr.com/photos/bazzadarambler/8074616548/) each matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). These are approximate comparisons of Flickr's generic artwork, not claims of identical physical bodies.

- 2026-12-27: Sony DSC-H90 (https://www.flickr.com/photos/sftrajan/8279186310/) displays generic raised-top artwork; Sony DSC-W800 reuse scored 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The database body differs physically.
- 2026-12-27: Sony DSC-S2100 (https://www.flickr.com/photos/36900385@N03/13153152833/) and DSC-H55 (https://www.flickr.com/photos/57286185@N04/5352239946/) display generic compact artwork; Sony DSC-H9 reuse scored 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The database bodies differ physically.

- 2026-12-27: Sony DSC-W690 and DSC-TX9 labeled Flickr cards (https://www.flickr.com/photos/145397692@N06/29786240817/ and https://www.flickr.com/photos/cameralabs/5233329149/) show generic raised-top artwork; Sony DSC-W800 reuse scored 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The camera photos differ from these illustrations.
- 2026-12-27: Sony DSC-TX10 and DSC-W370 cards (https://www.flickr.com/photos/30474136@N07/33489564353/ and https://www.flickr.com/photos/56091199@N03/33123632353/) show generic compact artwork; Sony DSC-H9 reuse scored 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). These are approximate graphic matches, not physical camera matches.

- 2026-12-27: Sony DSC-W550 and DSC-S3000 labeled Flickr cards (https://www.flickr.com/photos/136531023@N08/22172754073/ and https://www.flickr.com/photos/xiaolongimnida/9530924386/) show generic raised-top artwork; Sony DSC-W800 reuse scored 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Their physical cameras differ from that graphic.
- 2026-12-27: A photo titled SONY DSC-WX30 (https://www.flickr.com/photos/normalitychallenged/6974691454/) actually displays Panasonic DMC-LX5 in the Flickr camera card; never use the caption as proof of the displayed camera model. A DSC-W320 candidate and DSC-HX100V candidate had no usable camera card and were skipped.

- 2026-12-27: Sony DSC-HX80 card https://www.flickr.com/photos/steve_frenkel/55572008839/ shows generic compact artwork; Sony DSC-H9 reuse scored 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The actual database camera is physically different.

- 2026-12-27: When a long Flickr description hides the camera card and native scrolling fails, wait until the model metadata loads, use Chrome Find for the exact camera label, and verify that the model label and full icon are visible before capture. Chrome may highlight the label; ensure the icon itself is unaffected, and do not change photo zoom.
- 2026-12-27: Sony DSC-W630 and DSC-WX50 cards (https://www.flickr.com/photos/camaro27/9766741972/ and https://www.flickr.com/photos/28492001@N06/15225107251/) show generic raised-top artwork; Sony DSC-W800 reuse scored 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Their database photos differ physically.

- 2026-12-27: Sony DSC-WX1, DSC-W80, DSC-W710 and DSC-W730 labeled Flickr cards (https://www.flickr.com/photos/82111456@N02/8394318733/, https://www.flickr.com/photos/45279817@N04/4159202601/, https://www.flickr.com/photos/135753084@N02/23856957303/, https://www.flickr.com/photos/73162879@N06/30096385588/) each showed a detailed rectangular compact illustration; Sony DSC-H9-named SVG scored 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Its filename does not describe its depicted shape; inspect the actual crop and SVG render instead of inferring from filenames. Database bodies differ from the shared illustration.

- 2026-12-27: Labeled Sony DSC-WX220 and DSC-WX150 Flickr cards (https://www.flickr.com/photos/33497841@N02/32230062342/ and https://www.flickr.com/photos/72059235@N00/47378933451/) matched Sony DSC-W800 SVG at 84.52% foreground IoU (4,941 / 30,906 differing RGBA pixels). The generic artwork differs physically from the database photos.
- 2026-12-27: Labeled Sony DSC-HX100V and DSC-W120 Flickr cards (https://www.flickr.com/photos/60179301@N00/6865135531/ and https://www.flickr.com/photos/16989146@N06/4509506002/) matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 differing RGBA pixels). These are approximate matches to the displayed generic icon; the database photographs show different bodies.

- 2026-12-27: Sony DSC-W55, W35, W100 and W290 Flickr camera cards (https://www.flickr.com/photos/67902338@N06/6697423497/, https://www.flickr.com/photos/8150716@N04/2741325449/, https://www.flickr.com/photos/42546226@N08/3941612597/, https://www.flickr.com/photos/38795277@N05/5587445469/) each matched the Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Physical camera details differ from Flickr's generic art.
- 2026-12-27: Sony DSC-WX5 card https://www.flickr.com/photos/105106606@N05/10226495853/ matched Sony DSC-W800 SVG at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The generic artwork differs physically from the database image.

- 2026-12-27: Sony DSC-HX1 and DSC-P200 labeled Flickr cards (https://www.flickr.com/photos/41000732@N04/5731090570/ and https://www.flickr.com/photos/babairan/3977039283/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Flickr's shared generic icon does not reproduce the physical cameras.

- 2026-12-27: Sony DSC-W110, TX7 and W220 labeled Flickr cards (https://www.flickr.com/photos/50195097@N03/5831600963/, https://www.flickr.com/photos/cameralabs/4463099609/, https://www.flickr.com/photos/54360758@N06/5032204051/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Their physical database photos differ from the shared icon.

- 2026-12-27: Sony DSC-W230, T70 and T300 labeled Flickr cards (https://www.flickr.com/photos/60756254@N07/5802111797/, https://www.flickr.com/photos/7951798@N04/2297248386/, https://www.flickr.com/photos/36813683@N03/3399592314/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the actual camera bodies differ from the generic graphic.
- 2026-12-27: The database DSC-W300 image visibly says 7.2 megapixels, whereas Sony's W300 announcement specifies 13.6 megapixels (https://sony.mediaroom.com/2008-02-25-New-Sony-Cyber-Shot-Digital-Camera-is-a-Megapixel-Powerhouse). Treat the database image as suspect; the Flickr comparison at https://www.flickr.com/photos/51035661423@N01/3303579087/ scored 83.64%, but the model is not accepted until the source photo discrepancy is resolved.

- 2026-12-27: Sony DSC-T200 Flickr card https://www.flickr.com/photos/9036889@N06/4618065882/ matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The physical camera's lens arrangement differs from the generic graphic.

- 2026-12-27: Sony DSC-S700, W1 and S730 Flickr cards (https://www.flickr.com/photos/30647744@N00/3126306999/, https://www.flickr.com/photos/43871333@N03/4035167775/, https://www.flickr.com/photos/26089980@N05/3047084799/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The generic graphic omits physical details in the database photos.

- 2026-12-27: Sony DSC-S750, S40 and S60 labeled Flickr cards (https://www.flickr.com/photos/52126188@N02/4802510024/, https://www.flickr.com/photos/oceancreep/20649248/, https://www.flickr.com/photos/8536261@N07/3658951615/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Their physical cameras differ from the generic graphic.

- 2026-12-27: Sony DSC-S80 Flickr card https://www.flickr.com/photos/33917790@N00/110323484/ matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The physical camera differs from the generic graphic.

- 2026-12-27: Sony DSC-P100, P10 and P72 labeled Flickr cards (https://www.flickr.com/photos/bradleypjohnson/206544455/, https://www.flickr.com/photos/vitor107/71532635/, https://www.flickr.com/photos/39222685@N00/1377806248/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The generic illustration differs from the database camera photos. Two P72 candidate pages had no camera card; the third provided the required exact-model evidence.

- 2026-12-27: Sony DSC-W7 Flickr card https://www.flickr.com/photos/proimos/3406040465/ matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The icon is generic and simplifies the database camera photo.

- 2026-12-27: Sony DSC-W30, W50, W70 and W90 cards (https://www.flickr.com/photos/36215017@N00/185306236/, https://www.flickr.com/photos/pitzyper/2930196202/, https://www.flickr.com/photos/24293932@N00/4687037205/, https://www.flickr.com/photos/cedarbend/2338796760/) matched Sony DSC-H9 artwork at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The Flickr illustrations simplify the physical camera details.

- 2026-12-27: Sony DSC-W12 Flickr card https://www.flickr.com/photos/87374213@N00/12746989/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the generic graphic differs from the database camera photo.

- 2026-12-27: Sony DSC-W170 Flickr card https://www.flickr.com/photos/24205667@N03/4607277083/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the generic graphic differs from the database camera photo.

- 2026-12-27: Sony DSC-T20 Flickr card https://www.flickr.com/photos/25814320@N02/2813120451/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). The real camera has an upper-corner lens unlike Flickr's generic icon.

- 2026-12-27: Sony DSC-T30 Flickr card https://www.flickr.com/photos/98719591@N00/224018041/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); Flickr's generic illustration differs from the physical camera.

- 2026-12-27: Sony DSC-T50 Flickr card https://www.flickr.com/photos/9193052@N03/2544500287/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); Flickr's generic illustration differs from the camera's closed lens cover.

- 2026-12-27: Sony DSC-T1 Flickr card https://www.flickr.com/photos/46261842@N00/50257242/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); Flickr's generic illustration differs from the sliding-cover camera.

- 2026-12-27: Sony DSC-T5 Flickr card https://www.flickr.com/photos/24183489@N00/344402358/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the real camera's upper-corner lens differs from Flickr's generic illustration.

- 2026-12-27: Sony DSC-W130 Flickr card https://www.flickr.com/photos/landii/5102753677/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the reference is a generic camera illustration.

- 2026-12-27: Sony DSC-W180 Flickr card https://www.flickr.com/photos/53301297@N00/4692672370/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the Flickr icon simplifies the actual compact body.

- 2026-12-27: Sony DSC-P32 Flickr card https://www.flickr.com/photos/serhen/268074128/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the Flickr icon is generic, unlike the database camera photo.

- 2026-12-27: Sony DSC-P120 Flickr card https://www.flickr.com/photos/90238280@N00/95698117/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the reference uses a generic camera illustration.

- 2026-12-27: Sony DSC-R1 Flickr card https://www.flickr.com/photos/62295966@N07/8233470432/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); Flickr's generic compact illustration differs markedly from the real bridge camera.

- 2026-12-27: Sony DSC-L1 Flickr card https://www.flickr.com/photos/19349404@N00/9569240024/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the actual long, narrow camera differs from Flickr's generic illustration.

- 2026-12-27: Sony DSC-H20 Flickr card https://www.flickr.com/photos/10500285@N04/4385632361/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the generic graphic differs from the physical camera.

- 2026-12-27: Sony DSC-H3 Flickr card https://www.flickr.com/photos/25422862@N02/8289881326/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the reference uses a generic camera illustration.

- 2026-12-27: Sony DSC-H7 Flickr card https://www.flickr.com/photos/astrojr/2007065581/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the actual bridge camera differs considerably from Flickr's generic compact icon.

- 2026-12-27: Sony DSC-S2000 Flickr card https://www.flickr.com/photos/66151649@N02/24810863159/ matched Sony DSC-W800 SVG at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ); Flickr's generic graphic differs from the physical camera.

- 2026-12-27: Sony DSC-W580 Flickr card https://www.flickr.com/photos/57286185@N04/6863820495/ matched Sony DSC-W800 SVG at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ); the Flickr reference uses a generic raised-top illustration.

- 2026-12-27: Sony DSC-T90 Flickr card https://www.flickr.com/photos/7736364@N05/3976932892/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the physical lens and body differ from the generic Flickr illustration.

- 2026-12-27: Sony DSC-T900 Flickr card https://www.flickr.com/photos/128326674@N06/15701200013/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); Flickr's generic illustration differs from the actual sliding-cover camera.

- 2026-12-27: Sony DSC-TX1 Flickr card https://www.flickr.com/photos/33029569@N00/6254444567/ matched Sony DSC-H9 SVG at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ); the reference uses a generic camera illustration.

- 2026-12-27: Sony DSC-TX100V Flickr card https://www.flickr.com/photos/61266278@N00/8088345644/ matched Sony DSC-W800 SVG at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ); the generic Flickr icon differs from the physical compact body.

- 2026-12-27: For a Sony batch, the catalog and mapping manifest identified 142 models still unmapped. Batch candidate rendering by crop dimensions and background can reduce repeated rendering, but each model still requires its own verified labeled Flickr card, database photo, score and visual review. The DSC-W300 remains blocked because its database photo appears inconsistent with the model's specifications. The dedicated Chrome window was active for another task, so new reference captures were deferred rather than interrupting it.

- 2026-12-27: A two-reference batch scan of previously verified DSC-T20 and DSC-W170 crops reproduced their individual rankings and 83.64% scores. Batch scanning does not establish model identity or eliminate per-model visual review. Regenerate a queue from the current catalog and mappings before each batch; candidate URLs are unverified until the displayed camera card is checked.

- 2026-12-27: A batch of Sony DSC-HX10V, DSC-S980, DSC-W150 and DSC-W115 Flickr cards was scored with shared rendering; separately reviewed Sony DSC-W125 used the same asset. Each independently verified card matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ), with small alignment and antialiasing differences. Flickr's generic artwork differs from physical camera photos. A Finder or EXIF photo lead does not establish a visible Flickr camera card; an HX10V candidate returned 404 while a second photo supplied a usable card. Exact IDs are essential: DSC-T3 and DSC-T30 study folders are not interchangeable. Forty-four additional candidate URLs were researched but remain unverified.
  The reviewed photo pages were https://www.flickr.com/photos/78797573@N00/12340151834/ (HX10V), https://www.flickr.com/photos/138925529@N08/26597531115/ (S980), https://www.flickr.com/photos/78404784@N07/15440760760/ (W150), https://www.flickr.com/photos/piers_brown/3993491587/ (W115), and https://www.flickr.com/photos/9666479@N02/2949476212/ (W125).

- 2026-12-27: Sony DSC-WX60, DSC-S5000 and DSC-T110 labeled Flickr references matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 different RGBA pixels); DSC-RX10 and DSC-TX5 matched Sony DSC-H9 at 83.64% (4,640 / 25,800 differ). Reviewed native and enlarged overlays show small alignment and antialiasing differences; these are approximate matches to generic Flickr illustrations, not physical camera likenesses. Their photo pages were https://www.flickr.com/photos/111041848@N03/12665713503/, https://www.flickr.com/photos/75531279@N05/8459987437/, https://www.flickr.com/photos/34728058@N08/8616462184/, https://www.flickr.com/photos/68359921@N08/26218225041/, and https://www.flickr.com/photos/51930963@N02/6010096676/ respectively. The W215 capture was dimmed and rejected; recapture before scoring. The W300 local database image states 7.2 MP and is byte-identical to W110/W125 images, so it cannot verify the 13.6 MP W300.

- 2026-12-27: Sony DSC-T99 Flickr card https://www.flickr.com/photos/146390802@N05/30402870593/ matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ); Sony DSC-S930 https://www.flickr.com/photos/15001405@N06/11998093786/ matched DSC-H9 at 83.64% (4,640 / 25,800 differ). Both are approximate generic icons, with remaining edge and antialiasing differences.

- 2026-12-27: Sony DSC-W215 initial display capture was dimmed and unusable; a second verified undimmed capture from https://www.flickr.com/photos/33831399@N04/4405576185/ matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Review capture brightness before scoring; the match remains approximate.

- 2026-12-27: Sony DSC-W275 https://www.flickr.com/photos/15218964@N00/7602545724/ and DSC-T500 https://www.flickr.com/photos/45673145@N00/5220602624/ each matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× reviews found minor line and antialiasing offsets; the generic Flickr icons differ from the physical camera bodies.

- 2026-12-27: Sony DSC-W85 Flickr card https://www.flickr.com/photos/17416832@N00/3432431599/ matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Its database image identifies the 7.2 MP model. Native and 4× review showed small line and edge differences; Flickr's generic illustration differs from the physical camera. A DSC-G1 photo lead displayed no camera card, so it remains unverified.

- 2026-12-27: Sony DSC-T10 https://www.flickr.com/photos/70661745@N00/493687343/, DSC-W200 https://www.flickr.com/photos/38226774@N00/9102097467/ and DSC-S600 https://www.flickr.com/photos/20532289@N00/2469155417/ each matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× review showed minor edge and antialiasing differences. Flickr's generic artwork differs from the physical models, notably the T10's sliding cover. Camera cards can appear after the rest of the Flickr page loads; allow the card to finish loading before rejecting a reference.

- 2026-12-27: Sony DSC-N2 https://www.flickr.com/photos/9024682@N06/4031312614/, DSC-T7 https://www.flickr.com/photos/33425911@N06/9768042121/, DSC-N1 https://www.flickr.com/photos/101561334@N08/10324545923/ and DSC-M2 https://www.flickr.com/photos/10978503@N00/917652751/ each matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× review showed small alignment and antialiasing differences; Flickr uses generic artwork even for the tall, video-style M2. The W40 and S90 candidate photo URLs returned 404 and require alternate references.

- 2026-12-27: Sony DSC-W5 https://www.flickr.com/photos/35188692@N00/143210068/, DSC-T33 https://www.flickr.com/photos/28143834@N00/3516108261/, DSC-T11 https://www.flickr.com/photos/71912190@N00/152357334/, DSC-T3 https://www.flickr.com/photos/58668959@N00/313357093/, DSC-M1 https://www.flickr.com/photos/airbeagle/446927777/ and DSC-F88 https://www.flickr.com/photos/8552491@N07/754644129/ each matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× reviews showed edge and antialiasing differences; Flickr uses a generic compact even for the vertical M1 and sliding-cover cameras. Saved-study audit found no additional eligible unmapped model; don't mistake ZV-1 II for ZV-1. DSC-P12's database image is identical to DSC-P2 and marked 2.0 MP despite the P12's 5.2 MP catalog specification, so obtain a reliable photo before acceptance. S650/S700 share an image and need verification. A U50 photo caption names the model but the page did not display a camera card; the DSC-V1 photo lead returned 404.

- 2026-12-27: Sony DSC-P8 https://www.flickr.com/photos/8234034@N05/2777114621/, Mavica CD500 https://www.flickr.com/photos/28192603@N03/3387745215/, DSC-U30 https://www.flickr.com/photos/94187100@N00/25828706/ and DSC-U40 https://www.flickr.com/photos/perke/182174039/ each matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× reviews showed small stroke and antialiasing differences; Flickr uses generic artwork that differs from the physical bodies. Sony confirms MVC-CD500 is the Mavica CD500 (https://www.sony.com/electronics/support/cameras-camcorders-digital-cameras/mvc-cd500). Photo captions naming DSC-S75 or DSC-P7 are insufficient when Flickr labels the camera only Sony Cybershot; obtain model-specific card evidence.

- 2026-12-27: Sony DSC-WX70 https://www.flickr.com/photos/83787403@N08/8256996562/ matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Native and 4× comparison showed modest body-edge, line and antialiasing offsets. A DSC-S650 capture showed the wrong display, so inspect each screenshot for the labeled card before cropping; its duplicated S700 database photo also remains unverified.

- 2026-12-27: Sony DSC-TX66 https://www.flickr.com/photos/60088208@N06/9978356354/ and DSC-TX200V https://www.flickr.com/photos/20266194@N00/14779665597/ each matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Native and 4× review showed small edge, stroke and antialiasing offsets. The TX66 database photo shows its lens cover closed; absence of circular features in that photo is expected. The generic Flickr artwork differs from both physical cameras. A QX100 photo candidate returned 404.

- 2026-12-27: Sony DSC-TF1 https://www.flickr.com/photos/38880169@N03/15518203617/ matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Sony SLT-A35 https://www.flickr.com/photos/57999093@N04/52000253828/ and DSLR-A390 https://www.flickr.com/photos/187097222@N05/51515300988/ matched Sony Alpha A99 II at 80.87% (4,019 and 4,032 / 32,926 RGBA pixels differ respectively). Native and 4× reviews found body, edge and antialiasing offsets; these are approximate matches. The DSLR-A560 photo lead returned 404. DSC-P12's database photo is confirmed incorrect (it is DSC-P2, marked 2.0 MP, versus P12's 5 MP); S650's duplicate image remains unresolved. Avoid marking either database photo verified without model-specific evidence.

- 2026-12-27: Sony SLT-A33 https://www.flickr.com/photos/jonasdecarvalho/6343763162/ matched Sony Alpha A99 II at 80.87% foreground IoU (4,019 / 32,926 RGBA pixels differ). Native and 4× review found differences around the top control, shoulders, lens rings and grip; this is an approximate match. Its database image shows the body without a lens, so assess the labeled Flickr illustration separately.

- 2026-12-27: Sony NEX-5 https://www.flickr.com/photos/76696276@N00/5946559473/ matched Sony NEX-6 at 81.34% foreground IoU (5,812 / 24,200 RGBA pixels differ). Native and 4× review found lens-ring, control and edge alignment and antialiasing differences; the result is approximate. The corresponding database photo was inspected.

- 2026-12-27: Sony DSLR-A450 https://www.flickr.com/photos/96799800@N07/8932817695/ matched Sony Alpha A99 II at 80.87% foreground IoU (4,019 / 32,926 RGBA pixels differ). Native and 4× review showed differences in shoulders, top control, lens rings, grip and antialiasing. The inspected database image is marked A450.

- 2026-12-27: Sony DSLR-A290 https://www.flickr.com/photos/126654539@N08/19655856036/ matched Sony Alpha A99 II at 80.87% foreground IoU (4,019 / 32,926 RGBA pixels differ). Native and 4× review showed shoulder, right edge and antialiasing offsets. W360 and W320 candidate pages did not show a labeled camera card; seek alternate references.

- 2026-12-27: Sony DSC-S800 https://www.flickr.com/photos/11309626@N02/2327060794/ matched Sony DSC-H9 at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ). Native and 4× review showed small alignment and antialiasing offsets. The Flickr illustration is generic and differs from the inspected physical camera. DSC-U20 candidate card says only Sony Cybershot U, insufficient for exact model identification. DSLR-A380 candidate returned 404. Keep the pointer and its shadow away from the icon when taking screenshots.

- 2026-12-27: Sony DSLR-A300 https://www.flickr.com/photos/nielsautos/13967178549/ matched Sony Alpha A99 II at 80.87% foreground IoU (4,019 / 32,926 RGBA pixels differ). Native and 4× review showed shoulder, control, lens and grip offsets. The first screenshot was invalid because the pointer shadow overlapped the icon; a clean recapture fixed it.

- 2026-12-27: DSC-S45 https://www.flickr.com/photos/rexandsharkey/161948256/ matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). The Flickr card shows DSC-S45 without the manufacturer; the exact model uniquely matches the catalog entry, whose inspected photo bears Sony branding. Native and 4× review showed body-edge and antialiasing differences. DSC-F717 candidate card only labels Sony Cybershot, and D770 candidate returned 404.

- 2026-12-27: Sony DSC-P1 https://www.flickr.com/photos/12502065@N00/522084993/ matched Sony DSC-W800 at 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ). Native and 4× review showed right shoulder, stroke and antialiasing offsets. The photo subject is a different camera; the Flickr card identifies the camera used to take it.

## 2026-12-27 — Sony: 52 further mappings, 43 blocked

Outcome: Sony coverage rose from 247 to 299 of 342 models, all by reusing existing Sony SVGs. Each model had its own labeled card, database photo and scan; labels, renders and overlays were reviewed. Icon crops were byte-identical within each group below, so the five distinct comparisons were inspected magnified. Differences are small edge, shoulder, stroke and antialiasing offsets. These match Flickr's shared artwork, not the physical cameras. The manifest is not consumed by the app yet, and usage rights remain unresolved.

- `cyber-shot-dsc-h9.svg`, 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ): rx1r-iii (Sony DSC-RX1RM3, https://www.flickr.com/photos/41634028@N07/55509735199/); fx2 (Sony ILME-FX2, https://www.flickr.com/photos/198924748@N04/55622194804/); cyber-shot-dsc-hx5 (Sony DSC-HX5V, https://www.flickr.com/photos/184774845@N02/53466427416/); cyber-shot-dsc-rx1r (Sony DSC-RX1R, https://www.flickr.com/photos/21716768@N08/55656387196/); zv-1 (Sony ZV-1, https://www.flickr.com/photos/52854099@N00/53207786516/); cyber-shot-dsc-qx10 (Sony DSC-QX10, https://www.flickr.com/photos/49432180@N07/15338577970/); cyber-shot-dsc-w320 (Sony DSC-W320, https://www.flickr.com/photos/36443435@N08/5001445912/); cyber-shot-dsc-g3 (Sony DSC-G3, https://www.flickr.com/photos/11347703@N07/4576722335/); cyber-shot-dsc-s780 (Sony DSC-S780, https://www.flickr.com/photos/142422953@N04/29366796705/); cyber-shot-dsc-t77 (Sony DSC-T77, https://www.flickr.com/photos/154680424@N05/36959535966/); cyber-shot-dsc-t700 (Sony DSC-T700, https://www.flickr.com/photos/144334424@N05/30882784922/); cyber-shot-dsc-t2 (Sony DSC-T2, https://www.flickr.com/photos/45040144@N06/4822231325/); cyber-shot-dsc-g1 (Sony DSC-G1, https://www.flickr.com/photos/47485381@N07/4352000212/); cyber-shot-dsc-w40 (Sony DSC-W40, https://www.flickr.com/photos/142386150@N05/26868811333/); cyber-shot-dsc-w17 (Sony DSC-W17, https://www.flickr.com/photos/151786079@N02/36670669072/); cyber-shot-dsc-s90 (Sony DSC-S90, https://www.flickr.com/photos/148729294@N07/28043364987/); cyber-shot-dsc-v1 (Sony DSC-V1, https://www.flickr.com/photos/52466476@N00/16863930990/); cyber-shot-dsc-u60 (Sony DSC-U60, https://www.flickr.com/photos/34224096@N00/4162773290/); mavica-cd350 (Sony MVC-CD350, https://www.flickr.com/photos/145266172@N04/52004807235/); cyber-shot-dsc-u50 (Sony DSC-U50, https://www.flickr.com/photos/25919142@N05/2481297896/); cyber-shot-dsc-rx1 (Sony DSC-RX1, https://www.flickr.com/photos/20930176@N06/30204086142/); cyber-shot-dsc-hx400 (Sony DSC-HX400V, https://www.flickr.com/photos/197901868@N05/53580856676/).
- `cyber-shot-dsc-w800.svg`, 84.52% foreground IoU (4,941 / 30,906 RGBA pixels differ): cyber-shot-dsc-qx1 (Sony ILCE-QX1, https://www.flickr.com/photos/147023660@N06/54200439847/); cyber-shot-dsc-qx30 (Sony DSC-QX30, https://www.flickr.com/photos/smartcamclub/16277873903/); cyber-shot-dsc-qx100 (Sony DSC-QX100, https://www.flickr.com/photos/fmf_photo/15860137078/); alpha-dslr-a560 (Sony DSLR-A560, https://www.flickr.com/photos/fcmont/13357128835/); cyber-shot-dsc-h100 (Sony DSC-H100, https://www.flickr.com/photos/lukazbrazukaz/8717198557/); cyber-shot-dsc-w670 (Sony DSC-W670, https://www.flickr.com/photos/50490839@N02/7483581980/); cyber-shot-dsc-j10 (Sony DSC-J10, https://www.flickr.com/photos/66704170@N04/6072146860/); cyber-shot-dsc-wx30 (Sony DSC-WX30, https://www.flickr.com/photos/16728772@N07/7180520176/); cyber-shot-dsc-tx55 (Sony DSC-TX55, https://www.flickr.com/photos/kegriffiths/7280765290/); cyber-shot-dsc-w360 (Sony DSC-W360, https://www.flickr.com/photos/59836982@N04/5468072658/); cyber-shot-dsc-hx95 (Sony DSC-HX95, https://www.flickr.com/photos/iainh124a/49667196486/); mavica-fd-88 (Sony MVC-FD88, https://www.flickr.com/photos/searchofbeauty/30259948421/); mavica-fd-200 (Sony MVC-FD200, https://www.flickr.com/photos/57791979@N07/31716844796/); mavica-fd-97 (Sony MAVICA FD97, https://www.flickr.com/photos/184342220@N03/48857297763/); mavica-cd200 (Sony CD MAVICA CD200, https://www.flickr.com/photos/184342220@N03/52234518406/); mavica-fd-75 (Sony MVC-FD75, https://www.flickr.com/photos/cgalves/53328496125/); mavica-fd-81 (Sony Mavica FD81, https://www.flickr.com/photos/fotorus/13545145934/); mavica-fd-100 (Sony Mavica FD-100, https://www.flickr.com/photos/guyseye/6470163507/); cyber-shot-dsc-p5 (Sony CYBER-SHOT DSC-P5, https://www.flickr.com/photos/daynov/404732135/).
- `a1.svg`, 81.38% foreground IoU (7,435 RGBA pixels differ): a1-ii (Sony ILCE-1M2, https://www.flickr.com/photos/44034115@N08/55730202645/); a9-iii (Sony ILCE-9M3, https://www.flickr.com/photos/33001009@N03/55723120691/).
- `a6600.svg`, 89.23% foreground IoU (5,505 RGBA pixels differ): alpha-nex-3 (Sony NEX-3, https://www.flickr.com/photos/21319001@N03/55730269505/); cyber-shot-dsc-rx1r-ii (Sony DSC-RX1RM2, https://www.flickr.com/photos/202573024@N07/54948059762/); alpha-a3000 (Sony ILCE-3000, https://www.flickr.com/photos/schano/29093853675/).
- `alpha-a99-ii.svg`, 80.87% foreground IoU (5,521 RGBA pixels differ): alpha-dslr-a230 (Sony DSLR-A230, https://www.flickr.com/photos/71062623@N00/49331276292/); alpha-dslr-a380 (Sony DSLR-A380, https://www.flickr.com/photos/142276056@N02/55189434218/); alpha-dslr-a500 (Sony DSLR-A500, https://www.flickr.com/photos/38730049@N08/50203634617/); alpha-slt-a55 (Sony SLT-A55V, https://www.flickr.com/photos/53600719@N07/9360915869/); alpha-slt-a99 (Sony SLT-A99V, https://www.flickr.com/photos/200433155@N06/53637630527/); alpha-slt-a65 (Sony SLT-A65V, https://www.flickr.com/photos/197063074@N06/52661871526/).

- GPS variants: A55, A65, A99, HX5 and HX400 use cards for their V models, following the earlier A77/A77V precedent. Search results for Sony's HX5/HX5V handbook and HX400/HX400V help guide present V as the GPS version; for the SLT models the evidence was secondary (Wikipedia, a Sony community post), not a Sony manual. This departs from the earlier caution about HX400V, so revisit these five if exact-name evidence is required.
- HX95 shares its database photo file with HX99. `cyber-shot-dsc-qx1` displays as ILCE-QX1 on Flickr.
- Blocked, placeholder database image (nine byte-identical grey icons): P3, F55, D700, D770, FD-71, FD-73, FD-83, FD-85, FD-87. Hash database images to find placeholders and duplicates before searching Flickr.
- Blocked, wrong or unverified database image: W300, P12, S650.
- Blocked, no exact card found: FX77, F77, P2, P7, P9, P20, P30, P31, P50, P51, P71, U10, U20, S30, S50, S70, S75, S85, F505, F505V, F55V, F707, F717, CD250, CD300, CD400, CD1000, FD-90, FD-91, FD-92, FD-95. Cards for these cameras generally name only the family (Cybershot, Cybershot U, CD MAVICA, FDMAVICA). Exact cards are rare exceptions, as found for P5, FD-75, FD-81, FD-97, FD-100 and CD200.
- Finding references: Camera Finder pages (`/cameras/sony/<exif-model>`) list photos for many models, but some listed photos show another camera, so check each card. For models without a Finder page, Flickr text search for the EXIF name (such as DSC-QX30 or ILCE-3000) found cards. Both `span.ui-illustration-camera` title and the visible label must match.
- Capture without a full-screen screenshot: a Claude in Chrome zoom capture of the card region, saved to disk, produced a lossless PNG at the native 2× scale and reproduced earlier scores exactly. A reduced-scale screenshot in the same tab changed the coordinate frame and broke later region captures; use a fresh tab. Widen the region when a long model name would be clipped.

## 2026-12-27 — Sony: final 43 mappings, 33 by family card only

Outcome: the Sony manifest covers all 342 catalog models. This supersedes the blocked lists in the previous entry. The user asked to complete the remaining models after being offered family-level cards, so 35 of these (33 family-card, 2 by resemblance) do NOT meet the exact-model Flickr rule. This applies to these models only and is not a general relaxation. Usage rights and application integration remain unresolved.

- Exact labeled cards (8): cyber-shot-dsc-d700 (Sony DSC-D700, cyber-shot-dsc-f828.svg 81.01%, https://www.flickr.com/photos/103845967@N06/10562922104/); cyber-shot-dsc-d770 (Sony DSC-D770, cyber-shot-dsc-h9.svg 83.64%, https://www.flickr.com/photos/148562426@N08/34591212884/); cyber-shot-dsc-p12 (Sony DSC-P12, cyber-shot-dsc-h9.svg 83.64%, https://www.flickr.com/photos/146109750@N04/31183901882/); cyber-shot-dsc-s650 (Sony DSC-S650, cyber-shot-dsc-h9.svg 83.64%, https://www.flickr.com/photos/62534701@N07/8646068457/); cyber-shot-dsc-w300 (Sony DSC-W300, cyber-shot-dsc-h9.svg 83.64%, https://www.flickr.com/photos/157682695@N05/26202824139/); cyber-shot-dsc-f505 (Sony Cybershot DSC-F505, cyber-shot-dsc-w800.svg 84.52%, https://www.flickr.com/photos/hereistom/8220910477/); mavica-fd-87 (Sony FD Mavica MVC-FD87, cyber-shot-dsc-w800.svg 84.52%, https://www.flickr.com/photos/mobilene/14082474853/); mavica-fd-90 (Sony MAVICA FD-90, cyber-shot-dsc-w800.svg 84.52%, https://www.flickr.com/photos/205236351@N06/55720124406/).
- Of those, D700, D770, FD-87, W300, P12 and S650 were accepted on the Flickr card alone: their database image is a placeholder, a different camera or unverified, and was not replaced.
- Family-card matches (33), all `cyber-shot-dsc-h9.svg` at 83.64% foreground IoU (4,640 / 25,800 RGBA pixels differ):
  - Sony Cybershot (https://www.flickr.com/photos/mikakos/52183475968/): cyber-shot-dsc-fx77, cyber-shot-dsc-f77, cyber-shot-dsc-p2, cyber-shot-dsc-p3, cyber-shot-dsc-p7, cyber-shot-dsc-p9, cyber-shot-dsc-p20, cyber-shot-dsc-p30, cyber-shot-dsc-p31, cyber-shot-dsc-p50, cyber-shot-dsc-p51, cyber-shot-dsc-p71, cyber-shot-dsc-s30, cyber-shot-dsc-s50, cyber-shot-dsc-s70, cyber-shot-dsc-s75, cyber-shot-dsc-s85, cyber-shot-dsc-f505v, cyber-shot-dsc-f55, cyber-shot-dsc-f55v (assumed).
  - Sony Cybershot U (https://www.flickr.com/photos/isdky/252810788/): cyber-shot-dsc-u10, cyber-shot-dsc-u20.
  - Sony CD MAVICA (https://www.flickr.com/photos/tomtullis/27043726642/): mavica-cd250, mavica-cd300, mavica-cd400.
  - Sony MAVICA (https://www.flickr.com/photos/caving/3045220383/): mavica-cd1000.
  - Sony FDMAVICA (https://www.flickr.com/photos/eremine/3774631849/): mavica-fd-71 (assumed), mavica-fd-73 (assumed), mavica-fd-83 (assumed), mavica-fd-91 (assumed), mavica-fd-92.
  - Sony DigitalMAVICA (https://www.flickr.com/photos/42411496@N00/441496053/): mavica-fd-85, mavica-fd-95.
- F707 and F717 use `cyber-shot-dsc-f828.svg` at the user's direction because it resembles the bodies. Searches found only family-named Flickr cards, whose compact icon it does not match, so no Flickr score is claimed. The entries were edited directly, since `accept` records only the top-ranked match.
- "Assumed" means no Flickr card for that model was found, even at family level. The others rest on searches for the model returning family-named cards; the photo does not prove which model took it. Each study `evidence.json` records this in `match_basis`. Replace any of these if an exact card appears.
- The compact artwork does not resemble several of these bodies, notably F505V, CD1000, FD-91 and FD-95. When exact cards were found for F505, FD-87 and FD-90 they showed the generic SLR-shaped icon instead, so family matches may differ from what an exact card would show.
- Finding references: searching for the way a card might phrase the model ("Mavica FD-90", "Cybershot DSC-F505") found exact cards that EXIF-style searches had missed.

## 2026-12-28 — Nikon: four new illustrations, six models recorded

Outcome: Nikon had no illustrations. Four were drawn and saved in `assets/cameras/nikon/`; two models reuse Sony SVGs. 6 of 306 catalog models are recorded in `model-illustrations.json`, each with its own labeled card. None is pixel-identical. The manifest is not consumed by the app, and usage rights remain unresolved.

| Model | Flickr card | SVG | Foreground IoU | RGBA pixels that differ |
|---|---|---|---|---|
| z9 | Nikon Z 9, https://www.flickr.com/photos/136284852@N05/52619049007/ | `z9.svg` | 84.62% | 8,650 / 41,616 |
| d750 | Nikon D750, https://www.flickr.com/photos/42226350@N05/55730251251/ | `d750.svg` | 85.35% | 6,080 / 33,330 |
| df | Nikon Df, https://www.flickr.com/photos/44116118@N00/32402995398/ | `df.svg` | 85.54% | 8,836 / 31,557 |
| coolpix-p900 | Nikon Coolpix P900, https://www.flickr.com/photos/160128092@N05/55720410041/ | `coolpix-p900.svg` | 85.16% | 5,679 / 30,704 |
| z6-ii | Nikon Z 6_2, https://www.flickr.com/photos/71424259@N03/55728707785/ | `../sony/a6600.svg` | 89.23% | 5,505 |
| coolpix-p1100 | Nikon CORPORATION COOLPIX P1100, https://www.flickr.com/photos/202377062@N03/55724606212/ | `../sony/cyber-shot-dsc-w800.svg` | 84.52% | 4,941 |

- Flickr picks the illustration with name rules in its public `exif-camera-map` script, not per model. The first match wins, tested on the displayed camera name. Nikon rules, in order: `Nikon CoolPix` → NikonCoolPix4600; `Nikon DF` → NikonDF; `Nikon D[1-5][a-z]?$` → NikonD3-4-5; `Nikon D` → NikonD100; `Nikon Z 9` → NikonD3-4-5. With no match the camera type decides (Mirrorless → PanasonicLumixGF1, Point and Shoot → CanonPowerShotSD100), otherwise `generic`. Read these rules before searching for references: they show how many distinct drawings a manufacturer needs.
- Eight live Nikon cards agreed with the rules, including D6 → NikonD100 and Coolpix P510 → NikonCoolPix4600, which were checked but not captured or recorded.
- The displayed name matters: "Nikon CORPORATION COOLPIX P1100" misses the Coolpix rule and shows `generic`. Newer Coolpix models may do the same, so a catalog name alone does not settle them.
- The asset name is in the inline `--camera-illustration` style of `span.ui-illustration-camera`. It is filled in by script, so it is absent from the page source.
- Camera Finder pages list some photos taken with other cameras: the D5 page led to a D6 and the Coolpix A page to a Canon EOS R5.
- The database photos established each model's features. The final geometry was fitted to the Flickr captures, so these are close reconstructions. The Coolpix P900 is a bridge camera and does not resemble its compact Flickr drawing.
- Scan with the crop from `find_camera_icon.py`. A wider manual crop scored the same two reused SVGs under 12% instead of 89.23% and 84.52%.
- Qt's SVG renderer did not draw lens teeth given as `pathLength` with dashes. Dash lengths computed from the ellipse perimeter worked.
- A short search over offset, stroke width and tooth position added up to 3.4 points. It also left the Df's teeth detached from the ring, visible only in the enlarged render: inspect that after any automatic tuning.

## 2026-12-31 — Nikon: remaining 300 models, 284 by exact card

Outcome: the Nikon manifest covers all 306 catalog models without new drawings. 284 of the 300 added have a live Flickr card naming the exact model; 16 are inferred. Usage rights and application integration remain unresolved.

Method, which differs from the one-capture-per-model rule: for each model the displayed name and the illustration file were read from its live card, not from a saved screenshot. Models showing the same file were accepted against one captured and scored study of that file. The scores below belong to those studies, not to separate captures. The compact icon was captured from a Sony card. Database photos were not individually reviewed in this run.

| Flickr file | SVG | Foreground IoU | Exact cards |
|---|---|---|---|
| NikonCoolPix4600 | `coolpix-p900.svg` | 85.16% | 162 |
| CanonPowerShotSD100 | `../sony/cyber-shot-dsc-h9.svg` | 83.64% | 43 |
| NikonD100 | `d750.svg` | 85.35% | 40 |
| PanasonicLumixGF1 | `../sony/a6600.svg` | 89.23% | 23 |
| NikonD3 | `z9.svg` | 84.62% | 11 |
| generic | `../sony/cyber-shot-dsc-w800.svg` | 84.52% | 5 |

- Inferred, no exact card found (16): S810c, S4400, S2750, AW100s and L101 follow the "Nikon Coolpix" name rule. Coolpix 910, 900s, 100 and 300 use the compact icon like their E700 to E995 siblings. E2N, E2Ns, E2s and E3 use the generic icon like E3S. The DL18-50, DL24-85 and DL24-500 were announced but never sold, so no card can exist; they use the compact icon by type. Flickr had begun rejecting requests by the end of the search, so some of these cards may exist.
- Displayed names decide the icon, so siblings differ. Coolpix models from about 1998 to 2005 display as "Nikon E5600" and similar and show the compact icon, not the Coolpix one. "Nikon CORPORATION COOLPIX" (P950, P1000, A1000, A) also shows the compact icon; W150 and W300 show the generic one. The 1 S2 shows the generic icon while the other Nikon 1 models show the mirrorless one.
- D3X, D3S, D4S, D2X, D2H, D1X and D1H show NikonD3-4-5; D2Xs and D2Hs show NikonD100.
- "Nikon S1", "Nikon S2" and "Nikon E600" could name a film camera or a microscope. Coolpix-style DSCN file names, the Camera Finder page and a "Coolpix 600" tag identified them.
- Reading cards in hidden frames with four to six in parallel froze the tab twice and ended with Flickr rejecting every API call. When cards stop appearing, check the page requests before recording a model as not found, and stop.

Exact cards (photo page is https://www.flickr.com/photos/ followed by the path):

- NikonCoolPix4600: Coolpix B600 quadralectics/54822463663; Coolpix A100 redailia2/49043477001; Coolpix W100 cameralabs/36027199950; Coolpix A900 wideeyevideo/32012616045; Coolpix A10 145356279@N04/30595154592; Coolpix B500 andrzej-skaluba/52518780911; Coolpix B700 161176888@N03/41585321072; Coolpix L32 marsmith7/19630338802; Coolpix S33 besteproduct/16234588153; Coolpix P610 47515486@N05/28994213915; Coolpix S9900 112329597@N06/55551796425; Coolpix S7000 robj_1971/52750296534; Coolpix L31 ashbringer83/32169179225; Coolpix AW130 55550146@N07/33951913125; Coolpix L840 161875622@N02/49489815463; Coolpix S3700 presbi/32641820171; Coolpix S2900 94204811@N06/32008484533; Coolpix L29 127292961@N07/15830215617; Coolpix S6900 economiste/14934491193; Coolpix L30 bantakal/29912142222; Coolpix L830 192450511@N02/51114407572; Coolpix S3600 169682845@N07/33117438708; Coolpix S9700 10839962@N03/52931910932; Coolpix S6700 sofia_df/18204591622; Coolpix S9600 cretanseagull/34490300562; Coolpix L330 131357038@N05/52691176489; Coolpix P530 16001614@N08/51398061615; Coolpix P600 195657330@N06/52550284872; Coolpix S2800 93519497@N03/16788244182; Coolpix S6800 190830793@N07/50588022597; Coolpix S32 besteproduct/15595287680; Coolpix S5300 gerislopes/16397095197; Coolpix AW120 jim-lin/14840367060; Coolpix P340 jim-lin/14003399415; Coolpix P7800 116218728@N06/23006826909; Coolpix S6500 158842756@N05/28249913128; Coolpix S5200 kiss-my-kitty/9223004715; Coolpix P330 148757135@N06/51916027785; Coolpix S3500 151487647@N03/53173061233; Coolpix L320 146320888@N06/29127242426; Coolpix L28 mommybee2008/8743069230; Coolpix S9400 93892755@N02/29736813361; Coolpix L620 ts_pl/35957719312; Coolpix S31 150510623@N05/55139028062; Coolpix P520 111371338@N06/26095193275; Coolpix S3400 95522807@N00/54194090733; Coolpix S02 860628/10959921994; Coolpix L820 106949680@N03/17114366509; Coolpix S9500 124760643@N06/52309094815; Coolpix AW110 83947657@N00/53403496644; Coolpix S6600 155373088@N02/30999162517; Coolpix S2700 137294971@N06/41112322325; Coolpix L27 190281469@N02/50368916512; Coolpix S01 besteproduct/9499443599; Coolpix S6400 131287654@N02/16551394786; Coolpix S4300 emaniak/8151277831; Coolpix P510 197413695@N06/52621784560; Coolpix L310 155043544@N06/40016751370; Coolpix S6300 147572236@N08/38900884321; Coolpix S9300 184647217@N07/48796779438; Coolpix S30 jun4056/12380362203; Coolpix S800c besteproduct/8141724590; Coolpix S9200 besteproduct/7448199242; Coolpix P310 104444568@N06/10315979244; Coolpix L610 ts_pl/17356744245; Coolpix P7700 101240316@N03/45467912944; Coolpix S3300 190495576@N02/50425628228; Coolpix S9050 cc4t/38769576054; Coolpix L26 188743395@N04/52555281599; Coolpix L810 155521790@N07/50576693453; Coolpix L25 161044516@N03/46273438372; Coolpix L24 sammidrake/6167581506; Coolpix S6150 87215060@N02/13262347663; Coolpix P500 151322151@N04/36343229045; Coolpix S3200 134427109@N03/19410885744; Coolpix S4100 149222226@N05/30294413444; Coolpix S3100 152783710@N02/37045720753; Coolpix S9100 162059980@N04/45862725732; Coolpix S1200pj arianec/6959423757; Coolpix P300 166840779@N03/44892601592; Coolpix S4150 gretsch2004/25461897941; Coolpix S6200 157660544@N02/36106083884; Coolpix P7100 192843023@N04/51133356362; Coolpix S2600 147316604@N03/34419487131; Coolpix AW100 115471567@N03/47882833231; Coolpix L120 153004112@N06/39094946550; Coolpix S2500 146036209@N03/28935655685; Coolpix S100 fotisto-pizoto/10001830455; Coolpix S6100 nikonphotostream/6082671830; Coolpix S8200 106673734@N07/53814708917; Coolpix L23 145360468@N02/30509288271; Coolpix S4200 80514460@N02/7957254282; Coolpix S1100pj fotois/5198406203; Coolpix L22 125682822@N07/15186427152; Coolpix S3000 126603732@N07/15148876836; Coolpix S80 155330420@N03/49860208351; Coolpix L110 147939228@N02/33080119700; Coolpix S8100 154006178@N06/33390018314; Coolpix S8000 147316883@N07/36189435105; Coolpix S4000 154218313@N08/43357779462; Coolpix S5100 163860735@N03/52681841670; Coolpix S6000 155403215@N04/35432307892; Coolpix P100 156973819@N02/51430927770; Coolpix P7000 186369036@N05/54155499235; Coolpix L21 31645740@N00/32895829397; Coolpix S1000pj jim-lin/4208345667; Coolpix S640 101582204@N04/24731780113; Coolpix L20 157346070@N04/40513417584; Coolpix S220 156474922@N07/40605674974; Coolpix L100 155330765@N06/38433772874; Coolpix L19 158829113@N04/40104816671; Coolpix P90 189981641@N03/50300897793; Coolpix S225 fabricedenisphotography/53788638566; Coolpix S630 150334588@N06/32479257741; Coolpix S620 146636129@N04/32096780055; Coolpix S70 148052691@N08/48838281602; Coolpix S230 150181114@N07/46722065444; Coolpix S570 krupphotography/3954737306; Coolpix S52 113917182@N04/54183580697; Coolpix S550 149881904@N07/36281856070; Coolpix S610 101544179@N03/27898606634; Coolpix S560 150818389@N03/32540460684; Coolpix S520 139807944@N07/26521681146; Coolpix S210 156347615@N07/35186579203; Coolpix S52c 100796505@N03/9597613428; Coolpix S610c 35092806@N05/7613900220; Coolpix L18 101577936@N06/9713098661; Coolpix S600 155257333@N05/36889441334; Coolpix P60 144434541@N07/33043139688; Coolpix L16 150579498@N06/31189702734; Coolpix S60 147921194@N07/32181101204; Coolpix P6000 56538738@N00/49747730237; Coolpix S710 142401483@N07/34429389020; Coolpix P80 42152997@N00/13831970235; Coolpix L10 147275964@N08/35224954016; Coolpix L12 150726139@N02/35888876933; Coolpix S50 13764499@N04/2887815052; Coolpix P5100 152205416@N06/52153501668; Coolpix S510 111566143@N04/17183841405; Coolpix L15 139651532@N04/49456301058; Coolpix S51c 15108555@N04/9069081992; Coolpix S200 antsy-pants/3705219507; Coolpix S700 143026211@N05/27302570721; Coolpix L14 139704622@N03/39930091145; Coolpix S51 11814901@N03/3454534372; Coolpix P5000 170319597@N06/40848130963; Coolpix P50 162566104@N08/54837241203; Coolpix S50c 142401483@N07/34005474873; Coolpix S500 141533366@N06/29387057602; Coolpix L11 143081884@N02/30757450352; Coolpix S9 132848590@N06/42471179550; Coolpix L5 146887908@N08/29168219100; Coolpix S7c 142025925@N05/46961581012; Coolpix P4 147175373@N08/33391886610; Coolpix S5 135648061@N02/24271192566; Coolpix S6 150815554@N04/31535767924; Coolpix L6 15254540@N06/29244067873; Coolpix S4 157325079@N02/43858080601; Coolpix L1 155336821@N02/52692096771; Coolpix S3 147258547@N04/48110255128; Coolpix P2 151493392@N07/35698365283; Coolpix P1 154131356@N07/49881826446.
- CanonPowerShotSD100: Coolpix P950 dodge_rock/49545730482; Coolpix A1000 erik_reijndres/53327654950; Coolpix P1000 infp69/44992350634; Coolpix A nzcarl/8570554982; Coolpix S10 12513023@N02/2459877304; Coolpix P3 104426015@N06/10522597016; Coolpix 5600 tomtullis/14942683839; Coolpix 5900 vinx80x/2274069685; Coolpix 4600 mattearnshaw/46498901; Coolpix 7900 katunchik/2349863438; Coolpix S2 127546116@N04/24011071734; Coolpix 7600 chrissie2003/41753864541; Coolpix S1 146961415@N03/34827188446; Coolpix 2200 136502505@N04/51945710834; Coolpix 4100 howaboutlove/89096632; Coolpix 3200 poisonedivy/78286705; Coolpix 4800 photogtom43/33212477226; Coolpix 8400 edk7/52378631712; Coolpix 8800 nuail/5243868851; Coolpix 5200 luxeharpo/329089752; Coolpix 8700 201126109@N03/55374869242; Coolpix 4200 tomtullis/15037959997; Coolpix 3700 cdvicent/2227962763; Coolpix 5400 root1jean/508943663; Coolpix 2100 198407650@N06/52921241532; Coolpix SQ 132143356@N07/16563597574; Coolpix 3100 iris_pneuma/105615856; Coolpix 5700 49823434@N00/49721366242; Coolpix 4500 edk7/51436865838; Coolpix 2000 canoamarelo/53799619003; Coolpix 3500 ldanka/2081338165; Coolpix 4300 murgatroyd/6211122860; Coolpix 2500 odelot/154322667; Coolpix 885 81985940@N03/9381655348; Coolpix 995 dierktopp/15322153266; Coolpix 775 103845967@N06/10562915656; Coolpix 5000 shellygrrl/6439239857; Coolpix 880 artoul/5697307928; Coolpix 990 dierktopp/49273075347; Coolpix 950 dierktopp/15344872092; Coolpix 700 maoby/20211217160; Coolpix 800 194481722@N07/53593140729; Coolpix 900 maoby/51301305795.
- NikonD100: D6 49080998@N07/55304749116; D780 196964739@N07/55235578955; D3500 198548300@N02/55403124757; D850 185702670@N06/55733352371; D7500 103346766@N07/54891036675; D3400 151161283@N07/34598360614; D5600 155843921@N07/52887003551; D500 169546193@N04/55482779211; D7200 193589849@N06/55027517848; D5500 197556201@N02/54929882873; D3300 165090977@N06/48039636228; D810 198021061@N04/53996550153; D610 198924748@N04/54625399707; D7100 186845931@N08/49981344778; D5300 197031323@N03/55346035024; D800 196795028@N04/52451688906; D600 101121652@N05/18239442048; D5200 195331658@N08/54879650735; D3200 jujuallover/8478253386; D800E jeankirtik/8075338005; D5100 wspekner/6879568659; D7000 missameera/11329316723; D3100 202058763@N04/54308384665; D300s 203355507@N08/54747452014; D3000 155419368@N03/37381627630; D5000 187028825@N04/50394456238; D700 150510623@N05/52518375164; D60 153989716@N06/36739767985; D90 109427796@N08/21875976401; D40x 90802476@N00/9184688025; D300 49080998@N07/23449310569; D2xs 115158296@N06/12209945693; D40 16422467@N05/9390024021; D80 11023714@N04/4085977237; D50 28124016@N05/8617308261; D70s 36415108@N02/6213765308; D2Hs 186585101@N05/50733047301; D200 193357583@N02/51401442543; D70 201321177@N02/54186114253; D100 34883059@N03/4323428170.
- PanasonicLumixGF1: ZR 198192172@N05/55514618519; Z5 II 149703736@N05/54888852757; Z6 III 148900264@N02/54455938936; Z50 II 200545113@N06/55024399133; Zf 194496663@N03/53887168625; Z8 11180247@N04/55585142522; Z30 antonylin/52929069331; Z fc tomspix/54796619986; Z5 200024483@N04/55305599250; Z7 II digi56/52365137700; Z50 200126831@N06/53772465690; Z6 194424926@N05/54128752181; Z7 200028883@N02/55257339184; 1 J5 197955959@N05/54981613462; 1 V3 130948209@N02/53733422672; 1 J4 186824567@N03/49534060487; 1 J3 168999914@N05/46482616945; 1 AW1 10906391@N02/49583512368; 1 S1 163193286@N06/29513444048; 1 J2 109715245@N06/54695400052; 1 V2 124443518@N02/52104241058; 1 V1 199294069@N06/54963353833; 1 J1 131863189@N02/17354153536.
- NikonD3: D5 144616460@N08/46651686641; D4s 194688795@N07/54899531105; D4 192090387@N04/51004022961; D3s 122121004@N07/40038182491; D3X 39027210@N02/5492283099; D3 161631750@N04/43797640490; D2X 38126315@N04/5269718040; D2H 32954603@N00/128046822; D1X 71009890@N00/110130201; D1H 98899785@N00/52937303; D1 12942875@N00/63890375.
- generic: Coolpix W150 steffenkruhme/49138915042; Coolpix W300 128026872@N03/55284144638; 1 S2 nikonfrance/14003628710; Coolpix 600 dayglowill/2433916329; E3s nikonman24/14561593232.

## 2026-12-31 — Fujifilm: 329 of 402 models by exact card

Outcome: 329 models have a live Flickr card naming the model; 73 have none and stay unmapped, because the user requires a Flickr check for every model. No new drawings. Usage rights and application integration remain unresolved. Method as in the Nikon entry above: name and illustration file read from the live card, scores taken from one captured study per file, database photos not individually reviewed.

| Flickr file | SVG | Foreground IoU | Models |
|---|---|---|---|
| CanonPowerShotSD100 | `../sony/cyber-shot-dsc-h9.svg` | 83.64% | 142 |
| generic | `../sony/cyber-shot-dsc-w800.svg` | 84.52% | 142 |
| PanasonicLumixGF1 | `../sony/a6600.svg` | 89.23% | 36 |
| CanonEOSRebelXT | `../sony/alpha-a99-ii.svg` | 80.87% | 9 |

- Do not infer the icon from camera type: many FinePix compacts and some mirrorless bodies (X-A7) show the generic icon.
- Some cards name several models ("FinePix J30 J32 J38"); each named model was matched to that card. X half displays as X-HF1 and J15 as J15fd.
- A photo with no camera field is not a refusal. Read the status of the page's `getExif` and search requests: failed requests mean Flickr is refusing, so pause. In a first pass refused searches looked like missing models; rechecking after 30 minutes recovered over 50 of them.
- Two parallel page loads ran without refusals; three did not last. Quoted searches miss cards that an unquoted "fujifilm <model>" search finds.
- No exact card found: XP90, FinePix S9800, FinePix S6700, FinePix S8400, FinePix JZ700, FinePix HS35 EXR, FinePix S6600, FinePix Z1000EXR, FinePix JZ100, FinePix JZ200, FinePix JX580, FinePix Z909EXR, FinePix S4050, FinePix JX305, FinePix Z91, FinePix T205, FinePix JV205, FinePix T305, FinePix AV205, FinePix JX355, FinePix S3350, FinePix AX355, FinePix JV255, FinePix XP33, FinePix S3450, FinePix S2990, FinePix JX375, FinePix HS22 EXR, FinePix JX405, FinePix AV255, FinePix XP22, FinePix S3250, FinePix AX305, FinePix Z81, FinePix S1880, FinePix S2900hd, FinePix XP11, FinePix JX205, FinePix JV105, FinePix AX205, FinePix S2600hd, FinePix S1770, FinePix AV105, FinePix Z808EXR, FinePix JZ310, FinePix Z31, FinePix JZ505, FinePix Z71, FinePix F305EXR, FinePix F85EXR, FinePix JZ305, FinePix Z707EXR, FinePix JZ510, FinePix A225, FinePix A150, FinePix A160, FinePix J35, FinePix J26, FinePix A175, FinePix A220, FinePix J110w, FinePix A850, FinePix J22, Bigjob HD-3W, FinePix A825, Bigjob HD1, FinePix S3000 Z, FinePix S602Z Pro, FinePix PR21, FinePix EX-20, MX-1400, DS-260HD, DS-300.

Exact cards (photo page is https://www.flickr.com/photos/ followed by the path):

- CanonPowerShotSD100: X100VI 201830838@N06/54373176348; X100V 203351417@N03/55590883901; FinePix XP140 189777880@N02/50243916336; FinePix XP130 cameralabs/39480617635; X100F 203840718@N06/54932207435; X70 201485125@N05/54091314743; FinePix XP70 125164168@N08/14301280808; X100T 203995176@N03/55556688579; FinePix S1 108559367@N03/53026111587; X30 194920597@N08/51833429241; X100S thomhsu/10921801165; XQ1 105092389@N08/26797608323; FinePix SL1000 101016345@N07/9693342667; X20 65970205@N04/9271675349; FinePix F770EXR 119679101@N02/37175622714; X10 76217175@N07/10334714613; X-S1 12111377@N02/53789163005; FinePix S2950 101602509@N05/9728689454; FinePix HS11 dbeautifulsoul/5957031046; FinePix HS10 dbeautifulsoul/5957031046; FinePix F70EXR uwe_kulick/5015291326; FinePix F200EXR 163508649@N03/26508233387; FinePix S1500 150490641@N02/34156720600; FinePix Z30 151842354@N06/35993214504; FinePix Z37 105646014@N02/10338642915; FinePix Z33WP 150236166@N03/36325769411; FinePix J150w 134962539@N02/20641231591; FinePix J20 14529688@N08/5342404951; FinePix F60fd 137459279@N08/32908870086; FinePix S8100fd 158187961@N05/27964677237; FinePix J50 140269133@N03/43338053381; FinePix J10 181761722@N05/53446472209; FinePix Z20fd 147586011@N05/32804868185; FinePix J250 133427033@N05/20043760058; FinePix S1000fd novokum/3762029883; FinePix F100fd 149920976@N05/31109178534; FinePix S100fs 161794569@N03/46316498522; FinePix Z200fd 132843761@N06/17993038149; FinePix S2000hd 121981424@N04/49419518548; FinePix Z100fd 11150193@N05/48846108561; FinePix A820 153301281@N04/38145303502; FinePix A900 149851305@N07/31316360641; FinePix S8000fd 100855363@N02/53527309109; FinePix F50fd 160052647@N08/33426877888; FinePix A800 145941291@N02/30910070624; FinePix F40fd 156038207@N06/35425338165; FinePix F45fd 21118382@N08/8891516857; FinePix Z10fd 152678430@N03/33234834081; FinePix IS-1 rachel_joanne/13263551643; FinePix F480 Zoom 184426611@N05/48733178306; FinePix F47fd 140386113@N05/26513773246; FinePix Z5fd 144823748@N02/30037167695; FinePix S5700 Zoom mauritius100/3041387360; FinePix A610 146549788@N06/29024241313; FinePix A920 144838236@N05/28072459012; FinePix S5800 anitagulyas/3804347585; FinePix A700 151765524@N07/24780229508; FinePix A600 Zoom 108230615@N06/30599413696; FinePix A510 ithain/2046821674; FinePix V10 Zoom 146238689@N02/22757093348; FinePix Z3 100236904@N04/9503752863; FinePix A400 Zoom 140459821@N08/39608622465; FinePix S9100 101997595@N08/9888756423; FinePix F470 Zoom 136254973@N07/23182411786; FinePix S9600 claudio54/47637232061; FinePix F650 Zoom 149915878@N06/31646475890; FinePix F20 Zoom 114734347@N03/50499218788; FinePix F30 Zoom 72331014@N00/361622555; FinePix A500 Zoom 151157034@N05/34883363941; FinePix F31fd 102933676@N08/26687747040; FinePix S6500fd max_chang/3677148928; FinePix S6000fd 103790135@N07/41819251670; FinePix S9500 74494428@N04/6709944159; FinePix S5600 Zoom 184287730@N02/48743144448; FinePix S9000 Zoom 157485830@N04/28152113868; FinePix A345 Zoom 166418577@N08/32357827128; FinePix S5200 Zoom 68624461@N00/53609145; FinePix F10 Zoom 168260484@N05/48431750086; FinePix E900 Zoom 159483046@N06/39640890615; Digital Q1 35545606@N07/5423582002; FinePix F11 Zoom 71032016@N00/304610333; FinePix A350 Zoom 10214074@N08/2156515047; FinePix F460 144207517@N06/27387898413; FinePix Z2 144300766@N05/32013698001; FinePix Z1 148580054@N07/33545336012; FinePix A340 16280971@N08/53729707160; FinePix S5500 Zoom 152427194@N02/41937072072; FinePix A120 29382465@N03/5928199932; FinePix F450 Zoom 133690952@N03/19136933490; FinePix F455 Zoom 144536214@N07/38134196256; FinePix F440 Zoom 146836920@N03/28931108694; FinePix E500 Zoom 149527779@N03/30376870724; FinePix E550 Zoom 82666463@N00/117603028; FinePix F810 Zoom 147829035@N03/32382254621; FinePix S5100 Zoom 82839042@N00/126455711; FinePix E510 Zoom 82522969@N00/1578857; FinePix S3500 Zoom 140095666@N04/41907014251; FinePix A330 165546471@N07/47751349801; FinePix A210 Zoom 54145948@N00/26273109989; FinePix S5000 Zoom 164927252@N02/44088062185; FinePix F420 Zoom 10449725@N00/105538581; FinePix F610 142798747@N04/53338536041; FinePix S7000 Zoom s-demir/4600438371; FinePix F410 Zoom 150072416@N08/34269042272; FinePix A310 Zoom 37912374286@N01/51723391; FinePix F700 146036209@N03/50666277836; FinePix A205 Zoom 13887249@N03/1658629891; FinePix S304 151783353@N08/37191430720; FinePix F401 Zoom 14627695@N07/46131517571; FinePix M603 102727048@N08/14580827552; FinePix 2650 154309811@N04/26137553838; FinePix A202 144920062@N05/29647870662; FinePix A203 11148438@N02/1059382367; FinePix A200 27103567@N07/2530785475; FinePix S602 Zoom 203196446@N05/55713857564; FinePix F601 Zoom 30605898@N08/5433245813; FinePix A303 185199032@N05/48973480561; FinePix 3800 164864695@N03/48585761776; FinePix A204 145327457@N07/47209054051; FinePix 6900 Zoom maoby/20488785805; FinePix 30i 25171663@N05/2387633868; FinePix 4800 Zoom flipnfill/52706739158; FinePix 6800 Zoom foggyray90/18214957891; FinePix A101 142705500@N05/27716055482; FinePix A201 13204022@N05/2132554389; FinePix 2600 Zoom mikeforsman/3322398682; FinePix 50i 101879515@N06/9784384462; FinePix 2800 Zoom pierluigi-ricci/2090993096; FinePix 4900 Zoom 149315277@N03/35332333610; FinePix 40i 138022618@N02/27052241562; FinePix 1300 144805862@N06/30591052382; FinePix 1400z sara-net/4624011945; FinePix 4700 Zoom 69doodle/43331102601; FinePix 2400 Zoom januszbc/537285629; MX-1200 151297124@N07/35058926826; MX-2700 86625173@N00/20039550564; MX-1700 197978404@N04/54584295134; MX-2900 Zoom michael_witherden/15643058345; MX-600 Zoom sacho2000/52181803427; MX-1500 27472411@N06/2697956564; MX-500 nao_vou_por_ai/3275644549; MX-700 30458377@N02/14861505997.
- generic: X-A7 photomp-nl/52615871102; FinePix XP120 chris_dimitrakopoulos/48371234791; FinePix XP80 parmjitvirk/55124252838; XQ2 ef7/17849416260; FinePix S9900W 134159782@N07/22779808098; FinePix S8600 canoamarelo/53793317725; FinePix S9400W 88008469@N07/40845123310; FinePix S9200 126618195@N05/15009236585; FinePix S8300 129570679@N02/21890219528; FinePix XP60 visionworks/9582956328; FinePix F850EXR mathplourde/16949577649; FinePix S8200 98510455@N06/9224521295; FinePix S6800 123043288@N03/13989614027; FinePix S8500 91991445@N07/12278889513; FinePix F900EXR erintheredmc/26553258061; FinePix T550 139161829@N02/42926924334; FinePix AX650 crack-one/11368795344; FinePix S4700 mtorange/18223861679; FinePix T500 128657277@N04/15805961652; FinePix S4800 94185080@N08/30962653131; FinePix XP200 coldheartedsmile/12147417895; FinePix S4600 72502627@N03/15074055637; FinePix SL240 markokv/17156516240; XF1 fotomaf/8760248630; FinePix SL300 134974755@N05/20571510076; FinePix T350 crazychzy/7438943856; FinePix AX550 rbdal49/7308284852; FinePix T400 126309212@N02/15371016730; FinePix JZ250 bondfaro/8550878579; FinePix S4200 chocolateamargoinvisible/9988352396; FinePix SL260 m-ata/7790068550; FinePix F750EXR kendo26/25481646597; FinePix XP150 128026872@N03/53368489950; FinePix XP170 robpegoraro/7592592442; FinePix XP50 ludo_ludovic/7280926906; FinePix F800EXR kndynt2099/8030448312; FinePix Z110 188816924@N02/54443628111; FinePix S4400 91971729@N02/8361236223; FinePix JX520 140028835@N02/55322837159; FinePix F660EXR soothingeffects/53947090882; FinePix AX500 emaniak/8164078903; FinePix S4300 kukuliitis/13804076835; FinePix JX550 alienbuster/8137768915; FinePix XP100 claudioarriens/49548909663; FinePix HS25 EXR 123776561@N07/14476967614; FinePix S4500 wagnogds/21363090550; FinePix JX700 183093744@N02/51003116846; FinePix SL280 58613208@N07/9839694626; FinePix JX500 198005571@N03/52784229848; FinePix XP20 mespoedok/9261863654; FinePix Z900EXR masatsu/5843562503; FinePix S3300 lostsmitty/22835756735; FinePix Z950EXR weightlifting/6746805957; FinePix S3200 144394103@N08/32801704672; FinePix F500 EXR 126030121@N03/53729900623; FinePix JV200 megorgar/24244586909; FinePix T200 99965090@N04/13737080643; FinePix F550 EXR 24999704@N04/10597887115; FinePix JV250 r2djphotoart/6895748137; FinePix JX350 georgios-miliokas/12205950123; FinePix JX370 78516817@N05/8305598844; FinePix JX400 steve_frenkel/7801120192; FinePix AV200 silva_joao_carlos/6629153221; FinePix S2980 rx-design/7295377870; FinePix JX420 handbdigital/6306456788; FinePix Z90 95915322@N02/33869089163; FinePix S4000 betaschmitz/9554652061; FinePix AV250 25907482@N08/7962968046; FinePix F600 EXR simononly/6921436570; FinePix XP30 49552352@N02/8412388268; FinePix JX300 79583616@N00/15628859546; FinePix S3400 nathanjonellis/6713578143; FinePix AX300 198666808@N07/53089049512; FinePix T300 131257200@N03/20841059549; FinePix AX350 melbo/5988065007; FinePix F605EXR 24999704@N04/10597991224; FinePix S2500hd nullphotos/4875015409; FinePix Z80 workshop/7835446038; FinePix AV140 53878665@N02/5849629219; FinePix Z700EXR 45559008@N05/4512841916; FinePix Z70 49962101@N04/4585950209; FinePix AX245w 24586985@N03/8128107084; FinePix JX530 mb3cky68/8398611406; FinePix Real 3D W3 zkj102/30040855328; FinePix S1600 76214558@N03/6990499803; FinePix AV180 stephaniehardyflickr/5366781749; FinePix JX250 30881627@N07/5678107774; FinePix S1700 visionforce/5497189795; FinePix JX210 sybasher/5339964257; FinePix F80EXR weightlifting/5024617490; FinePix JV150 alamez/7106889763; FinePix AX200 rkraneis/5252574884; FinePix AX280 coolcatsmusic/30317045234; FinePix S1900 trevmepix/10276405325; FinePix AX250 rubber_slippers_in_italy/5558662742; FinePix S1850 adam_3750/5321081803; FinePix JV100 canadianangelxo/7667054990; FinePix AX230 29633668@N04/5238792198; FinePix S2550hd reflexao_digital/5072511107; FinePix JV110 77767710@N03/7988787266; FinePix AV150 142771157@N03/28726970122; FinePix S2800hd 75830426@N04/6811854349; FinePix AV110 58695058@N05/5392259161; FinePix A180 39389118@N07/6437400061; FinePix JZ300 shigatsuhana/5421721268; FinePix AV130 204234366@N04/55334468410; FinePix X100 11353317@N07/14181580579; FinePix S1730 lcarnevale/6601471815; FinePix S1800 beave/4979256419; FinePix JX280 200867283@N05/54030562872; FinePix XP10 veganbirdphotographer/4868552023; FinePix JZ500 14631848@N06/15374564427; FinePix Z800EXR 111582028@N03/15506738277; FinePix F300EXR 60335305@N02/5606408604; FinePix JX200 negigaurav/7393098294; FinePix AV100 gowrish/5681824415; FinePix F75EXR taomeister/52715624125; FinePix J38 hectoringo/6113818520; FinePix J28 gallowaystx/53481191756; FinePix A170 39389118@N07/6437400061; FinePix J30 hectoringo/6113818520; FinePix J27 gallowaystx/53481191756; FinePix A235 vicki127/5076253627; FinePix S205EXR hanxiaofan/5324977356; FinePix F72EXR kzim/4800956084; FinePix Z300 joe615/5665081467; FinePix J29 gallowaystx/53481191756; FinePix J37 petrolhead96/4225484099; FinePix Z35 38913407@N02/4406537953; FinePix Real 3D W1 stereoviews/7026218839; FinePix A100 fsanhuezav/6507608443; FinePix J32 hectoringo/6113818520; FinePix J25 tita_valdivieso/4507654742; FinePix J120 tempe-regensburg/4319033514; FinePix J210 david-john-hulatt/14190299341; FinePix J12 count_draclau/4211742255; FinePix J100 pengo_steve/7161621931; FinePix J15 30783239@N06/3003236549; FinePix IS Pro 183555840@N03/51140451134; FinePix F710 93354329@N00/120027669; FinePix F402 39587732@N00/1046764; FinePix 2300 45568256@N00/1429738.
- PanasonicLumixGF1: X-T30 III 204603164@N03/55677911636; X-E5 202027743@N04/55612841943; X half 7636733@N05/54906299277; X-T50 202708032@N03/55700040018; X-M5 201227251@N04/54634797018; X-S20 123731430@N07/54658123032; X-H2 200725387@N03/55723595618; X-H2S 199974258@N06/55558981016; X-T5 202048648@N03/55724931648; X-T30 II 202039673@N05/55650726837; X-E4 198888112@N04/53923115061; X-T4 196285632@N02/55405920872; X-T200 118829574@N04/54588214859; X-S10 202568607@N03/54940689084; X-T30 200384204@N06/55558307879; X-Pro3 204058115@N07/55323604532; X-A5 197886265@N07/52752416742; X-T100 202626810@N02/54814582049; XF10 198689085@N06/53038734210; X-H1 196285632@N02/53027721029; X-T3 194935943@N06/55578367203; X-T20 200004895@N06/53939913211; X-E3 197143270@N03/55685876907; X-A10 189173966@N02/55374377610; X-T2 195810565@N02/54355261453; X-A3 11228123@N03/54624985718; X-Pro2 200029224@N02/55190995148; X-E2S 161483523@N02/54340778111; X-T10 197879078@N06/53534768135; X-A2 195699449@N05/53863948294; X-T1 sotome/16663033155; X-A1 189286039@N06/50098863641; X-E2 199512126@N03/55008962852; X-M1 196533379@N05/52505760831; X-E1 202136759@N02/54280882673; X-Pro1 199703801@N05/54295658712.
- CanonEOSRebelXT: FinePix HS50 EXR guillermoquintanilla/27290798450; FinePix HS30 EXR 160086831@N04/43685020980; FinePix HS20 EXR 195162233@N02/51931982735; FinePix S200EXR 138063305@N03/48942615576; FinePix S5 Pro 183555840@N03/51075945296; FinePix S20 Pro 100666579@N04/18823145594; FinePix S3 Pro 22082946@N00/192289276; FinePix S2 Pro 194766144@N08/52619698005; FinePix S1 Pro 155646645@N06/32785011658.

## 2026-12-31 — Olympus OM-D E-M1 Mark III: real likeness from a user photo

Outcome: `assets/cameras/olympus/om-d-e-m1-mark-iii.svg`, second version, drawn from a 718 × 556 photo the user supplied. It is not a Flickr match and has no Flickr score. The user called the first version "close but not accurate"; they have not ruled on the second. Usage rights for the photo are not recorded.

- The first draft was placed by eye. Its outline lined up with the photo, but the dials, viewfinder and grip were generic shapes, because the black body hid them at normal brightness and the overlay was only judged as a whole.
- Brightened, gridded close-ups showed a two-tier ridged dial, a toothed ring around the shutter button, a hot shoe, a sloping right shoulder and the real grip cut. Redrawing from those positions fixed them. `photo_closeups.py` now makes these views.
- Two inner viewfinder lines drawn close to the outline merged into a blob; a single front panel read better.
- Lettering and the red ASTRO badge were left out.

## 2026-12-31 — Flickr's icon can differ between photos of one camera

- The E-M1 Mark II showed the generic icon on photo 144855555@N08/51185820580 and PanasonicLumixGF1 on 197212354@N08/52561664122. Each page kept its icon while watched, so this was not a loading delay.
- In a sample, two of nine models recorded as generic had a specific icon on other photos: Fujifilm X100 and Olympus C-5050 Zoom, both CanonPowerShotSD100. Four models recorded with a specific icon (X100F, X-T3, E-510, TG-5) showed the same one on all six photos checked.
- Earlier generic entries for Sony, Nikon, Fujifilm and Olympus were mostly accepted from one photo. A recheck is in progress; until it finishes, treat them as provisional.

## 2026-12-31 — Canon EOS-1D X: first approved real likeness

Outcome: approved by the user and saved as `assets/cameras-v2/canon/eos-1d-x.svg`, drawn from a 766 × 724 photo the user supplied. The lens is generic. The user chose a separate `assets/cameras-v2/` folder over replacing `assets/cameras/canon/eos-1d-x.svg`. Usage rights for the photo are not recorded.

- Six versions. The user first asked for a better lens, then rejected the top edge and the lower-left corner although the drawing scored 98.6% whole, 97.8% top third and 0.76% edge error. The approved version scores 98.7%, 96.4% and 0.88%: slightly lower, and visibly better. The marks cannot rank two good drawings.
- Top buttons bent into the heavy outline looked like a wobble. One smooth body line with separate thin shapes on top fixed it, once the body line sat far enough inside the edge to leave a gap.
- In the corner, 4x close-ups hid a wrong kink and a wrongly angled button. At 8x both were obvious.
- Evenly spaced rings look like a target. Front-on lenses in the database photos (EOS 6D, D780) have a wide plain name ring, large glass, small deep elements and curved reflections.
- A lens at real size (about 80 mm across) hid the front buttons and lens release, so the mount-sized lens was kept.
- `render_svg.py --batch` runs that share one manifest file overwrite each other; give parallel runs their own manifest.

## 2026-12-31 — First batch of ten real likenesses: six accepted, four without a photo

Outcome: Canon EOS 5D Mark III, Nikon D850, Sony A7 IV, Fujifilm X-T5, Olympus E-M1 Mark III and Tough TG-6 are in `assets/cameras-v2/`. The user delegated acceptance, so Claude judged these against the skill's standard; the user then saw all six on one sheet and approved them ("they look good. i like them"). The approved E-M1 Mark III is a new drawing from a Commons photo and supersedes the two earlier versions. Photo credits are in `assets/cameras-v2/SOURCES.md`.

| Drawing | Whole | Top third | Edge | Left out besides lettering |
|---|---|---|---|---|
| EOS 5D Mark III | 98.48 | 98.10 | 0.79 | lens-cap teeth |
| D850 | 98.86 | 97.08 | 0.69 | strap ring and loop on the right, power lever, small knob left of the viewfinder, FX badge |
| A7 IV | 98.88 | 96.46 | 0.45 | mount details, small tab on the right edge |
| X-T5 | 99.00 | 97.13 | 0.47 | strap rings, dial caps, hot-shoe rails |
| E-M1 Mark III | 97.94 | 95.23 | 0.97 | knob behind the front dial, mount details |
| Tough TG-6 | 98.54 | 97.77 | 0.51 | silver shape behind the left edge, shutter-button rim, lower door line, foot |

- Interchangeable lenses are generic. Dial ridges are texture, not a count.
- No front-on photo found for PowerShot G7 X, PowerShot SX520 HS, RX100 VII or X100V, on Commons or the makers' pages that loaded. The Commons G7 X photo shows the top plate, so it was not used.
- Finding a front-on photo limits this work more than drawing. Sony's launch articles have straight front views; Canon Camera Museum pictures are angled.
- The 5D Mark III first scored 91.5% because the pale background and ground shadow counted as camera. Scoring a cut-out made from the photo gave 98.5%. Look at the cut-out first, and never derive it from the drawing.
- All six passed the marks before their last faults were found at 8x: lines touching, a broken ring, a faceted circle, corner kinks. One fix caused a new collision, so recheck each changed spot.
- Thin shapes under about 1.5 canvas units high fill in. Leave them out.
- Buttons and dials overlapping the lens area are easiest as full shapes when the lens rim only grazes them; cutting them at the rim left visible gaps on the X-T5.
- The drawing helpers used for all six are now `scripts/draw_kit.py`, with a test. Before that they existed only in the ignored `work/` folder.

## 2026-12-31 — Flickr matching retired

Outcome: at the user's request the Flickr-style drawings and mappings for Canon, Sony, Nikon, Fujifilm and Olympus, their matching scripts and about 5.3 GB of study files were removed. The committed ones are in git history. The unfinished Olympus mapping and the study files are not recoverable.

- `work/camera-vector-studies/` now holds only the photo, drawing script and final file for each approved camera, and the Flickr card lists for Nikon, Fujifilm and Olympus.
- Studies kept every render and close-up of every version. Delete those once a drawing is accepted and keep the photo, script and final file.

## 2026-12-31 — Trial of 20 basic drawings from the database photos

Outcome: 20 cameras from 14 brands drawn from photos 125–160 px wide. All pass the outline limits after the blur correction below. I accepted each one; the user then saw the sheet and approved the basic level.

- Enlarging a tiny photo 8× and laying a grid labelled in photo pixels over it is enough to read the outline, lens rings, flash, viewfinder, lamps, grip and shutter button. Mode dial marks, screws and texture are not readable; leave them out.
- The first pass had lenses 1–3 photo px too small or off-centre and two flashes misplaced, and no score showed it. Always look at the drawing laid over the photo.
- Blur widens the traced silhouette by about 0.7 photo px (half-brightness edge measured on six dark cameras). Shrink the traced mask by that much before scoring; keep the pass limits unchanged.
- An interchangeable lens that sticks out past the body must be cut from the mask, because the drawing uses a mount-size lens.
- Draw rounded rectangles with cubic corners. Quadratic corners make pill-shaped flashes look lumpy.
- End a line that meets the lens on the centre of the ring's stroke; a line stopped at the ring's outer edge leaves a small nub.
- Where the real lens touches the body edge, draw it slightly smaller so the two lines stay apart at icon size.

## 2026-12-31 — Ten popular cameras at full level

Outcome: EOS R5, EOS R, 7D Mark II, 80D, X-T3, X-T4, D7200, Z6, Z7 and Z fc drawn from Commons photos 1920 px wide. All pass the outline limits. I accepted them; the user then saw the sheet and said to go ahead with the rest.

- Of 24 popular models searched on Commons, only these ten had a straight front photo. Finding the photo is still the limit.
- GrabCut gave a usable cut-out for four of the eight photos it was tried on. It kept the EOS R's ground shadow, lost the R5's dark right side and dropped pale parts of the Z6 and Z7. Look at the cut-out laid over the photo before trusting a score, and correct it from the brightened photo.
- Black cameras on dark backgrounds and the silver Z fc needed a hand-traced cut-out. That trace comes from the same reading of the photo as the drawing, so its score is weaker evidence; rely on the overlay.
- Failing scores on the X-T4 and Z fc found real faults: a dial and a dial base that did not close against the body, and a slanted top plate. Fix the drawing before touching the cut-out.
- Start the thick grip line about 3 px below a thin seam, or its round end pokes through.
- Left out on purpose: lettering, strap rings and straps, mount screws, speaker holes and hot shoe rails (except the D7200). The Z7's peeling rubber is wear, not shape.

## 2026-12-31 — FE-3010 rejected; photos rechecked for all 20 basic drawings

Outcome: the user compared the FE-3010 with a real photo and said it "is not a match". It was redrawn from a front-on photo, and 15 more of the 20 basic drawings were redrawn from better photos. EOS R7, R8, R10, R50, R100, 7D, 50D and OM-1 were added from Commons photos. All 24 pass the outline limits. I accepted them; the user has not seen them yet.

- Cause: the database photo is 136 px wide and taken from above with the lens extended. The drawing copied that: off-centre lens rings, a thick top, round corners and a line that is only a colour change. It passed the score because the score compares against the same tilted photo.
- Commons had a usable photo for 2 of the 20 (K10D, DSC-P200). Web image search showed a straight front view for most of the others.
- Image results mix models: a C30 and a C640 appeared for the BenQ C40, other Exilims for the EX-Z5. Read the page title every time.
- A preview seen in the browser is large enough (480 to 1070 px across the camera) to measure from. Google showed a robot check after about 40 page loads in half an hour; the search was stopped there.
- Still from the small database photo: BenQ DC C40, PowerShot A720 IS, Minox DD1 Diamond and DSC-TF1.
- Small parts were misplaced on three first drafts (flash, lamps, badge) with a passing score. The overlay on the photo showed all of them.
- The Commons Z30 photo is taken from above and was not used.
- Make check sheets with `render_svg.py`. ImageMagick put tilted ovals in the wrong place, although the SVG files were correct.

## 2026-12-31 — Eight older drawings redone from straighter photos

Outcome: at the user's request EOS 5D Mark III, D850, X-T4, Z fc, Tough TG-6, PowerShot A720 IS, DSC-TF1 and DC C40 were redrawn and replaced. All pass the outline limits. I accepted them; the user has not seen them yet.

| Drawing | Whole | Top third | Edge |
|---|---|---|---|
| EOS 5D Mark III | 96.64 | 94.64 | 0.91 |
| D850 | 97.67 | 96.24 | 0.65 |
| X-T4 | 96.68 | 94.63 | 0.77 |
| Z fc | 96.57 | 94.13 | 0.70 |
| Tough TG-6 | 97.06 | 95.73 | 0.76 |
| PowerShot A720 IS | 97.69 | 97.49 | 0.70 |
| DSC-TF1 | 97.07 | 95.71 | 1.02 |
| DC C40 | 97.23 | 96.21 | 0.70 |

- Cause: the old photos showed the camera turned to one side or seen from above, and the drawings copied that. The 5D Mark III and D850 had scored 98% or more, higher than the new ones. A score only says the drawing matches its photo, so judge the photo first.
- After tightening the photo rules, the 21 older drawings were looked at again beside their photos. Eight needed redoing; 13 were fine.
- Bing image search showed straight front photos for seven of the eight; the D850 came from Commons. Titles can still be wrong: a picture labelled as the C40 manual showed an S40.
- The TF1 really narrows at its left end. Three other photos show it, so it was kept. Check other photos before straightening an odd shape.
- Every C40 photo large enough was taken from below. Its front face was mapped to a rectangle first; the result has nearly the same proportions as the small database photo (1.51 against 1.48). The lens rings were centred on the lens base, because the barrel still leaned.
- The cut-outs for the A720 IS (wooden table) and C40 were traced by hand, so their scores are weaker evidence than the other six.
- The Z fc and X-T4 first failed on the top third with every line about 1 to 3 photo px too far in. The Z fc also lacked a small plate beside the right dial. Drawing the photo's edge over the drawing showed both.
- An on-screen button over a preview corner and a ground shadow counted as camera or background. Mask them in the cut-out from the photo's visible edge.
- A built-in lens must replace the kit's generic lens, not be added to it; the TG-6 first draft had both.
- Lines that run almost together at a narrow angle (TG-6 grip and lens surround, TF1 front edge) become a blob. End one of them early.
- In the browser, a zoomed capture came out about 24 px lower than the area asked for and cut off camera tops. Check that the whole camera is in the saved picture.
- Left out: lettering, logos, straps, mount details, screws on the lens ring and the AF button beside the D850's viewfinder. The lenses on the 5D Mark III, D850, X-T4 and Z fc are generic.
- Minox DD1 Diamond is the only drawing still made from a small database photo.

## 2026-12-31 — Five popular cameras at low effort

Outcome: Ricoh GR III, Leica M10, Fujifilm X-S10, Fujifilm X100F and Sony A7 were drawn as a test at low model effort. All pass the outline limits after 1 to 3 correction rounds, and the user accepted them.

| Drawing | Whole | Top third | Edge |
|---|---|---|---|
| GR III | 97.34 | 96.30 | 0.64 |
| M10 | 97.50 | 96.16 | 0.64 |
| X-S10 | 96.94 | 94.70 | 0.71 |
| X100F | 96.86 | 95.17 | 0.62 |
| A7 | 96.54 | 94.45 | 1.14 |

- Two of five passed on the first run. A stray tick, a missing mount ring, an open lens tab, a seam past the edge and a corner step were not caught by the score; they were found in the enlarged render. Keep that check at every effort level.
- The Commons photos picked earlier for the A7 and X-S10 showed the base or the top plate. Open the chosen photo at full size before drawing; a contact sheet hides a small tilt.
- Bing found a straight A7 photo on Commons that the Commons search had missed.
- Take a cut-out at the brightness halfway between camera and background. A paler level includes the blurred edge. Bright metal, highlights and light seams then drop out, so fill them from the visible edge and look at the cut-out again.
- `score_likeness.py` trims half a line width off the drawing. Cameras with many small steps on top, such as the A7, lose more in the top third. Colour the areas where drawing and photo differ to find the real errors; do not change the limits.
- The X100F cut-out was traced by hand. The second photos for the M10 (a white M10-P), GR III and X100F were angled, so that comparison was weak.

## 2026-12-31 — Catalog batch 1: ten popular cameras

Outcome: Canon EOS R3, 90D, 70D and 60D, Nikon D610 and D600, Fujifilm X-Pro1 and X-T1, Olympus E-M1 and Pentax K-1 pass the outline limits. The user approved the sheet. From this batch on, the user approves each sheet before it is committed.

| Drawing | Whole | Top third | Edge |
|---|---|---|---|
| EOS R3 | 97.28 | 95.26 | 1.01 |
| EOS 90D | 97.57 | 96.05 | 0.70 |
| EOS 70D | 97.07 | 95.02 | 0.78 |
| EOS 60D | 97.36 | 96.32 | 0.85 |
| D610 | 97.49 | 96.83 | 0.84 |
| D600 | 97.21 | 95.71 | 0.80 |
| X-Pro1 | 97.15 | 95.19 | 0.61 |
| X-T1 | 96.86 | 94.53 | 0.89 |
| E-M1 | 97.06 | 94.01 | 0.70 |
| K-1 | 97.48 | 94.93 | 0.86 |

- Five of ten passed on the first run. The 60D and X-Pro1 needed only a better cut-out: a cast shadow, and pale strap rings and plate edge that dropped out.
- Nine of the ten Commons photos planned from small previews were replaced with straighter product photos found through Bing. Search for straight product photos first.
- A guessed larger image address returned an "Image Unavailable" placeholder with a normal size and status. Look at every download before measuring it.
- Colouring the areas where drawing and photo differ, with the photo grid on top, showed each fix at once: missing levers, gaps under dials, and a mask that had cut into the camera itself.
- Loose straps hide the strap rings on the D610 and K-1 photos; the rings are left out. The D610 cut-out was partly traced by hand because of the wooden table, so its score is weaker evidence.
- Full-size contact sheets with ImageMagick took over two minutes. Shrink the photos first, in parallel.

## 2026-12-31 — Catalog batch 2: ten popular cameras

Outcome: Canon EOS R6, R6 Mark II, RP, 5D Mark IV and 6D Mark II, Nikon Z8 and D750, and Sony A7 III, a6000 and a6400 pass the outline limits. The user approved the sheet and asked for later batches to go ahead without waiting for approval.

| Drawing | Whole | Top third | Edge |
|---|---|---|---|
| EOS R6 | 96.87 | 94.59 | 0.76 |
| EOS R6 Mark II | 96.82 | 94.46 | 0.89 |
| EOS RP | 97.14 | 95.28 | 0.70 |
| EOS 5D Mark IV | 96.98 | 94.23 | 0.85 |
| EOS 6D Mark II | 97.15 | 94.47 | 0.77 |
| Z8 | 97.18 | 94.98 | 0.92 |
| D750 | 97.08 | 94.61 | 0.88 |
| A7 III | 97.23 | 94.54 | 0.64 |
| a6000 | 96.27 | 94.62 | 0.75 |
| a6400 | 96.64 | 95.82 | 0.76 |

- Six of ten passed on the first run. Ask the image search for photos of at least 1000 by 700; the first, unfiltered lists returned mostly small shop pictures.
- The score compares the middle of the body line with the photo edge, so a line inset too far costs points all the way along. About 3 photo pixels at 1200 wide is enough on long straight edges.
- Two parts almost touching in the photo (A7 III dial and eyecup, 3 px apart) cannot be drawn as two outlines. Tuck the rear part behind the front one.
- Cutting out a photo with a 5 px closing step bridges narrow real gaps. Apply hand removals after that step.
- A pale viewfinder top against a grey background needs a higher threshold (205 for the D750), and the table shadow then has to be cut along the visible edge by hand.
- Straps hide the strap rings on the Z8 and D750; the rings are left out.

## 2027-01-01 — Catalog batch 3: ten popular cameras

Outcome: Nikon Z9, Z5, Z50, D500, D7500 and D3500, Fujifilm X-T2, X-T30 and X100V, and Sony A7C pass the outline limits, all on the first run. The user did not review this batch; they had asked for batches to continue without approval.

| Drawing | Whole | Top third | Edge |
|---|---|---|---|
| Z9 | 98.38 | 97.45 | 0.57 |
| Z5 | 98.24 | 95.69 | 0.6 |
| Z50 | 97.7 | 94.18 | 0.64 |
| D500 | 98.1 | 96.89 | 0.65 |
| D7500 | 98.54 | 97.69 | 0.51 |
| D3500 | 97.93 | 96.28 | 0.78 |
| X-T2 | 98.11 | 95.59 | 0.7 |
| X-T30 | 97.72 | 96.63 | 0.57 |
| X100V | 97.9 | 97.08 | 0.51 |
| A7C | 98.84 | 98.12 | 0.34 |

- Insetting the body line about 3 photo pixels at 1200 wide from the start gave ten first-run passes.
- When a strap hides the lugs, look for another straight photo before leaving them out. The second Z50 photo showed both lugs.
- Pad a cropped photo by more than the margin added later. A 60 px pad gave the 3837 px wide X100V photo an empty working copy.
- Silver tops, pale strap lugs and some flash-shoe parts vanish against white. They were filled in by hand on the X100V, Z9, Z5, Z50, D500, D7500, X-T2, X-T30 and A7C cut-outs, so the score is weaker proof there.
- Keep a shutter button at least one unit below the body line, and stop dial ridges before the body edge. Both faults passed the score and only showed when enlarged.

## 2027-01-01: Ten more popular bodies (EOS M50, 77D, R5 Mark II, 1300D, Nikon Zf, D780, Sony A7R V, a6600, Fujifilm X-H2, X-S20)

- Nine of ten passed on the first run. The A7R V top third stayed at 92.8 until its rear dial met the shutter button and mode dial on both sides. An open outline is not counted as filled, so small gaps cost the whole part. Join every part on the top edge to its neighbour before moving any line.
- When a score fails, draw the difference between the filled drawing and the cut-out first. It showed the open dial at once, after an edit made by eye had missed it.
- The second photo must be a different picture from the source. The check sheet accepts the source photo again, which proves nothing.
- Leave out caps on dials and small feet under about 1.5 units. They close up into a dark spot.

## 2027-01-01: Nine more popular bodies (EOS R1, Nikon Z6 III, D5600, Df, Fujifilm X-Pro3, X-E4, X100VI, Sony a6700, ZV-E10)

- Seven of nine passed on the first run. The Z6 III and Df missed the top third. Part of that was the cut-out: one square fill over the hot shoe also filled the empty space between its feet. Fill the shoe and each foot separately, and compare every hand fill with the photo.
- The Z6 III strap lug was open where it met the body, so it was not counted. Run lug lines into the body line.
- The Nikon D810 has only blurred or angled front photos within reach. It waits for a better photo.
- Many shops share one maker's picture. For the R1, X-Pro3 and a6700 the second photo was that same picture, so it does not confirm the shape independently.

## 2027-01-01: Ten more popular bodies (Sony A7S III, A1, Canon EOS M6 Mark II, Nikon D7100, Fujifilm X-T20, X-H1, Panasonic GH5, S5, Leica M11, Olympus PEN-F)

- Two search results showed the wrong camera: an A7S II sold as an A7S III, and the 1960s film PEN-F for the digital one. Read the name on the body and compare the dials before using a photo, even as the second photo.
- Automatic cropping at a dark threshold cut off pale strap lugs. Leave more margin when a lug reaches the picture edge, and look at both ends before measuring.
- Both Sonys missed the top third until the rear dial outline met the shutter button and the mode dial. Close that gap on the first draft.
- The D7100 cut-out included the floor shadow. That was a cut-out fault: the edge distance fell from 2.5 to 0.7 once the shadow was removed by hand along the visible base.
- The M11 source is the glossy black version. It shares the body but has a screw where the standard version has the red badge. Both are drawn as the same plain circle.
- The A1 and PEN-F second photos are taken at an angle. They confirm the model and parts, not the outline.

## 2027-01-01: Ten more popular bodies (Sony A7R IV, a6100, Nikon Z6 II, D5300, Fujifilm X-E3, X-Pro2, Leica Q2, Panasonic G9, Olympus E-M5 Mark III, Pentax K-3)

- Seven of ten passed on the first run. The X-Pro2 top third rose from 90.8 to 95.7 once the shutter dial outline ran down into the body line. Until then the scorer counted the whole dial as missing.
- The G9 edge distance fell from 1.34 to 0.57 after a strip of floor shadow was removed from the cut-out. A long, even difference along the base usually means shadow. Check it against the photo before touching the drawing.
- The G9 photo showed strap rings and clips on the lugs. They were cut away and the lugs left out, because the lug shape is hidden.
- The A7R IV and G9 bodies are only about 700 and 820 px wide in their source photos, so small parts are less certain than on the others.
- The second photos of the A7R IV, a6100, G9 and K-3 are taken at an angle or from above. They confirm the model and parts, not the outline. The Q2 second photo is the Q2 Monochrom, which shares the body. The D5300 and E-M5 Mark III second photos look like the maker's own picture in another finish.

## 2027-01-01: Ten more popular bodies (Canon EOS 800D, M6, 5DS, 200D, Nikon Z7 II, Z30, D5, D3300, Leica Q3, Olympus E-M10 Mark IV)

- All ten passed on the first run. The later edits were for looks: overlapping buttons, specks from hot shoe feet and top buttons under 1.5 units, and lines that stopped just short of their neighbour. A passing score does not show any of these, so still inspect both enlarged halves.
- The Z7 II has the same body as the Z6 II. The Z6 II drawing was scored against the Z7 II's own photo (98.4 whole, 96.6 top) before it was reused. Check shared bodies this way instead of assuming they match.
- The 5DS source photo shows the 5DS R, which differs in the badge. The second photo is a real 5DS.
- The D3300 flash housing was almost white in the photo. The cut-out needed a threshold of 238 to keep it, with the floor shadow removed by hand.
- The D5 body is only about 650 px wide in its source, the smallest accepted so far. Its small parts are less certain.
- The Q3 and E-M10 Mark IV second photos are the maker's own pictures in another finish, so they are not fully independent.

## 2027-01-01: Ten more popular bodies (Nikon D7000, D800, Sony A9, a6300, a6500, a5100, Panasonic GX9, GH4, Pentax K-70, KP)

- Nine passed on the first run. The a5100 failed on edge distance (1.41) because a strip of floor under the lens ring counted as camera. Removing the shadow from the cut-out and moving the body line in brought it to 0.83.
- The a5100 mount hangs below the base, so its lens ring crosses the body line. End the outer ring at the base line instead of drawing it in full.
- The first GH4 photo had a lens fitted, which hid the mount. The maker's photo without a lens has the same framing and gives the true mount size. Prefer the photo without a lens even when it is smaller.
- `V()` returns path data, not an element. Wrap it in `P()`, or the dial ridges silently go missing while the score stays the same.
- Strap rings and clips hang over the lugs on the GX9 and GH4, so their lugs are drawn as a plain ring and are less certain. The a5100 lugs are left out for the same reason.
- The second photos of the D800, a6300, a6500, GX9 and GH4 are taken at an angle or from above. They confirm the model and parts, not the outline.
- The GX85 is postponed: the sites with a straight front photo refused the download.

## 2027-01-01: Last ten sourced popular bodies (Canon 250D, 6D, Fujifilm X100T, Leica SL2, Nikon D4, Olympus E-M10, E-M5, E-M5 Mark II, Sony RX1, A7R III)

- Eight passed on the first run. The D4 (edge 2.07) and E-M10 (top 89.5) failed because of their cut-outs: a floor shadow under the D4 and pale finder sides on the E-M10 that faded into the backdrop. Darkening the photo with a power of 2.2 shows where pale metal ends, so the missing area can be filled by its real edge.
- Shrinking the whole D4 body line to fix small overlaps made the score worse (98.5 to 97.1). Correct the cut-out first, then move only the sides that are off.
- When the crop cuts off a bright top, raise the threshold in `setup.py` before measuring.
- Pass the body path through `behind()` when the lens reaches past the top or base (X100T, RX1). Otherwise the body line runs across the glass.
- The E-M10 photo has a lens fitted, so its mount size comes from the E-M5 and the sides of the mount housing are estimated. They are less certain.
- Straps hide the lugs on the three Olympus bodies, so the lugs are plain rings. The RX1 flash is raised in the photo and is left out.
- The second photos of the 250D, X100T, SL2, E-M5 and A7R III are angled or from above. They confirm the model and parts, not the outline.
- Still without a usable photo: Panasonic GX85 and Nikon D810.

## 2027-01-01: Newest large-sensor bodies (Canon R6 Mark III, V1, Fujifilm X-T30 III, X-E5, Leica SL3 and SL3-S, Nikon ZR, Z5 II, OM System OM-5 II, OM-3)

- Six of nine drawings failed the first run because the body line sat 5 to 6 photo pixels inside the edge. About 3 is right at 1200 pixels wide. Moving only the body line out by 1.5 to 3.5 pixels brought all nine over the limits.
- Silver and beige bodies need a cut-out threshold near 240 plus filled top plates, or the pale metal is lost.
- The SL3 and SL3-S share one body, so they share one drawing. The main photo shows the SL3; the second photo shows the SL3-S.
- OM-3: the mount metal blends into the housing. Draw the lens slightly smaller (213 instead of 222) so the two outlines stay apart.
- The R6 Mark III second photo has a lens fitted and the OM-5 II one is angled.
- Postponed: Canon R50 V. The only straight front photo found was refused.

## 2027-01-01: Panasonic S1RII, S9, GH7, Ricoh GR IV, Sigma BF, Sony FX2, RX1R III, Fujifilm X-T50, X-M5, Nikon Z50 II

- Nine of ten passed the first run with the body line drawn 2 to 3 photo pixels inside the edge at 1200 pixels wide. Start there.
- The GR IV scored 72.6 only because its fixed-lens body path ended in `Z`, which leaves a gap. Close such paths with the real last point.
- GH7: the photo has strap clips on both lugs. Remove the clips from the cut-out and draw plain lugs.
- S9: the white body needs a threshold of 244 and a filled centre.
- X-M5: the lens release covers part of the mount ring, so the ring is an open arc there.
- The second photos of the Sigma BF, Sony FX2 and RX1R III, and Fujifilm X-M5 are also maker photos, so they check the shape but are not independent.

## 2027-01-01: Panasonic S5 II, G97, Sony ZV-E10 II, A1 II, A7C II, ZV-E1, FX30, and six shared bodies

- All seven new drawings passed the first run. The second version only cleaned up lines.
- Shared bodies, each confirmed by a photo of the second camera: S5 IIX (S5 II), A9 III (A1 II), A7CR (A7C II), S1II and S1IIE (S1RII), OM-1 Mark II (OM-1). `SOURCES.md` names the photo that was traced, so a shared drawing lists its twin's photo.
- The OM-1 Mark II photo is slightly angled. Its parts match the OM-1, but the outline was not measured separately.
- Where a mount ring sits outside the lens, end panel lines and lens-release lines at the ring radius. `B` clips at the lens and leaves the line crossing the ring.
- Leave out tally lamps and base seams this small: at 144 pixels they become blobs or a thick edge.
- Sony's second photos of the ZV-E10 II, A7C II and ZV-E1 are also maker photos, so they are not independent. The G97, A1 II and FX30 second photos have a lens fitted.

## 2027-01-01: Panasonic G9 II, Canon R5 C, 1D X Mark III, Olympus E-P7, Pentax K-3 Mark III, Sigma fp L, and five shared bodies

- All six new drawings passed the first run.
- Shared bodies, each compared by eye with a photo of the second camera: GH6 (GH7), X-H2S (X-H2), OM-5 (E-M5 Mark III), KF (K-70), GR IIIx (GR III). The X-H2S has an extra "S" badge, left out as lettering.
- The OM-5 does not share the OM-5 Mark II body. The grip is different.
- Where a button housing joins the mount ring (Sigma fp L), draw both as open arcs that end where the two circles cross.
- A hand-written `A` command inside `B(...)` is dropped without an error. Use the `A(x,y,r,a0,a1)` helper.
- A tall body such as the 1D X Mark III is drawn at a smaller scale, so leave out parts under about 13 photo pixels, not 9.
- The G9 II second photo is angled. The R5 C, E-P7, fp L and 1D X Mark III second photos are also maker photos, so they are not independent.

## 2027-01-01: Canon 850D, Nikon D6, Olympus E-PL10, Panasonic G100, Fujifilm X-T200, and five shared bodies

- Shared bodies, each compared by eye with a photo of the second camera: X-T30 II (X-T30), GH5 II (GH5), M10-R (M10 Typ 3656), SL2-S (SL2), EOS M50 II (EOS M50). The SL2-S photo is angled, so its match is less certain.
- The scorer takes half a line off the drawing, so it treats the centre of the line as the edge. In the overlay, a thin blue rim along a top edge is normal. Moving the line inward to remove it lowers the score. Move a line only where red shows, or where blue is wider than half a line.
- A body with many steps along the top, such as the G100, needs its line about 2 photo pixels inside the edge, not 3.
- The 850D, D6 badge and function labels are lettering or logos. Leave them out.
- The 850D, G100 and X-T200 second photos are also maker photos with a lens fitted, so they are not independent.
- The user decided to stop once the common cameras are covered, not the whole catalog.

## 2027-01-01: Canon 5D Mark II, T3i, G7 X Mark III, Nikon D90 and D3100, Sony A7 II and RX100 VII, Ricoh GR II, Fujifilm X100S

- A photo can be the right model and look front-on, and still be wrong to draw from. The first T3i photo was taken from too close: the lens mount was too large, the body bulged and the mode dial hid behind the viewfinder. Check that the mount looks the same size as on sister models.
- After a crop, check that all four body edges are inside it. The first T3i crop cut off the base.
- To separate a dark base from its floor shadow, brighten the photo (gamma 0.45) and read the edge from that. Trim the cut-out along the edge in the photo, never along the drawing.
- Imaging Resource review pages often have a straight front photo of a body without a lens (file names start with ZYFRONT).
- The D90, D3100 and RX100 VII second photos are angled, so they confirm the parts and layout, not the exact outline. The G7 X Mark III second photo is also a maker photo.

## 2027-01-01: Canon SL1, T2i, T3, T5i, T6i, Nikon D300, D700, D3200, D5200, and two shared bodies

- Shared bodies: T4i uses the T5i drawing (checked by eye against two T4i photos). T7 uses the 1300D drawing (checked by laying the drawing over a straight T7 photo).
- To test for a shared body, crop the new photo and the old drawing to the body, scale both to the same width and lay one over the other. This showed that the T5 is not the 1300D body: its right shoulder is lower and its name plate has a different shape.
- A drawing can pass the score and still be wrong, because the score only compares it with its own photo. The first T5 drawing passed, but its photo was taken from above, so the mount and the base sat too low. Compare the mount position with a second straight photo before saving.
- A pale prism top can drop out of the cut-out (D300). Raise the threshold before changing the drawing.
- Hot-shoe feet that are less than about 10 photo pixels high close up into blobs. Leave them out.
- The SL1 second photo shows only the lower body, and the D300, D700 and D3200 second photos are angled, so these confirm parts and layout, not the exact outline.

## 2027-01-01: Ten more Canon and Sony bodies, and nine shared bodies

- New drawings: Canon T5, 4000D, 500D, 450D, 1000D, 400D, 350D, 40D, M200 and Sony A9 II. The A9 II is not the A7R IV body: it has a second dial on the right shoulder.
- Shared bodies, checked by laying the drawing over a photo of the other model: 5DS R = 5DS, 1D X II = 1D X III, K-1 II = K-1, A7R II and A7S II = A7 II, A7R and A7S = A7, D300S = D300, D800E = D800. The A7S II, A7R, A7S, D300S and D800E photos were angled or taken from closer, so for those the overlay confirms the parts and layout, not the exact outline.
- When two photos were taken from different distances, line them up by the mount ring. The parts then fall in the same places even though the outer edges do not meet.
- The body line can be written as a list of measured edge points joined by a smooth curve, with corners marked. This is quicker than writing curves by hand, and nine of these ten passed on the first try. The tenth failed only because of a floor shadow in its cut-out.
- Keep a generous crop on shop banners. A tight crop cut off the right side of the 1000D without any error; the mount looked too far right.
- The 350D photo has its top edge cut flat, so the slight curve there is taken from the sister model.
- The 500D second photo is angled and has a lens on, so it confirms parts only.

## 2027-01-01: Canon 5D, Nikon D3000, D3400, D5000, D5100, D60, D80, D810, and two shared bodies

- Shared bodies: D40 = D60 (the D60 drawing was laid over Nikon's own straight D40 photo and met it edge for edge) and D5500 = D5600 (compared part for part; the D5500 photo is from above, so the exact outline is not confirmed).
- The D3400 is not the D3300 or D3500 body: its red mark is a small curve, and the grip circle and name plate sit in other places.
- The D3000 and D810 are drawn from straight maker photos with a lens fitted. The lens covers the front panel, so the mount size and the mirror housing come from a second photo and the sister models, not from a direct measurement.
- The 5D and D810 second photos show a cropped body and a body from above, so they confirm parts and layout only.
- End an inside line where it meets the body line, not on the body's outer measured edge, or its round end pokes out.

## 2027-01-01: Canon G7 X, G7 X II, Sony A5000, NEX-5, NEX-6, NEX-7, RX10 III, RX100 III, ZV-1, ZV-1F, and four shared bodies

- Shared bodies, each laid over a photo of the other model: RX10 IV = RX10 III, RX100 IV = RX100 V = RX100 III, and RX100 VI = RX100 VII. The RX100 IV and V photos are taken slightly from above, so their seam, lamp and lens match but the exact outline is not confirmed.
- The RX10 III photo has its flash raised. The flash was removed from the cut-out and the closed top edge was measured on Sony's RX10 IV photo, so that top edge is not checked against an RX10 III photo.
- The NEX-5 photo is silver on grey, so part of its cut-out was traced by hand along the photo edge. Its score is less independent than the others.

## 2027-01-01: Fujifilm X-T100, X-T10, X-E2, X70, Olympus E-M1 II, E-M10 II, E-M10 III, Panasonic G85, S1, Sony RX100 II, and one shared body

- Shared body: FinePix X100 = X100S. The X100 photo fills its frame, so the parts match but the bottom edge is not confirmed.
- A shop file called "E-M10 II" showed the first E-M10. Its plain grip and black dials gave it away. Compare the dials and the grip before trusting a file name.
- Hanging strap rings are not part of the body. Remove them from the cut-out and draw the plain eyelet.
- When two dials stand less than 15 photo pixels apart, draw a shallow notch between them. A full-depth gap turns into a black blob.
- `T()` already returns a path, so never wrap it in `P()`: the result is moved and shrunk, and the score barely notices.
- The second S1 photo that shows the whole front is the same maker picture, so only a boxed shop photo with a cap fitted confirms it independently.

## 2027-01-01: Leica M (Typ 240), Q (Typ 116), Panasonic FZ1000, G7, GX85, LX100, Pentax K-50, Ricoh GR, Sony RX100

- These finish the list of common cameras. None of the nine shares its drawing with another model; the GR was laid over the GR II and its height is different.
- The GX85 and K-50 source photos have a lens fitted. Their mount size comes from a second photo and the sister models, not from a direct measurement.
- The GX85 top is nearly white on white, so its top edge in the cut-out was followed by eye. Its score is less independent than the others.
- The Leica Q source photo has a square hood on. The lens is drawn without it, with the size taken from a photo without the hood.
- When a shop photo shows the floor, look for a straight maker picture first. It saved repairing the G7 and RX100 cut-outs.

## 2027-01-01: Folder names changed

- `assets/cameras-v2/` is now `assets/cameras/`, and the old `assets/cameras/database/` files are in the git-ignored `work/camera-database/`. Entries above use the old paths.
