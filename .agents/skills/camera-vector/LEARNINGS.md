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
