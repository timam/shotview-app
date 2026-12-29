# ShotView desktop requirements

ShotView opens local photos directly from the desktop. The [approved prototype](../prototype/index.html) defines the look and feel. The decisions below govern desktop behavior where the prototype differs. Numbers match the product interview.

## Product and platforms

| ID | Decision |
| --- | --- |
| 01 | Product licensing and distribution will be decided later. |
| 02 | Support macOS 14.4 and later, and Windows 11. |
| 03 | Support Apple silicon Macs, plus Windows x64. |
| 04 | Always show photos in a borderless overlay on the display under the pointer. Move the viewer there when a photo is opened from outside it, never while browsing. Leave other displays undimmed. F toggles fit to screen while the viewer stays borderless. |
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
| 15 | Ask for confirmation before moving a photo to Trash or Recycle Bin. Ask in the filmstrip’s place, wait for an answer, and never take Space as yes. If that operation is unavailable, leave the original in place. |
| 16 | Rotate visually first. Write rotation to the file only on explicit Save. |
| 17 | Automatically play animated GIF, WebP and APNG files. |
| 18 | Show all supported images in the current folder in the filmstrip. Exclude subfolders. |
| 19 | Run one viewer instance. Opening another photo replaces the selection in the existing viewer. |
| 20 | Provide Preferences on the open photo, which stays sharp and dims. Replace the filmstrip with five frames: DEFAULT FOR on macOS, BROWSING, VIEWING, SLIDESHOW and SHORTCUTS. Show one setting at a time, with its choices as giant words that are filled when on and hollow when off. Grow the page past a photo too small for the words. Give every supported format a pane over the photo, the most common largest and the cameras’ under their maker. Lift the pane of each format ShotView opens, so that the photo shows through, with its bright parts eased until white words stand out at 4.5 to 1. Find formats by typing one or a camera maker. While macOS asks about a format, let the light wait halfway across its pane and lock the rest. Show the shortcuts on the keys of a keyboard, with those of ⌘ while it is held or after a click, and carry out none that changes or copies a photo there. Make every choice reachable by keyboard. Close with ×, Esc or a click outside. Apply and save changes immediately. |

## Viewing and navigation

