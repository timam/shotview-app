# VShot desktop requirements

VShot opens local photos directly from the desktop. The [approved prototype](../prototype/index.html) defines the look and feel. The decisions below govern desktop behavior where the prototype differs. Numbers match the product interview.

## Product and platforms

| ID | Decision |
| --- | --- |
| 01 | Product licensing and distribution will be decided later. |
| 02 | Support macOS 14.4 and later, and Windows 11. |
| 03 | Support Apple silicon and Intel Macs, plus Windows x64. |
| 04 | Always show photos in a borderless overlay on the active display. F toggles fit to screen while the viewer stays borderless. |
| 05 | Closing the viewer restores the desktop and terminates the process. |
| 06 | Open JPEG, PNG, BMP, WebP, HEIC, TIFF, GIF, AVIF, APNG and camera RAW files. |
| 07 | Allow explicit rotation saves and deletion. Ordinary viewing leaves originals unchanged. |
| 08 | Store favorites locally in SQLite and restore them across launches. |
| 09 | All viewing features work offline. Update checks are optional. |
| 10 | The update delivery mechanism will be decided later. |

## Image handling and session behavior

| ID | Decision |
| --- | --- |
| 11 | Fully decode every RAW photo opened for viewing. An embedded preview alone is insufficient. |
| 12 | Use an in-memory cache and a persistent disk thumbnail cache. |
| 13 | Adapt preloading to available memory and navigation direction. |
| 14 | Honor ICC profiles and support wide-gamut rendering. |
| 15 | Ask for confirmation before moving a photo to Trash or Recycle Bin. If that operation is unavailable, leave the original in place. |
| 16 | Rotate visually first. Write rotation to the file only on explicit Save. |
| 17 | Automatically play animated GIF, WebP and APNG files. |
| 18 | Show all supported images in the current folder in the filmstrip. Exclude subfolders. |
| 19 | Run one viewer instance. Opening another photo replaces the selection in the existing viewer. |
| 20 | Provide a minimal preferences window that follows platform conventions. |

## Viewing and navigation

| ID | Decision |
| --- | --- |
| 21 | Dim the actual desktop through a transparent background. On macOS, keep the Dock hidden while VShot is active and reveal the native menu bar at the top edge. Restore their prior behavior on deactivation or exit. |
| 22 | Fit the whole photo initially, capped at 100% for smaller images. |
| 23 | Scroll over the photo to zoom toward the cursor. Scroll over the filmstrip to navigate. |
| 24 | Double-click the photo to toggle between fit and 100%. |
| 25 | Click the exposed backdrop outside the photo to close the viewer. Controls, dialogs and drag releases do not count as backdrop clicks. |
| 26 | Make sorting configurable. Default to natural filename order, so `IMG_2` precedes `IMG_10`. |
| 27 | Manual navigation stops at the first and last images. Slideshow repeat is independent. |
| 28 | Show file information and available EXIF details including camera, lens, ISO, aperture, shutter speed and GPS coordinates. |
| 29 | Provide slideshow settings for interval, shuffle and repeat. |
| 30 | Show RAW and JPEG files separately by default. Offer optional grouping of matching pairs. |

## Interaction reference

In [fit view](../prototype/previews/preview.png), controls fade after two idle seconds. Zoom past fit to [hide all controls](../prototype/previews/zoom-hidden.png). The top reveals the native menu bar on macOS or the viewer header on Windows. On macOS, place the filename and position beside the bottom buttons, or above the filmstrip on narrow screens. The bottom shows the [filmstrip and tools](../prototype/previews/zoom-preview.png) with Previous and Next beside Play. Keep the sides of the photo clear. Revealing controls must preserve the photo's position and scale.
