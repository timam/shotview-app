# VShot desktop implementation plan

**Target** — C++20, Qt 6, Qt Quick/QML and CMake on macOS and Windows.

Open a local photo from Finder or File Explorer over a dimmed desktop. Browse nearby images, zoom into details and return to the desktop with Esc. The first milestone spans phases 1–3. Prove single-photo opening, desktop restoration and edge-to-edge zoom on both platforms before building the folder browser.

[Prototype v8](prototype/index.html) · [Fit view](prototype/previews/preview.png) · [Zoomed photo](prototype/previews/zoom-hidden.png) · [Filmstrip overlay](prototype/previews/zoom-preview.png)

The browser prototype is the visual reference. Keep it runnable offline. The desktop app reads local files directly. Favorites and rotation last for the session and leave originals intact. Defer editing, persistent catalogs, RAW development, cloud sync and background services.

## 1. Establish a reproducible build

**Proposed compatibility targets** — macOS 13+ on Apple silicon and Windows 11 x64. Start with a Qt 6.8 compatibility build using Apple Clang and MSVC 2022. Confirm the oldest supported OS on real machines. See [Qt 6.8 for macOS](https://doc.qt.io/qt-6.8/macos.html) and [Qt 6.8 for Windows](https://doc.qt.io/qt-6.8/windows.html).

- Before pinning a release toolchain, confirm access to maintained patches and review the [Qt release policy](https://doc.qt.io/qt-6/qt-releases.html), [licensing options](https://doc.qt.io/qt-6/licensing.html) and codec licenses. Record the selected version, distribution terms, notices and update path. If maintaining 6.8 is impractical, evaluate [Qt 6.12](https://doc.qt.io/qt-6/macos.html) and explicitly revisit its macOS 14.4 minimum before changing the product baseline.
- Create a root `CMakeLists.txt` and shared `CMakePresets.json` for configure, build and test. Keep machine-specific SDK paths in ignored user presets. Create an application target, a testable C++ core and a QML module. Use Qt Test through CTest.
- Add GitHub Actions jobs on macOS and Windows. Build the app, run tests and retain logs. Document verified commands and prerequisites in the README.

### Source organization

Create directories as their first files land. Keep shared behavior in C++ and expose state and commands to QML.

| Path | Responsibility |
| --- | --- |
| `src/app/` | Startup, file-open requests, session lifetime and shutdown |
| `src/core/` | Selection, viewport geometry, overlay visibility and playback |
| `src/imaging/` | Decoding, metadata, color conversion, thumbnails and cache budgets |
| `src/models/` | Album, selection and favorites exposed to views |
| `src/ui/` | Qt Quick views and reusable QML controls |
| `src/platform/macos/`, `src/platform/windows/` | Objective-C++ and Win32 integration where Qt needs platform support |
| `resources/`, `tests/`, `packaging/` | Application assets, unit and integration tests, distribution files |

**Pass when** a clean checkout builds a launchable window on each OS and both jobs run a core test. Record the exact Qt, compiler and OS versions.

## 2. Prove desktop presentation and restoration

- Create a frameless Qt Quick window on the active display. Layer a translucent backdrop, a full-window image surface and controls that can fade independently. Leave other screens unchanged. Keep a regular window mode available.
- Accept one local JPEG at startup through a file-open event on macOS or a launch argument on Windows. Use [the sample sunset](prototype/photos/IMG_2845.jpg) for initial testing. Wire Esc to close the viewer and return focus to the previous application.
- On macOS, test the existing Space with temporary [Dock and menu bar auto-hide](https://developer.apple.com/documentation/appkit/nsapplication/presentationoptions-swift.struct). On Windows, test a display-filling window with both fixed and auto-hidden taskbars. Keep system preferences intact. Restore temporary presentation state on deactivation, close or quit.

**Pass when** opening, switching apps, resuming and closing work on both desktops. Exercise a second display and disconnect it while the viewer is active. Check that the viewer remains reachable and the desktop returns to its previous state.

## 3. Implement decoding, zoom and rendering

- Start with JPEG and PNG using [QImageReader](https://doc.qt.io/qt-6.8/qimagereader.html). Apply EXIF orientation once, preserve source dimensions and keep session rotation separate. Decode a display-sized preview off the UI thread. Request more detail as zoom increases. Replace preview pixels without changing the image transform.
- Package and test the TIFF plugin. For HEIC, use the [Apple system support exposed by Qt](https://doc.qt.io/qt-6.8/qtimageformats-index.html). On Windows, probe the [WIC HEIF decoder](https://learn.microsoft.com/en-us/windows/win32/wic/heif-codec) with a real file. If unavailable, explain which codec is missing and keep browsing functional. Test installed and missing codec configurations.
- Honor embedded ICC profiles and use sRGB for untagged images. Validate a tagged wide-gamut image and an untagged image against a color-managed reference on both systems.
- Compute fit, pointer-anchored zoom, rotation and pan limits in a pure viewport calculation. Keep the prototype's 100% convention of one source pixel per logical display unit. Use the [device pixel ratio](https://doc.qt.io/qt-6/highdpi.html) for decode resolution and rendering. Recheck on Retina, fractional Windows scaling and mixed-density displays.

### Overlay behavior

Build the header, bottom tools and side arrows as separate QML items above a single full-window photo surface. Give the overlay controller a testable idle timer. Hidden controls must pass pointer input through to the photo.

| State | Expected behavior |
| --- | --- |
| Fit | Reserve space for controls. Fade after two idle seconds. Keep controls visible during hover, keyboard focus and open menus. |
| Zoom past fit | Hide controls immediately. Let the photo extend behind every control. Preserve aspect ratio and clamp panning to image bounds. |
| Top or bottom edge | Show only the header or only the filmstrip and tools. Start the bottom reveal zone 18 logical units above the filmstrip. Keep it reachable before the OS edge. |
| Left or right edge | Show only that side's navigation arrow. Top and bottom take priority in corners. |
| Pan or return to center | Hide controls and pass input through to the image. Control visibility never changes the image transform. |
| Return to fit | Restore the fitted layout for the current rotation and window size. |

**First interaction review.** At 97% zoom in a 1,727 × 997 logical window, the sample sunset must cover all four corners. Reveal each edge independently, return to center and assert identical scale and position throughout. Repeat after panning, then return to fit. Compare with the reference screenshots in windowed and fullscreen modes on both systems.

## 4. Browse folders and manage memory

- Display the requested image before enumerating the folder. Maintain stable file identity and natural filename ordering. Support single files, multi-selection and folders. Wrap navigation at both ends and preserve selection while results arrive.
- Use a bounded worker pool with Qt Concurrent or QThreadPool. Prioritize the chosen photo, visible thumbnails and then adjacent images. Cancel queued work on navigation and ignore late results from earlier requests.
- Generate thumbnails independently. Bound caches by decoded bytes, limit concurrent large decodes and account for GPU textures. Check dimensions before allocation. Retain a safe preview if a larger decode exceeds the budget.
- Show a retryable error for unreadable photos. Keep navigation responsive and release resources when the session ends.

**Pass when** a 1,000-image folder opens without waiting for the filmstrip. Reverse direction rapidly, then confirm the photo, filename, selection and counter agree. Test duplicate names, portraits, large files, corrupt data, revoked access and deleted files.

## 5. Complete the Qt Quick interface

Use one session model for the grid, [filmstrip](prototype/previews/toolbar-preview.png), photo and commands. Match the [prototype controls](prototype/README.md).

| Area | Acceptance check |
| --- | --- |
| Navigation | Arrow keys, swipe, buttons and filmstrip clicks change photos. Scrolling over thumbnails steps through images. Trackpad momentum during a pan cannot change selection. |
| Viewing | Wheel, pinch and +/− zoom. Drag pans. Double-click toggles fit and 100%. Keys 0 and 1 select those modes directly. |
| Library | G switches grid and viewer. T toggles the strip. Keep selection visible. H toggles a star. Handle empty favorites and removal of the last favorite. |
| Photo actions | I shows metadata. R and Shift-R rotate in opposite directions. Verify file hashes remain unchanged. |
| Presentation | F toggles regular window and display overlay. Space starts or pauses a four-second slideshow. Pause on deactivation. Disable playback for one image. |
| Entry and exit | O and the platform Open shortcut invoke the picker. ? shows shortcuts. Esc dismisses a panel, stops playback, leaves the grid or closes the viewer, one action per press. |

**Pass when** keyboard-only use works, VoiceOver and Narrator announce controls and selection, reduced-motion settings suppress fades, and resizing preserves access to all actions.

## 6. Integrate with Finder and File Explorer

- Route startup arguments, subsequent open requests, file pickers and drops through the same session logic. Queue early requests until the UI is ready. Reuse the active session for a second launch and discard obsolete loads.
- **macOS** — Declare supported document types as a viewer and handle file-open events. Test read-only [sandbox access](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox). Offer a containing-folder picker if sibling access is unavailable. Cancel keeps the current image open.
- **Windows** — Register Open With support in the installer. Test quoted paths, spaces, Unicode names and multiple files. Remove VShot's registration on uninstall. Leave the user's default app choices intact.

**Pass when** cold launch, warm open, launch during loading and reopen after close all select the requested photo on each OS. Test Dock and taskbar placement, app switching, sleep and wake.

## 7. Verify correctness and performance

- Automate viewport math, edge priority, idle timers, sorting, cache eviction, playback and stale-result rejection. Test the [13 sample photos](prototype/photos/) plus dedicated orientation, color, TIFF, HEIC and failure fixtures.
- Run release builds on a recorded Apple silicon Mac and Windows x64 PC with local SSDs. Measure from open request to first visible image and from navigation input to the correct displayed frame. Report cold and warm results separately.
- **Proposed targets** — Across 30 warm opens of a 2,000-pixel JPEG per platform, aim for a 95th percentile under 500 ms. For 100 cached transitions aim for a 95th percentile under 100 ms. Record frame stalls, peak memory and cache use while repeatedly browsing a large folder and zooming a 48 MP photo.

**Pass when** test results are recorded for both systems, memory stabilizes across repeated runs, and performance misses are investigated and resolved or documented for review.

## 8. Package and validate releases

- Use [Qt's QML deployment tooling](https://doc.qt.io/qt-6.8/qt-generate-deploy-qml-app-script.html) from CMake. Verify QML imports, platform plugins, image handlers and runtime dependencies. Exclude prototype assets and test data from release packages.
- Build a signed, notarized macOS app for direct distribution and a signed Windows installer. Include required Qt and third-party notices and complete the licensing review before distribution.
- Install on clean machines without development tools. Repeat file opening, image format checks, edge reveals, desktop restoration, upgrades and removal. Confirm originals and unrelated file associations remain intact.

**Release criterion** — Both packaged apps pass the same core viewing checks and their respective desktop integration tests. Record platform differences and known limitations in the README. Move durable design decisions into `docs/` and retire this temporary plan when implementation is complete.
