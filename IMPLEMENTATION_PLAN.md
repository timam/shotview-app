# VShot for macOS

**Implementation plan · Based on [prototype v8](prototype/index.html)**

Open a photo from Finder in a borderless viewer over the dimmed desktop. Let the user browse nearby photos, zoom into details, and press Esc to return to their work. The first build should prove that the photo can cover the entire display while each control appears independently.

[Fit view](prototype/previews/preview.png) · [Zoom with controls hidden](prototype/previews/zoom-hidden.png) · [Zoom with the filmstrip visible](prototype/previews/zoom-preview.png)

## Proposed starting point

- Build a standalone Swift 6 app for macOS 13 and later, matching the neighboring SyncShot project's baseline. Keep the web prototype runnable as a visual reference.
- Put the app target and UI tests in `macos/VShot.xcodeproj`. Keep geometry, interaction state and album logic in a local `ViewerCore` Swift package with unit tests.
- Use AppKit for the window, image surface and input. Host SwiftUI controls above the photo. Use Image I/O to decode local files. The first release needs no server, account, photo import database or background service.
- Preserve session-only favorites and rotation. Original files stay unchanged. Defer persistent catalogs, editing, RAW development and cloud sync.

## 1. Prove the Mac viewing experience

**First deliverable** — A launchable `VShot.app` that opens a real JPEG from Finder, zooms and pans, reveals working edge controls and exits cleanly. Use the [sample sunset](prototype/photos/IMG_2845.jpg) for the first review.