| ID | Decision |
| --- | --- |
| 21 | Dim the actual desktop through a transparent background. On macOS, the Dock and menu bar hide while a photo is open or the tour runs, and come back when neither is. Hide them only while ShotView is active. Reveal each when the pointer reaches its screen edge. Restore their prior behavior on deactivation or exit. Clicking an app on another display must leave that app in front. |
| 22 | Fit the whole photo initially, capped at 100% for smaller images. |
| 23 | Keep the photo point under the cursor fixed during a pinch or wheel zoom. Follow pinch and continuous trackpad scrolling directly. Ease discrete zoom steps unless reduced motion is enabled. Keep the same photo selected when the gesture crosses the filmstrip. Start a new scroll over the filmstrip to navigate. Drag the photo with the mouse at any zoom level while the controls stay in place. Press 0 to recenter and fit. A touchscreen swipe at fit navigates between photos. |
| 24 | Double-click the photo to toggle between fit and 100%. |
| 25 | Click the exposed backdrop outside the photo to close the viewer. Controls, dialogs and drag releases do not count as backdrop clicks. |
| 26 | Make sorting configurable. Default to natural filename order, so `IMG_2` precedes `IMG_10`. |
| 27 | Browsing and slideshows stop at the ends by default. A shared looping setting wraps both. |
| 28 | Show file information and available EXIF details including camera, lens, ISO, aperture, shutter speed and GPS coordinates. Show them beside the photo, or below it in a small window, and keep them in step with browsing. Show the date taken, or the file’s modified date when there is none, and leave out what the photo does not record. Keep every line in its place while browsing, never blank the text while a photo loads, and brighten only the characters that changed, within 0.2 seconds. When photos rush past, change the text at most every 90 milliseconds and without movement. Beside the details, center every photo and the filmstrip on one line, so that nothing slides while browsing, and keep the last photo in place until the next one is ready. Between portrait and landscape, lay the next photo on top of the last one, from the side the browsing goes to, within 0.3 seconds. Change at once between photos of the same direction, with reduced motion and in a rush. |
| 29 | Provide slideshow settings for interval and shuffle. |
| 30 | Show RAW files separately by default. Offer optional stacks of a RAW and the JPEG or HEIC with the same name. When there are both, stack the JPEG and leave the HEIC on its own. |
| 31 | Without a photo, show a landscape of green hills with **OPEN A PHOTO** standing behind its rocks and the person on them. New words rise from behind the rocks. The whole landscape opens a photo, and a photo can be dropped on it. On macOS, it stands clear of the menu bar and the Dock, on any side, with room for a filmstrip below it. It keeps that place while ShotView hides the Dock. The filmstrip there parts around **START THE TOUR**: six lessons whose words stand in the sky, for dragging, right-clicking, the menu, the arrows, zooming and making ShotView the default. Each shows it with a drawn picture, of the Dock, Finder, the menu bar, the arrow keys, a photo, or the Mac’s own question, in a loop that stands still with reduced motion and waits while it isn’t seen or a panel is open over it. The pictures take no clicks, and a screen reader hears one sentence. In the last lesson the filmstrip’s bar plays the question ShotView asks. Its **YES** does nothing. A click on × ends the tour only while the bar shows the question or the tour’s own words. **DONE** returns at the end of each loop. With reduced motion, the Mac’s question stands there and **DONE** stays. **NEXT**, ‹ ›, and the arrow keys step through them, and the filmstrip’s photos move one place each time. **DONE**, Esc, a step back from the first lesson, a click on the landscape or beside it, Finder in front or a photo that opens end the tour. Preferences only covers it. × puts the filmstrip away for good, until **Start the Tour** in the Help menu. In a small window the photos beside the bar go first, then the bar shrinks. Hide the Dock during the tour. Behind Preferences, the landscape moves to where a photo of its shape would stand and shows no words. While Finder is in front, the landscape fills the screen and says **DRAG YOUR PHOTO HERE** and **OR RIGHT-CLICK › OPEN WITH › SHOTVIEW** in the largest free place beside Finder’s windows, clear of the menu bar and the Dock. Without room, it shows no words. A click on it only comes back to ShotView. While a photo is held over it, it says **DROP TO OPEN** in a white frame. A dropped photo brings ShotView to the front. Ask macOS for no permission for any of this. On Windows, the landscape stands exactly where a photo of its shape would, says **OR DROP ONE** near its bottom, and has no tour. |
| 32 | On macOS, offer to open the current photo’s format by default. Ask once the photo has been open for two seconds, on the first visit too, once per visit, and not in a visit where macOS asked about a folder. Part the filmstrip around one question lit by the open photo: **ALWAYS OPEN** the format **IN SHOTVIEW?**, **YES** and ×. Do not take the keyboard focus. Never cover the photo. Hide the row while macOS asks, then show a tick and close the filmstrip. Another photo, Esc, × or 12 idle seconds also close it, as does choosing the format in Preferences. Ask about a format at most twice, on different days, and never after a yes. |
| 33 | Show problems as one short line in a small translucent pill over the photo. Offer an action only when it can help. Close it by itself after 4 seconds, or 8 with an action, unless the pointer or keyboard is on it. Esc and × also close it. Reload a photo that changes during viewing without a message. Never save or delete contents the user has not seen. |
| 34 | On macOS, provide native ShotView, File, Edit, View, Go, Photo, Window and Help menus and display shortcuts beside their commands. Arrow keys pan the zoomed photo. |
| 35 | Offer settings for desktop dimming, control idle delay, filmstrip on open, wheel browsing at fit, reopening the last folder and confirming Trash. Reopening a missing or empty folder leaves the viewer empty and quiet. |
| 36 | When the App Store sandbox hides a folder’s other photos, replace the filmstrip with face-down prints around a **SEE THE REST** button. Put the prints exactly where thumbnails will appear, and light the whole row with the open photo, out of focus. Under the pointer, only the button grows. Open the macOS folder window only when the user clicks it. Show no filmstrip while macOS asks. After access, bring the button back without its words, clear its glass and widen its frame until the whole filmstrip is uncovered, within 0.6 seconds. Keep the photos in place. With reduced motion, only fade the filmstrip in. |
| 37 | On macOS, open the current photo in another app from a button beside Share. Until the first pick, the button is a dashed square-cornered frame; then it is that app’s official icon in white, without a frame, a background or color. The list shows each app’s icon in its own colors, small, beside its name. Picking is the only setup: the first app picked becomes the usual one, a dot in the list changes it, and RAW gets its own only when the usual app can’t open it. List photo apps first and find any by typing. Pass on the original file, and settle an unsaved rotation first. Step aside once the other app has the photo, and show its edits on return. Windows doesn’t have this yet. |

## Interaction reference

In [fit view](../prototype/previews/preview.png), center the photo on the screen with equal top and bottom margins. Keep the controls clear of the photo and fade them after two idle seconds by default. Zoom past fit to [hide all controls](../prototype/previews/zoom-hidden.png). The top reveals the native menu bar on macOS or the viewer header on Windows. The transparent bottom row shows thumbnails in the center with Previous and Next at their ends; it has no file name or photo count. Play, share and Open in sit in the top-left corner, and favorite and close in the top-right. Hover lifts a single thumbnail without moving its click target. On narrow screens the filmstrip sits above the details and buttons. Keep the sides of the photo clear. Revealing controls must preserve the photo's position and scale.