1. Create the app and test targets. Declare supported image document types with the Viewer role. Route Finder's [open-file events](https://developer.apple.com/documentation/appkit/nsapplicationdelegate/application%28_%3Aopenfiles%3A%29) into one viewing session. Test with **Open With → VShot**. Leave default file associations under user control.
2. Build `ViewerWindowController` around a key-capable, borderless `NSWindow` on the display containing the pointer. Draw a translucent dimming layer over the desktop, then the photo, then independent controls. Keep the existing Space and other displays intact.
3. While the overlay is active, request Dock and menu bar auto-hide together using [AppKit presentation options](https://developer.apple.com/documentation/appkit/nsapplication/presentationoptions-swift.struct). Save and restore the previous options on deactivation, close and quit. Reapply on return. Keep controls inside the display's safe area and reachable before the pointer hits a system edge.
4. Implement `PhotoViewport` as a pure calculation over image dimensions, orientation, window bounds, backing scale, zoom and pan. The image surface always spans the window. Fit reserves room for controls. Zoom uses the whole surface. Overlay opacity and visibility never enter the geometry calculation.
5. Implement `OverlayController` with a testable timer and the rules below. Wire Fit, zoom, previous, next, and the filename first. Hidden controls pass pointer events through to the photo.

| State | Behavior |
| --- | --- |
| Fit | Show controls on interaction. Fade after two idle seconds. Keep controls visible during hover, keyboard focus and open menus. |
| Zoom past fit | Fade all controls immediately. Zoom around the pointer, preserve aspect ratio and clamp pan to the image bounds. Never force a crop to fill both axes. |
| Top or bottom edge | Reveal only the header or only the filmstrip and tools. Start with the prototype's header height and the filmstrip height plus 18 points. |
| Left or right edge | Reveal only the corresponding navigation arrow. Give the top and bottom priority at corners. |
| Drag or leave an edge | Keep controls hidden during a pan. Fade the revealed group when the pointer returns to the photo. |
| Return to fit | Restore normal controls. Recompute fit for the current window and rotation. |

**Review before continuing.** Repeat the [v8 zoom test](prototype/previews/zoom-hidden.png) with a 1,727 × 997 point window, `IMG_2845.jpg` and 97% zoom. Match the prototype's scale convention of one image pixel per logical point at 100%. Verify all four corners contain the photo. Move to each edge, then the center. Compare the image transform before and after each reveal and require zero change. Repeat on a Retina Mac with the Dock at the bottom and on either side. Verify that Esc and app switching restore the desktop.

## 2. Open and browse real folders

Depends on the first build's window and selection model.

- **File access.** Start with a sandboxed build and read-only access to [user-selected files and folders](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox). Display a single file immediately. If its siblings are inaccessible, offer **Open containing folder** with a folder picker. Cancel keeps the current image open.
- **Album state.** Route Finder, Open Photos, Open Folder and drag-and-drop through `AlbumSession`. Preserve the opened file as the selection while enumerating a folder. Use stable file identity, natural filename ordering and wraparound navigation. Keep the filmstrip, grid, count and displayed photo synchronized.
- **Image loading.** Support JPEG, PNG, HEIC and TIFF first. Apply EXIF orientation once. Decode a display-sized preview off the main thread, then request higher resolution for zoom. Generate [small thumbnails independently](https://developer.apple.com/documentation/imageio/cgimagesourcecreatethumbnailatindex%28_%3A_%3A_%3A%29). Prioritize the current photo, visible thumbnails and immediate neighbors. Bound the cache by decoded bytes and discard stale results after navigation.
- **Failure recovery.** Show a placeholder with a retry action for unreadable files. Keep navigation available. Release file access and cancel outstanding work when the session closes.

**Pass when** a single file, a multi-selection and a 1,000-image folder open without waiting for every thumbnail. Rapidly reverse direction while images load. The final selection, filename and image must agree. Include portrait images, duplicate names, corrupt files, missing files and denied folder access.

## 3. Complete the prototype controls

Build on the same selection and viewport state for every view.

| Area | Implementation and acceptance check |
| --- | --- |
| Filmstrip and grid | Match the [toolbar](prototype/previews/toolbar-preview.png). Keep the selected thumbnail visible. Wheel over the strip changes photos. Wheel or pinch over the photo zooms. G toggles grid and T toggles the strip. Returning from grid preserves selection. |
| Zoom and navigation | Support arrows, swipe, click, drag, +/−, 0 for fit, 1 for actual size and double-click to toggle. Trackpad momentum must not trigger accidental image changes while panning. |
| Photo actions | H toggles a star, I opens metadata, R and Shift-R rotate. Show a useful empty Favorites view. Check file hashes before and after a session. |
| Presentation | F toggles between a regular window and the display-filling overlay. Space starts or pauses a four-second slideshow. Pause on app deactivation. Disable playback for a single image. |
| Exit and help | Esc dismisses the foremost panel, stops playback, leaves the grid or closes the viewer, one action per press. This intentionally changes the browser's Esc-to-grid behavior. Provide O, Command-O and ? shortcuts. |

**Pass when** keyboard-only navigation works, VoiceOver announces buttons and selection, Reduce Motion removes fades, and the controls remain reachable after resizing or changing displays.

## 4. Validate and package

- Run unit tests for fit and pan bounds, rotation, pointer anchoring, edge priority, idle timers, natural sorting and out-of-order image loads. Run UI tests against the 13 sample photos in [photos](prototype/photos/).
- Exercise cold and warm Finder launches, a second open while running, fast scrolling, a 48 MP file, unplugged displays and a sleeping Mac. Use Instruments to record first-image latency, frame stalls and peak memory. Check that repeated folder navigation reaches a stable memory footprint.
- **Proposed performance targets** on a recorded Apple silicon test Mac with local SSD storage are a visible 2,000-pixel JPEG within 500 ms of warm open and cached next-photo display within 100 ms. Record cold starts separately. Measure both during beta testing.
- Produce a local test build first. For a direct-download beta, sign and notarize the app, then repeat the Finder and desktop-restoration tests on a clean Mac. Keep the sample gallery in the test fixtures.

**Release criterion** — The viewer opens the requested photo, lets the user inspect and browse it without controls displacing the image, and reliably returns the user to the previous desktop with originals intact.
